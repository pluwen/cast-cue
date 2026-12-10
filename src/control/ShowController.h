// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "ShowTransport.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include <memory>

namespace castcue {
class AudioEngine;

/** Drives show mode: cue list + transport + audio engine.

    Implements the transport's audio hooks on top of AudioEngine's
    ShowPlayer; scans cue durations on background threads. Runs on the
    message thread (like DailyController). The UI watches the transport
    (state changes) and showChanged (cue list edits) separately. */
class ShowController : private juce::Timer {
public:
    ShowController(AudioEngine& engine, juce::AudioFormatManager& formatManager);
    ~ShowController() override;

    ShowTransport& getTransport() noexcept { return transport; }
    AudioEngine& getEngine() noexcept { return engine; }

    // ---- commands (the UI only calls these) ------------------------------------
    void addCue(const juce::File& file);
    void addCues(const juce::Array<juce::File>& files);
    void removeCues(const std::vector<int>& sortedIndices);
    void clearShow();

    void setStandby(int index);
    void go();
    void stop();
    void panic();

    // ---- change notification ------------------------------------------------------
    /** Cue list edits and background scan results (rows change). */
    juce::ChangeBroadcaster showChanged;

private:
    class EngineHooks;
    void timerCallback() override;
    void scheduleScan(const juce::String& cueId, const juce::File& file);

    AudioEngine& engine;
    juce::AudioFormatManager& formatManager;

    std::unique_ptr<EngineHooks> hooks;
    ShowTransport transport;
    juce::ThreadPool scanPool{1};

    // Keeps async scan callbacks safe during shutdown.
    std::shared_ptr<std::atomic<bool>> alive{std::make_shared<std::atomic<bool>>(true)};
};
} // namespace castcue
