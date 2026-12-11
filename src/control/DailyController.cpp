// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "DailyController.h"

#include "AudioEngine.h"
#include "FormatRegistry.h"
#include "NaturalSort.h"
#include "TagReader.h"

#include <algorithm>

namespace castcue {
namespace {
constexpr double preloadLeadSeconds = 8.0;
} // namespace

DailyController::DailyController(AudioEngine& engineToUse,
                                 juce::AudioFormatManager& formatManagerToUse,
                                 juce::PropertiesFile& settingsToUse)
    : engine(engineToUse), formatManager(formatManagerToUse), settings(settingsToUse) {
    volume = (float)settings.getDoubleValue("audio/volume", 0.8);
    muted = settings.getBoolValue("audio/muted", false);
    applyVolume();

    engine.getPlayer().onTrackSwitched = [this](int index) {
        playlist.setCurrentIndex(index);
        transportChanged.sendChangeMessage();
    };

    engine.getPlayer().onListEnded = [this] { transportChanged.sendChangeMessage(); };

    engine.getDeviceManager().addChangeListener(this);
    startTimer(200);
}

DailyController::~DailyController() {
    alive->store(false, std::memory_order_release);
    stopTimer();
    engine.getDeviceManager().removeChangeListener(this);
    engine.getPlayer().onTrackSwitched = nullptr;
    engine.getPlayer().onListEnded = nullptr;
    metadataPool.removeAllJobs(true, 2000);
    engine.getPlayer().stopAllVoices();
    savePlaylistNow();
}

void DailyController::addFiles(const juce::Array<juce::File>& files) {
    const int firstNew = playlist.size();
    playlist.addFiles(files);
    playlistChanged.sendChangeMessage();

    for (int i = 0; i < files.size(); ++i)
        scheduleMetadataJob(firstNew + i, files.getReference(i));
}

void DailyController::addFolder(const juce::File& folder) {
    juce::Array<juce::File> found;
    for (juce::RangedDirectoryIterator iterator(folder, /* recursive */ true, "*",
                                                juce::File::findFiles);
         iterator != juce::RangedDirectoryIterator(); ++iterator)
        if (FormatRegistry::looksLikeAudioFile(iterator->getFile()))
            found.add(iterator->getFile());

    std::sort(found.begin(), found.end(), [](const juce::File& a, const juce::File& b) {
        return naturalCompare(a.getFileName(), b.getFileName()) < 0;
    });

    if (!found.isEmpty())
        addFiles(found);
}

void DailyController::removeTracks(const juce::Array<int>& sortedIndices) {
    playlist.removeTracks(sortedIndices);
    playlistChanged.sendChangeMessage();
    transportChanged.sendChangeMessage();
}

void DailyController::clearPlaylist() {
    engine.getPlayer().stopAllVoices();
    playlist.clear();
    playlistChanged.sendChangeMessage();
    transportChanged.sendChangeMessage();
}

void DailyController::moveTrack(int fromIndex, int toIndex) {
    playlist.moveTrack(fromIndex, toIndex);
    playlistChanged.sendChangeMessage();
}

void DailyController::playTrack(int index) {
    if (index < 0 || index >= playlist.size())
        return;
    if (!playlist.trackAt(index).playable)
        return;

    playlist.setCurrentIndex(index);
    startCurrentTrack(0.0);
}

void DailyController::startCurrentTrack(double startSeconds) {
    const int index = playlist.getCurrentIndex();
    if (index < 0) {
        engine.getPlayer().stopAllVoices();
        transportChanged.sendChangeMessage();
        return;
    }

    auto* reader = formatManager.createReaderFor(playlist.trackAt(index).file);
    if (reader == nullptr) {
        playlist.setTrackError(index, "unsupported");
        playlistChanged.sendChangeMessage();
        transportChanged.sendChangeMessage();
        return;
    }

    // The one-time resume from the last session applies when its track is
    // started again.
    double effectiveStart = startSeconds;
    if (index == pendingResumeIndex) {
        effectiveStart = pendingResumeSeconds;
        pendingResumeIndex = -1;
        pendingResumeSeconds = 0.0;
    }

    engine.getPlayer().startVoice(reader, index, effectiveStart);
    transportChanged.sendChangeMessage();
}

void DailyController::togglePlayPause() {
    auto& player = engine.getPlayer();

    if (!player.hasActiveVoice()) {
        playTrack(playlist.getCurrentIndex() >= 0 ? playlist.getCurrentIndex() : 0);
        return;
    }

    // Playing: pause. Paused: resume. isAudible() is false while a pause is
    // pending or the voice is faded out, so it is the toggle discriminator.
    player.setPaused(player.isAudible());
    transportChanged.sendChangeMessage();
}

void DailyController::stop() {
    engine.getPlayer().stopAllVoices();
    transportChanged.sendChangeMessage();
}

void DailyController::next() {
    const int index = playlist.nextIndex();
    if (index >= 0)
        playTrack(index);
}

void DailyController::previous() {
    const int index = playlist.previousIndex();
    if (index >= 0)
        playTrack(index);
}

void DailyController::seekToSeconds(double seconds) {
    engine.getPlayer().seekToSeconds(seconds);
}

void DailyController::setPlayMode(PlayMode mode) {
    playlist.setPlayMode(mode);
    transportChanged.sendChangeMessage();
}

void DailyController::setVolume(float linearGain) {
    volume = juce::jlimit(0.0f, 1.0f, linearGain);
    muted = false;
    applyVolume();
    transportChanged.sendChangeMessage();
}

void DailyController::toggleMute() {
    muted = !muted;
    applyVolume();
    transportChanged.sendChangeMessage();
}

void DailyController::applyVolume() {
    engine.getPlayer().setMasterVolume(muted ? 0.0f : volume);
    engine.getShowPlayer().setMasterVolume(muted ? 0.0f : volume);
    settings.setValue("audio/volume", (double)volume);
    settings.setValue("audio/muted", muted);
}

double DailyController::getPositionSeconds() const {
    return engine.getPlayer().getPositionSeconds();
}

double DailyController::getDurationSeconds() const {
    return engine.getPlayer().getDurationSeconds();
}

int DailyController::getCurrentTrackIndex() const {
    return engine.getPlayer().getCurrentTrackIndex();
}

bool DailyController::isPlaying() const {
    return engine.getPlayer().hasActiveVoice();
}

bool DailyController::isPaused() const {
    return engine.getPlayer().hasActiveVoice() && !engine.getPlayer().isAudible();
}

void DailyController::timerCallback() {
    engine.tick();
    engine.getPlayer().pump();

    auto& player = engine.getPlayer();

    // Preload the next track shortly before the current one ends so the
    // switch is gapless.
    if (player.isAudible() && !player.hasPendingVoice()) {
        const double remaining = player.getDurationSeconds() - player.getPositionSeconds();
        if (remaining > 0.0 && remaining < preloadLeadSeconds) {
            const int index = playlist.nextIndex();
            if (index >= 0) {
                auto* reader = formatManager.createReaderFor(playlist.trackAt(index).file);
                if (reader != nullptr)
                    player.prepareNextVoice(reader, index);
            }
        }
    }

    // Periodic position autosave (once per second of playback).
    if (player.isAudible()) {
        const int second = (int)player.getPositionSeconds();
        if (second != lastSavedPositionSecond) {
            lastSavedPositionSecond = second;
            settings.setValue("daily/lastPositionSeconds", player.getPositionSeconds());
            settings.setValue("daily/lastTrackIndex", player.getCurrentTrackIndex());
            settings.saveIfNeeded();
        }
    }
}

void DailyController::changeListenerCallback(juce::ChangeBroadcaster* source) {
    if (source == &engine.getDeviceManager()) {
        // Device setup changed (selector, hot plug, system default): persist.
        if (auto xml = engine.getDeviceManager().createStateXml()) {
            settings.setValue("audio/deviceState", xml->toString());
            settings.saveIfNeeded();
        }
        engine.tick();
        transportChanged.sendChangeMessage();
    }
}

void DailyController::scheduleMetadataJob(int index, const juce::File& file) {
    auto aliveFlag = alive;

    metadataPool.addJob([this, aliveFlag, index, file] {
        if (!aliveFlag->load(std::memory_order_acquire))
            return;

        TrackMetadata metadata = TagReader::read(file);
        bool decodable = true;
        {
            // Decodability check on this background thread; the format list
            // itself is stable after startup.
            juce::AudioFormatReader* testReader = formatManager.createReaderFor(file);
            if (testReader == nullptr) {
                decodable = false;
            } else if (metadata.durationSeconds <= 0.0) {
                metadata.durationSeconds =
                    (double)testReader->lengthInSamples / juce::jmax(1.0, testReader->sampleRate);
            }
            delete testReader;
        }

        juce::MessageManager::callAsync([this, aliveFlag, index, metadata, decodable] {
            if (!aliveFlag->load(std::memory_order_acquire))
                return;

            if (decodable)
                playlist.setTrackMetadata(index, metadata.title, metadata.artist,
                                          metadata.durationSeconds);
            else
                playlist.setTrackError(index, "unsupported");
            playlistChanged.sendChangeMessage();
        });
    });
}

void DailyController::savePlaylistNow() {
    settings.setValue("daily/playlist", juce::JSON::toString(playlist.toJson()));
    settings.saveIfNeeded();
}

void DailyController::restoreState() {
    const auto json = juce::JSON::parse(settings.getValue("daily/playlist", "{}"));
    bool ok = false;
    playlist = DailyPlaylist::fromJson(json, &ok);

    // Refresh playability: files may have moved or disappeared since.
    for (int i = 0; i < playlist.size(); ++i) {
        if (!playlist.trackAt(i).file.existsAsFile())
            playlist.setTrackError(i, "missing");
    }

    playlistChanged.sendChangeMessage();

    if (settings.getBoolValue("general/resumePosition", true)) {
        pendingResumeIndex = settings.getIntValue("daily/lastTrackIndex", -1);
        pendingResumeSeconds = settings.getDoubleValue("daily/lastPositionSeconds", 0.0);
        if (pendingResumeIndex >= 0 && pendingResumeIndex < playlist.size() &&
            playlist.trackAt(pendingResumeIndex).playable) {
            playlist.setCurrentIndex(pendingResumeIndex);
            transportChanged.sendChangeMessage();
        } else {
            pendingResumeIndex = -1;
            pendingResumeSeconds = 0.0;
        }
    }
}

bool DailyController::getFollowSystemDefaultDevice() const {
    return settings.getBoolValue("audio/followSystemDefault", true);
}

void DailyController::setFollowSystemDefaultDevice(bool follow) {
    settings.setValue("audio/followSystemDefault", follow);
    settings.saveIfNeeded();

    AudioEngine::OutputConfig config;
    config.followSystemDefault = follow;
    config.deviceStateXml = follow ? juce::String() : settings.getValue("audio/deviceState", {});
    engine.applyOutputConfig(config);
}

juce::String DailyController::getDeviceStateXml() const {
    return settings.getValue("audio/deviceState", {});
}
} // namespace castcue
