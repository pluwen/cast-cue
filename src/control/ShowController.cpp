// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "ShowController.h"

#include "AudioEngine.h"
#include "FormatRegistry.h"

#include <atomic>
#include <functional>

namespace castcue {

/** Bridge from the headless transport to the real audio engine. */
class ShowController::EngineHooks : public ShowTransportHooks {
public:
    EngineHooks(AudioEngine& engineToUse, juce::AudioFormatManager& formatManagerToUse)
        : engine(engineToUse), formatManager(formatManagerToUse) {}

    void playCue(const Cue& cue) override {
        // The transport only calls this for playable cues; a reader that
        // still fails marks the cue broken instead of blocking the show.
        juce::AudioFormatReader* reader = formatManager.createReaderFor(cue.file);
        if (reader == nullptr) {
            if (onCueBroken != nullptr)
                onCueBroken(cue.id.toString());
            return;
        }

        const float linearGain =
            juce::Decibels::decibelsToGain((float)cue.volumeDb, /* minusInfinityDb */ -60.0f);
        engine.getShowPlayer().startVoice(reader, cue.id.toString(), linearGain,
                                          (float)cue.fadeInSeconds);
    }

    void stopCue(const juce::String& id) override {
        // Fade-out length: the armed cue knows its own fade; the hook does not
        // carry the Cue, so use a short musical default (150 ms).
        engine.getShowPlayer().stopVoice(id, 0.15f);
    }

    void stopAll() override { engine.getShowPlayer().stopAllVoices(0.15f); }

    bool anyVoiceActive() const override { return engine.getShowPlayer().anyVoiceActive(); }

    std::function<void(const juce::String&)> onCueBroken;
    AudioEngine& engine;
    juce::AudioFormatManager& formatManager;
};

ShowController::ShowController(AudioEngine& engineToUse, juce::AudioFormatManager& managerToUse)
    : engine(engineToUse), formatManager(managerToUse),
      hooks(std::make_unique<EngineHooks>(engineToUse, managerToUse)), transport(*hooks) {
    hooks->onCueBroken = [this](const juce::String& id) {
        transport.getShow().setCuePlaybackState(id, 0.0, false, "cannot decode");
        showChanged.sendSynchronousChangeMessage();
    };
    startTimerHz(30);
}

ShowController::~ShowController() {
    stopTimer();
    alive->store(false);
    scanPool.removeAllJobs(true, 100);
    // A timer tick can no longer fire; clear any voices before the engine dies.
    engine.getShowPlayer().stopAllVoices(0.05f);
    engine.getShowPlayer().pump();
}

void ShowController::timerCallback() {
    // Reap finished voices, then let the transport notice silence.
    engine.getShowPlayer().pump();
    transport.acknowledgeAllSilent();
}

void ShowController::addCue(const juce::File& file) {
    Cue cue;
    cue.file = file;
    cue.name = file.getFileNameWithoutExtension();
    const juce::String id = transport.getShow().addCue(cue);
    scheduleScan(id, file);
    markDirty();
}

void ShowController::addCues(const juce::Array<juce::File>& files) {
    for (const auto& file : files)
        addCue(file);
}

// Formats the engine's AudioFormatManager can actually decode on macOS:
// CoreAudio (wav/aiff/caf/m4a/aac), FLAC, MP3, Ogg Vorbis. Extensions that
// JUCE cannot decode here (wma/ape/alac/opus) are deliberately excluded so
// the browser never offers a file that would only end up as a red row.
const char* ShowController::audioFileMask =
    "*.wav;*.aif;*.aiff;*.caf;*.flac;*.mp3;*.ogg;*.m4a;*.aac";

bool ShowController::isSupportedAudio(const juce::File& file) {
    const juce::String extension = file.getFileExtension().toLowerCase();
    const juce::StringArray extensions = juce::StringArray::fromTokens(audioFileMask, ";", "");
    for (const auto& pattern : extensions) {
        if (extension == pattern.fromFirstOccurrenceOf("*", false, false))
            return true;
    }
    return false;
}

void ShowController::addFolder(const juce::File& folder) {
    if (!folder.isDirectory())
        return;
    juce::Array<juce::File> found;
    folder.findChildFiles(found,
                          juce::File::findFilesAndDirectories + juce::File::ignoreHiddenFiles, true,
                          audioFileMask);
    // findChildFiles also matches directories by the mask; keep files only.
    juce::Array<juce::File> audioFiles;
    for (const auto& file : found)
        if (file.existsAsFile() && isSupportedAudio(file))
            audioFiles.add(file);
    addCues(audioFiles);
}

void ShowController::removeCues(const std::vector<int>& sortedIndices) {
    // Stop the voices of cues that are about to disappear.
    auto& show = transport.getShow();
    for (int index : sortedIndices) {
        if (index >= 0 && index < show.size())
            engine.getShowPlayer().stopVoice(show.cueAt(index).id.toString(), 0.15f);
    }
    show.removeCues(sortedIndices, nullptr);
    markDirty();
}

void ShowController::clearShow() {
    const int count = transport.getShow().size();
    std::vector<int> all;
    all.reserve((size_t)count);
    for (int i = 0; i < count; ++i)
        all.push_back(i);
    removeCues(all);
}

void ShowController::setStandby(int index) {
    transport.standby(index);
}

void ShowController::go() {
    transport.go();
}

void ShowController::stop() {
    transport.stop();
}

void ShowController::panic() {
    transport.panic();
}

void ShowController::audition(int index) {
    auto& show = transport.getShow();
    if (!juce::isPositiveAndBelow(index, show.size()))
        return;
    const Cue& cue = show.cueAt(index);
    if (!cue.playable)
        return;
    // A previous audition voice is replaced by the new one.
    stopAudition();
    juce::AudioFormatReader* reader = formatManager.createReaderFor(cue.file);
    if (reader == nullptr)
        return;
    const float linearGain =
        juce::Decibels::decibelsToGain((float)cue.volumeDb, /* minusInfinityDb */ -60.0f);
    engine.getShowPlayer().startVoice(reader, auditionVoiceId, linearGain, 0.0f);
}

void ShowController::stopAudition() {
    engine.getShowPlayer().stopVoice(auditionVoiceId, 0.1f);
}

double ShowController::getCuePositionSeconds(const juce::String& id) const {
    auto& showPlayer = engine.getShowPlayer();
    const double pos = showPlayer.getVoicePositionSeconds(id);
    return pos >= 0.0 ? pos : showPlayer.getVoicePositionSeconds(auditionVoiceId);
}

void ShowController::seekCue(const juce::String& id, double seconds) {
    auto& showPlayer = engine.getShowPlayer();
    if (showPlayer.getVoicePositionSeconds(id) >= 0.0)
        showPlayer.seekVoice(id, seconds);
    else if (showPlayer.getVoicePositionSeconds(auditionVoiceId) >= 0.0)
        showPlayer.seekVoice(auditionVoiceId, seconds);
}

void ShowController::moveCue(int fromIndex, int toIndex) {
    transport.getShow().moveCue(fromIndex, toIndex);
    markDirty();
    showChanged.sendSynchronousChangeMessage();
}

void ShowController::setCueName(const juce::String& id, const juce::String& name) {
    transport.getShow().setCueName(id, name);
    markDirty();
    showChanged.sendSynchronousChangeMessage();
}

void ShowController::setCueVolumeDb(const juce::String& id, double volumeDb) {
    transport.getShow().setCueVolumeDb(id, volumeDb);
    markDirty();
    showChanged.sendSynchronousChangeMessage();
}

void ShowController::setCueFades(const juce::String& id, double fadeInSeconds,
                                 double fadeOutSeconds) {
    transport.getShow().setCueFades(id, fadeInSeconds, fadeOutSeconds);
    markDirty();
    showChanged.sendSynchronousChangeMessage();
}

bool ShowController::saveShow(const juce::File& file) {
    const juce::String json = juce::JSON::toString(transport.getShow().toJson());
    if (!file.getParentDirectory().createDirectory())
        return false;
    if (!file.replaceWithText(json))
        return false;
    showFile = file;
    dirty = false;
    fileChanged.sendSynchronousChangeMessage();
    return true;
}

bool ShowController::openShow(const juce::File& file) {
    bool ok = false;
    Show loaded = Show::fromJson(juce::JSON::parse(file), &ok);
    if (!ok)
        return false;

    // Replace the cue list. Voices are stopped first: the ids the transport
    // knows disappear. Cues are re-added through the normal path so every
    // file is re-scanned against the current file system (durations refresh,
    // missing files show up in red).
    engine.getShowPlayer().stopAllVoices(0.05f);
    clearShow();
    for (int i = 0; i < loaded.size(); ++i) {
        const juce::String id = transport.getShow().addCue(loaded.cueAt(i));
        scheduleScan(id, loaded.cueAt(i).file);
    }
    showFile = file;
    dirty = false;
    showChanged.sendSynchronousChangeMessage();
    fileChanged.sendSynchronousChangeMessage();
    return true;
}

void ShowController::markDirty() {
    dirty = true;
    showChanged.sendSynchronousChangeMessage();
    fileChanged.sendSynchronousChangeMessage();
}

void ShowController::scheduleScan(const juce::String& cueId, const juce::File& file) {
    auto aliveFlag = alive;
    scanPool.addJob([this, aliveFlag, cueId, file]() {
        const double duration = FormatRegistry::probeDuration(formatManager, file);
        const bool playable = duration > 0.0;

        juce::MessageManager::callAsync([this, aliveFlag, cueId, duration, playable]() {
            if (!aliveFlag->load())
                return;
            auto& show = transport.getShow();
            if (playable)
                show.setCuePlaybackState(cueId, duration, true, {});
            else
                show.setCuePlaybackState(cueId, 0.0, false, "cannot decode");
            showChanged.sendSynchronousChangeMessage();
        });
    });
}
} // namespace castcue
