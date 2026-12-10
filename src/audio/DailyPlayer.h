// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "LevelMeterState.h"
#include "Voice.h"

#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>
#include <functional>
#include <memory>

namespace castcue {
/** Everyday-mode playback engine core: mixes one active voice (plus voices
    still fading out), handles gapless voice hand-over, master volume with
    click-free ramps, output-channel routing and level metering.

    All control methods run on the message thread; getNextAudioBlock runs on
    the audio thread and touches only atomics and pre-allocated buffers. */
class DailyPlayer : public juce::AudioSource {
public:
    explicit DailyPlayer(juce::TimeSliceThread& bufferingThread);

    // ---- control thread -----------------------------------------------------
    /** Replaces whatever is playing with a new track (cross-faded). Takes
        ownership of the reader. */
    bool startVoice(juce::AudioFormatReader* reader, int trackIndex, double startSeconds = 0.0);

    /** Preloads the next track so the switch can happen without a gap. Takes
        ownership of the reader. */
    void prepareNextVoice(juce::AudioFormatReader* reader, int trackIndex);

    void setPaused(bool shouldPause);
    void stopAllVoices();
    void setMasterVolume(float linearGain);
    void seekToSeconds(double seconds);
    void setOutputChannelOffset(int zeroBasedLeftChannel);

    double getPositionSeconds() const;
    double getDurationSeconds() const;
    int getCurrentTrackIndex() const;
    bool isAudible() const;
    bool hasActiveVoice() const;
    bool hasPendingVoice() const;

    LevelMeterState& getMeter() noexcept { return meter; }

    /** Message-thread housekeeping: reaps retired voices and fires callbacks.
        Call it from a timer (the UI loop is fine). */
    void pump();

    std::function<void(int newTrackIndex)> onTrackSwitched;
    std::function<void()> onListEnded;

    // ---- audio thread ---------------------------------------------------------
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

private:
    void parkRetiring(Voice* voice);

    juce::TimeSliceThread& bufferingThread;
    double engineSampleRate = 48000.0;
    int engineBlockSize = 512;

    std::atomic<Voice*> activeVoice{nullptr};
    std::atomic<Voice*> pendingVoice{nullptr};
    std::atomic<bool> forceSwitch{false};
    std::atomic<bool> stopAllFlag{false};
    std::atomic<Voice*> retiredVoice{nullptr};
    std::atomic<Voice*> swappedToVoice{nullptr};
    std::atomic<bool> listEndedFlag{false};
    std::atomic<int> channelOffset{0};
    std::atomic<Voice*> retiring[2];

    GainRamp masterGain;
    LevelMeterState meter;
    juce::AudioBuffer<float> mixBuffer{2, 512};
};
} // namespace castcue
