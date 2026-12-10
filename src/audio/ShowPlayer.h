// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "LevelMeterState.h"
#include "Voice.h"

#include <juce_audio_devices/juce_audio_devices.h>

#include <atomic>

namespace castcue {
/** Show-mode playback engine core: mixes any number of simultaneous cue
    voices, each with its own gain envelope (cue volume + fade-in/out),
    plus output-channel routing.

    Voice hand-off follows the DailyPlayer rules without the gapless single
    active-voice machinery: voices live in fixed slots the audio thread scans;
    finished voices are parked in a retired ring by the audio thread and
    deleted by the control thread's pump(). The audio callback touches only
    atomics and pre-allocated buffers. */
class ShowPlayer : public juce::AudioSource {
public:
    static constexpr int maxVoices = 8;

    explicit ShowPlayer(juce::TimeSliceThread& bufferingThread);

    // ---- control thread -------------------------------------------------------
    /** Starts one cue voice. Takes ownership of the reader. Returns false
        (deleting the reader) when the slot table is full or the reader is
        unusable. */
    bool startVoice(juce::AudioFormatReader* reader, const juce::String& cueId, float linearGain,
                    float fadeInSeconds);

    /** Fades the cue's voice out over fadeOutSeconds; no-op when not playing. */
    void stopVoice(const juce::String& cueId, float fadeOutSeconds);

    /** Fades every voice out over fadeOutSeconds (the panic path). */
    void stopAllVoices(float fadeOutSeconds);

    /** True while at least one slot holds a voice that has not finished. */
    bool anyVoiceActive() const;

    /** Message-thread housekeeping: deletes voices the audio thread retired.
        Call it from a timer (the UI loop is fine). */
    void pump();

    void setOutputChannelOffset(int zeroBasedLeftChannel);

    // ---- audio thread -----------------------------------------------------------
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void releaseResources() override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;

private:
    static constexpr int retiredCapacity = 16; // power of two, SPSC ring

    juce::TimeSliceThread& bufferingThread;
    double engineSampleRate = 48000.0;
    int engineBlockSize = 512;

    // Voice slots. The audio thread only reads the pointers; slot ownership
    // (which cue id sits where) is control-thread state.
    std::atomic<Voice*> voices[maxVoices]{};
    juce::String slotCueIds[maxVoices];

    // SPSC ring of voices the audio thread has finished with; the control
    // thread pops and deletes them in pump().
    std::atomic<Voice*> retired[retiredCapacity]{};
    std::atomic<int> retiredWriteIndex{0};
    std::atomic<int> retiredReadIndex{0};

    std::atomic<int> channelOffset{0};
    GainRamp masterGain;
    juce::AudioBuffer<float> mixBuffer{2, 512};
};
} // namespace castcue
