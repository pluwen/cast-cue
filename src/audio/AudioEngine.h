// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "DailyPlayer.h"
#include "ShowPlayer.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_events/juce_events.h>

#include <functional>

namespace castcue {
/** Owns the output device, the buffering thread and the daily player.

    The engine never decides what to play — the controller tells it. Device
    handling follows one rule: while configured to follow the system default,
    a lost device is re-opened from the system default; with an explicitly
    configured device it stays off (a banner in the UI reports the outage). */
class AudioEngine {
public:
    struct OutputConfig {
        bool followSystemDefault = true;
        juce::String
            deviceStateXml; // JUCE AudioDeviceManager state, used when not following default
    };

    AudioEngine();
    ~AudioEngine();

    void start(const OutputConfig& config);
    void applyOutputConfig(const OutputConfig& config);
    void shutdown();

    DailyPlayer& getPlayer() noexcept { return player; }
    ShowPlayer& getShowPlayer() noexcept { return showPlayer; }
    juce::AudioDeviceManager& getDeviceManager() noexcept { return deviceManager; }

    /** Short device description for the header bar, e.g. "CoreAudio: Display (48 kHz)". */
    juce::String getDeviceSummary() const;

    double getSampleRate() const noexcept { return activeRate; }
    int getBlockSize() const noexcept { return activeBlock; }

    /** Periodic watchdog: re-opens the default device after an outage and
        notifies about sample-rate/block-size changes. Message thread. */
    void tick();

    std::function<void()> onEngineReconfigured;

private:
    void openDevice();
    void syncRoutingFromSetup();

    juce::AudioDeviceManager deviceManager;
    juce::AudioSourcePlayer sourcePlayer;
    juce::TimeSliceThread bufferingThread{"CastCue audio buffering"};

    // Both mode players sum into the device through one mixer; each keeps its
    // own voice machinery (gapless hand-over vs. multi-cue slots).
    juce::MixerAudioSource mixer;
    DailyPlayer player{bufferingThread};
    ShowPlayer showPlayer{bufferingThread};

    OutputConfig config;
    double activeRate = 0.0;
    int activeBlock = 0;
    bool running = false;
};
} // namespace castcue
