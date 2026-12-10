// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "GainRamp.h"

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include <atomic>
#include <memory>
namespace castcue {
/** One playing track inside the daily player: reader chain plus its own
    gain envelope and render buffer.

    Created, loaded, paused and destroyed on the control thread only. The
    audio thread only calls rtRender()/rtExhausted() and reads atomics. */
class Voice {
public:
    Voice(juce::TimeSliceThread& bufferingThread, int trackIndex);
    ~Voice();

    Voice(const Voice&) = delete;
    Voice& operator=(const Voice&) = delete;

    /** Builds the reader -> resampler -> buffering chain. Takes ownership of
        the reader (the chain deletes it). Blocking work is minimal: reads
        happen on the buffering thread later. */
    bool load(juce::AudioFormatReader* reader, double engineSampleRate, int engineBlockSize,
              double startSeconds);

    int getTrackIndex() const noexcept { return trackIndex; }
    double getDurationSeconds() const noexcept;
    double getPositionSeconds() const noexcept;
    bool isLoaded() const noexcept { return buffering != nullptr; }

    void setPaused(bool shouldPause) noexcept {
        pauseRequested.store(shouldPause, std::memory_order_relaxed);
    }
    bool isPauseRequested() const noexcept {
        return pauseRequested.load(std::memory_order_relaxed);
    }
    void setStopRequested() noexcept { stopRequested.store(true, std::memory_order_relaxed); }
    bool isStopRequested() const noexcept { return stopRequested.load(std::memory_order_relaxed); }
    bool isNaturalEnd() const noexcept { return naturalEnd.load(std::memory_order_relaxed); }

    /** Per-voice gain target (the cue/track level). */
    void setGainTarget(float value) noexcept {
        baseGainTarget.store(juce::jlimit(0.0f, 4.0f, value), std::memory_order_relaxed);
        gain.setTarget(value);
    }

    /** Length of the glide toward the target: the cue fade-in when arming,
        the cue fade-out when stopping. Control thread only. */
    void setGainRampSeconds(float seconds) noexcept { gain.setRampSeconds(seconds); }

    /** Control thread: move the play position. */
    void setPositionSeconds(double seconds);

    /** Set by the audio thread when the voice faded out and can be deleted. */
    std::atomic<bool> rtDone{false};

    // ---- audio thread only -------------------------------------------------
    void rtRender(juce::AudioBuffer<float>& mixOut, int numSamples);
    bool rtExhausted() const noexcept;

private:
    enum class RtState { playing, pausing, paused };

    juce::TimeSliceThread& bufferingThread;
    int trackIndex = -1;

    juce::AudioFormatReaderSource* readerSource = nullptr;  // owned by the buffering source
    juce::BufferingAudioSource* buffering = nullptr;        // owned by the resampler
    std::unique_ptr<juce::ResamplingAudioSource> resampler; // owns the whole chain
    juce::AudioBuffer<float> renderBuffer{2, 0};

    GainRamp gain;
    std::atomic<bool> pauseRequested{false};
    // The audible level the voice was playing at; restored when a paused
    // voice resumes (pausing zeroes the gain target on the audio thread).
    std::atomic<float> baseGainTarget{1.0f};
    std::atomic<bool> stopRequested{false};
    std::atomic<bool> naturalEnd{false};
    std::atomic<int> rtState{(int)RtState::playing};

    double fileSampleRate = 0.0;
    double engineSampleRate = 0.0;
    juce::int64 lengthInSamples = 0;
    int chainChannels = 2;
};
} // namespace castcue
