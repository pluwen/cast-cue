// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "DailyPlaylist.h"

#include <algorithm>
#include <numeric>

namespace castcue {
namespace {
constexpr int playlistFormatVersion = 1;

juce::String trackTitleFallback(const juce::File& file) {
    return file.getFileNameWithoutExtension();
}
} // namespace

juce::String toString(PlayMode mode) {
    switch (mode) {
    case PlayMode::sequential:
        return "sequential";
    case PlayMode::repeatAll:
        return "repeatAll";
    case PlayMode::repeatOne:
        return "repeatOne";
    case PlayMode::shuffle:
        return "shuffle";
    }
    return "sequential";
}

PlayMode playModeFromString(const juce::String& text) {
    if (text == "repeatAll")
        return PlayMode::repeatAll;
    if (text == "repeatOne")
        return PlayMode::repeatOne;
    if (text == "shuffle")
        return PlayMode::shuffle;
    return PlayMode::sequential;
}

void DailyPlaylist::addFiles(const juce::Array<juce::File>& files) {
    for (const auto& file : files) {
        DailyTrack track;
        track.file = file;
        track.title = trackTitleFallback(file);
        track.playable = file.existsAsFile();
        if (!track.playable)
            track.errorReason = "missing";
        tracks.push_back(track);
    }

    if (!shuffleOrder.empty())
        rebuildShuffleOrder();
}

void DailyPlaylist::removeTracks(const juce::Array<int>& sortedIndices) {
    std::vector<int> removals(sortedIndices.begin(), sortedIndices.end());
    std::sort(removals.begin(), removals.end(), std::greater<int>());

    for (int removed : removals) {
        if (removed < 0 || removed >= (int)tracks.size())
            continue;
        tracks.erase(tracks.begin() + removed);
        if (currentIndex == removed)
            currentIndex = -1;
        else if (currentIndex > removed)
            --currentIndex;
    }

    if (currentIndex >= (int)tracks.size())
        currentIndex = -1;

    rebuildShuffleOrder();
}

void DailyPlaylist::clear() {
    tracks.clear();
    currentIndex = -1;
    shuffleOrder.clear();
}

void DailyPlaylist::moveTrack(int fromIndex, int toIndex) {
    if (fromIndex < 0 || fromIndex >= (int)tracks.size())
        return;
    toIndex = juce::jlimit(0, (int)tracks.size() - 1, toIndex);
    if (fromIndex == toIndex)
        return;

    const bool currentMoves = (currentIndex == fromIndex);
    const DailyTrack moved = tracks[(size_t)fromIndex];
    tracks.erase(tracks.begin() + fromIndex);
    tracks.insert(tracks.begin() + toIndex, moved);

    if (currentMoves) {
        currentIndex = toIndex;
    } else {
        // Keep the current track pointing at the same entry.
        if (fromIndex < currentIndex && toIndex >= currentIndex)
            --currentIndex;
        else if (fromIndex > currentIndex && toIndex <= currentIndex)
            ++currentIndex;
    }

    rebuildShuffleOrder();
}

void DailyPlaylist::setTrackMetadata(int index, const juce::String& title,
                                     const juce::String& artist, double durationSeconds) {
    if (index < 0 || index >= (int)tracks.size())
        return;
    if (title.isNotEmpty())
        tracks[(size_t)index].title = title;
    if (artist.isNotEmpty())
        tracks[(size_t)index].artist = artist;
    if (durationSeconds > 0.0)
        tracks[(size_t)index].durationSeconds = durationSeconds;
}

void DailyPlaylist::setTrackError(int index, const juce::String& reason) {
    if (index < 0 || index >= (int)tracks.size())
        return;
    tracks[(size_t)index].playable = false;
    tracks[(size_t)index].errorReason = reason;
}

const DailyTrack& DailyPlaylist::trackAt(int index) const {
    return tracks[(size_t)juce::jlimit(0, (int)tracks.size() - 1, index)];
}

void DailyPlaylist::setCurrentIndex(int index) {
    currentIndex = (index >= -1 && index < (int)tracks.size()) ? index : -1;
}

void DailyPlaylist::setPlayMode(PlayMode mode) {
    playMode = mode;
    if (playMode == PlayMode::shuffle)
        rebuildShuffleOrder();
}

void DailyPlaylist::rebuildShuffleOrder() {
    shuffleOrder.resize((size_t)tracks.size());
    std::iota(shuffleOrder.begin(), shuffleOrder.end(), 0);

    auto& random = juce::Random::getSystemRandom();
    for (size_t i = shuffleOrder.size(); i > 1; --i)
        std::swap(shuffleOrder[i - 1], shuffleOrder[(size_t)random.nextInt((int)i)]);
}

int DailyPlaylist::shufflePositionOf(int trackIndex) const {
    for (size_t i = 0; i < shuffleOrder.size(); ++i)
        if (shuffleOrder[i] == trackIndex)
            return (int)i;
    return -1;
}

int DailyPlaylist::nextIndex() const {
    if (tracks.empty() || currentIndex < 0)
        return -1;

    if (playMode == PlayMode::repeatOne)
        return currentIndex;

    if (playMode == PlayMode::shuffle) {
        const int position = shufflePositionOf(currentIndex);
        if (position < 0 || position >= (int)shuffleOrder.size() - 1)
            return -1;
        return shuffleOrder[(size_t)(position + 1)];
    }

    const int next = currentIndex + 1;
    if (next >= (int)tracks.size())
        return playMode == PlayMode::repeatAll ? 0 : -1;
    return next;
}

int DailyPlaylist::previousIndex() const {
    if (tracks.empty() || currentIndex < 0)
        return -1;

    if (playMode == PlayMode::repeatOne)
        return currentIndex;

    if (playMode == PlayMode::shuffle) {
        const int position = shufflePositionOf(currentIndex);
        if (position <= 0)
            return -1;
        return shuffleOrder[(size_t)(position - 1)];
    }

    const int previous = currentIndex - 1;
    if (previous < 0)
        return playMode == PlayMode::repeatAll ? (int)tracks.size() - 1 : -1;
    return previous;
}

juce::var DailyPlaylist::toJson() const {
    auto* root = new juce::DynamicObject();
    root->setProperty("formatVersion", playlistFormatVersion);
    root->setProperty("playMode", toString(playMode));
    root->setProperty("currentIndex", currentIndex);

    juce::Array<juce::var> trackArray;
    for (const auto& track : tracks) {
        auto* object = new juce::DynamicObject();
        object->setProperty("path", track.file.getFullPathName());
        object->setProperty("title", track.title);
        object->setProperty("artist", track.artist);
        object->setProperty("duration", track.durationSeconds);
        object->setProperty("playable", track.playable);
        object->setProperty("error", track.errorReason);
        trackArray.add(juce::var(object));
    }
    root->setProperty("tracks", trackArray);
    return juce::var(root);
}

DailyPlaylist DailyPlaylist::fromJson(const juce::var& json, bool* ok) {
    DailyPlaylist playlist;
    if (ok != nullptr)
        *ok = false;

    auto* object = json.getDynamicObject();
    if (object == nullptr)
        return playlist;

    const int version = object->getProperty("formatVersion");
    if (version != playlistFormatVersion)
        return playlist;

    playlist.setPlayMode(playModeFromString(object->getProperty("playMode").toString()));

    const juce::Array<juce::var>* trackArray = object->getProperty("tracks").getArray();
    if (trackArray == nullptr) {
        if (ok != nullptr)
            *ok = false;
        return playlist;
    }

    juce::Array<juce::File> files;
    std::vector<juce::String> titles, artists, errors;
    std::vector<double> durations;
    std::vector<bool> playable;

    for (const auto& entry : *trackArray) {
        auto* trackObject = entry.getDynamicObject();
        if (trackObject == nullptr)
            continue;
        const juce::File file(trackObject->getProperty("path").toString());
        files.add(file);
        titles.push_back(trackObject->getProperty("title").toString());
        artists.push_back(trackObject->getProperty("artist").toString());
        durations.push_back((double)trackObject->getProperty("duration"));
        const bool wasPlayable = (bool)trackObject->getProperty("playable");
        playable.push_back(wasPlayable);
        errors.push_back(trackObject->getProperty("error").toString());
    }

    playlist.addFiles(files);

    // Restore exactly what was saved; the controller re-checks file existence
    // and refreshes error state afterwards.
    for (size_t i = 0; i < titles.size() && i < (size_t)playlist.size(); ++i) {
        if (titles[i].isNotEmpty())
            playlist.tracks[i].title = titles[i];
        playlist.tracks[i].artist = artists[i];
        playlist.tracks[i].durationSeconds = durations[i];
        playlist.tracks[i].playable = playable[i];
        playlist.tracks[i].errorReason =
            playable[i] ? juce::String()
                        : (errors[i].isNotEmpty() ? errors[i] : juce::String("missing"));
    }

    playlist.setCurrentIndex((int)object->getProperty("currentIndex"));

    if (ok != nullptr)
        *ok = true;
    return playlist;
}
} // namespace castcue
