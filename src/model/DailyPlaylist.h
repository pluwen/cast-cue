// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_core/juce_core.h>

#include <vector>

namespace castcue {
struct DailyTrack {
    juce::File file;
    juce::String title; // tag title, or the file name when no tag exists
    juce::String artist;
    double durationSeconds = 0.0;
    bool playable = true; // false: missing, unsupported or damaged; listed in red
    juce::String errorReason;
};

enum class PlayMode {
    sequential, // stop at the end of the list
    repeatAll,  // wrap around
    repeatOne,  // stay on the current track
    shuffle     // random order, no repeats until the list has been visited
};

juce::String toString(PlayMode mode);
PlayMode playModeFromString(const juce::String& text);

/** The everyday-mode playlist. Pure data + ordering logic; no audio code. */
class DailyPlaylist {
public:
    void addFiles(const juce::Array<juce::File>& files);
    void removeTracks(const juce::Array<int>& sortedIndices);
    void clear();

    void moveTrack(int fromIndex, int toIndex);

    void setTrackMetadata(int index, const juce::String& title, const juce::String& artist,
                          double durationSeconds);
    void setTrackError(int index, const juce::String& reason);

    int size() const { return (int)tracks.size(); }
    bool isEmpty() const { return tracks.empty(); }
    const DailyTrack& trackAt(int index) const;

    int getCurrentIndex() const { return currentIndex; }
    void setCurrentIndex(int index);

    PlayMode getPlayMode() const { return playMode; }
    void setPlayMode(PlayMode mode);

    /** Index to play after the current one, honouring the play mode.
        Returns -1 when the list has ended. */
    int nextIndex() const;
    int previousIndex() const;

    juce::var toJson() const;
    static DailyPlaylist fromJson(const juce::var& json, bool* ok = nullptr);

private:
    void rebuildShuffleOrder();
    int shufflePositionOf(int trackIndex) const;

    std::vector<DailyTrack> tracks;
    int currentIndex = -1;
    PlayMode playMode = PlayMode::sequential;
    std::vector<int> shuffleOrder;
};
} // namespace castcue
