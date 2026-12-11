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
    /** Adds every supported audio file under the folder (recursive). */
    void addFolder(const juce::File& folder);
    /** True when the engine's registered formats can decode this file's type. */
    static bool isSupportedAudio(const juce::File& file);
    /** File-browser mask matching every format the engine can decode. */
    static const char* audioFileMask;
    void removeCues(const std::vector<int>& sortedIndices);
    void clearShow();

    void setStandby(int index);
    void go();
    void stop();
    void panic();
    /** Plays the cue immediately through the engine without touching the
        transport state (auditioning). Another audition replaces the previous
        one; panic stops it too. */
    void audition(int index);
    void stopAudition();

    // ---- playback position (waveform playhead / click-to-seek) ---------------
    /** Current position of the cue's sounding voice in seconds; -1.0 when the
        cue is silent (the audition voice counts too). */
    double getCuePositionSeconds(const juce::String& id) const;
    /** Moves the cue's sounding voice to the given position (transport voice
        first, then the audition voice); ignored when neither is active. */
    void seekCue(const juce::String& id, double seconds);

    // ---- cue property edits (recorded in the show's undo history) ------------
    void moveCue(int fromIndex, int toIndex);
    void setCueName(const juce::String& id, const juce::String& name);
    void setCueVolumeDb(const juce::String& id, double volumeDb);
    void setCueFades(const juce::String& id, double fadeInSeconds, double fadeOutSeconds);

    // ---- project file ------------------------------------------------------------
    /** Serialises the show to JSON and writes it to the file. Returns false on
        failure (the dirty state is kept). */
    bool saveShow(const juce::File& file);
    /** Replaces the current show with the file's contents (clearing playback,
        re-scanning every cue against the file system). Returns false when the
        file is missing, unreadable or malformed — the current show is kept. */
    bool openShow(const juce::File& file);
    /** The file the show was last saved to or opened from; invalid when the
        show was never stored. */
    const juce::File& getShowFile() const noexcept { return showFile; }
    /** True when the cue list changed since the last save/open. */
    bool isDirty() const noexcept { return dirty; }

    // ---- change notification ------------------------------------------------------
    /** Cue list edits and background scan results (rows change). */
    juce::ChangeBroadcaster showChanged;
    /** Project-file state changed (path or dirty flag); drives the window title. */
    juce::ChangeBroadcaster fileChanged;

private:
    class EngineHooks;
    static constexpr const char* auditionVoiceId = "castcue-audition";
    void timerCallback() override;
    void scheduleScan(const juce::String& cueId, const juce::File& file);
    void markDirty();

    AudioEngine& engine;
    juce::AudioFormatManager& formatManager;

    std::unique_ptr<EngineHooks> hooks;
    ShowTransport transport;
    juce::ThreadPool scanPool{1};
    juce::File showFile;
    bool dirty = false;

    // Keeps async scan callbacks safe during shutdown.
    std::shared_ptr<std::atomic<bool>> alive{std::make_shared<std::atomic<bool>>(true)};
};
} // namespace castcue
