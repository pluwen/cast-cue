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
    showChanged.sendSynchronousChangeMessage();
}

void ShowController::addCues(const juce::Array<juce::File>& files) {
    for (const auto& file : files)
        addCue(file);
}

void ShowController::removeCues(const std::vector<int>& sortedIndices) {
    // Stop the voices of cues that are about to disappear.
    auto& show = transport.getShow();
    for (int index : sortedIndices) {
        if (index >= 0 && index < show.size())
            engine.getShowPlayer().stopVoice(show.cueAt(index).id.toString(), 0.15f);
    }
    show.removeCues(sortedIndices, nullptr);
    showChanged.sendSynchronousChangeMessage();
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
