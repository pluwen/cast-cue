// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "DailyPlaylist.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include <atomic>
#include <memory>

namespace castcue {
class AudioEngine;

/** Drives the everyday mode: playlist + audio engine + persistence.

    The UI (and later MIDI and shortcuts) only calls the command methods
    here; nothing else touches the engine. Runs on the message thread. */
class DailyController : private juce::Timer, private juce::ChangeListener {
public:
    DailyController(AudioEngine& engine, juce::AudioFormatManager& formatManager,
                    juce::PropertiesFile& settings);
    ~DailyController() override;

    DailyPlaylist& getPlaylist() noexcept { return playlist; }
    AudioEngine& getEngine() noexcept { return engine; }
    juce::PropertiesFile& getSettings() noexcept { return settings; }

    // ---- commands -----------------------------------------------------------
    void addFiles(const juce::Array<juce::File>& files);
    void addFolder(const juce::File& folder);
    void removeTracks(const juce::Array<int>& sortedIndices);
    void clearPlaylist();
    void moveTrack(int fromIndex, int toIndex);

    void playTrack(int index);
    void togglePlayPause();
    void stop();
    void next();
    void previous();
    void seekToSeconds(double seconds);
    void setPlayMode(PlayMode mode);
    void setVolume(float linearGain);
    void toggleMute();

    double getPositionSeconds() const;
    double getDurationSeconds() const;
    int getCurrentTrackIndex() const;
    bool isPlaying() const; // a track is loaded and not stopped
    bool isPaused() const;
    float getVolume() const noexcept { return volume; }
    bool isMuted() const noexcept { return muted; }

    // ---- persistence ----------------------------------------------------------
    void savePlaylistNow();
    void restoreState();

    // ---- output configuration (settings dialog) --------------------------------
    bool getFollowSystemDefaultDevice() const;
    void setFollowSystemDefaultDevice(bool follow);
    juce::String getDeviceStateXml() const;

    // ---- change notification ----------------------------------------------------
    juce::ChangeBroadcaster playlistChanged;  // rows added/removed/edited
    juce::ChangeBroadcaster transportChanged; // play state, index, mode, volume

private:
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void startCurrentTrack(double startSeconds);
    void scheduleMetadataJob(int index, const juce::File& file);
    void applyVolume();

    AudioEngine& engine;
    juce::AudioFormatManager& formatManager;
    juce::PropertiesFile& settings;
    DailyPlaylist playlist;
    juce::ThreadPool metadataPool{2};

    // Keeps async metadata callbacks safe during shutdown.
    std::shared_ptr<std::atomic<bool>> alive{std::make_shared<std::atomic<bool>>(true)};

    float volume = 0.8f;
    bool muted = false;
    double pendingResumeSeconds = 0.0;
    int pendingResumeIndex = -1;
    int lastSavedPositionSecond = -1;
};
} // namespace castcue
