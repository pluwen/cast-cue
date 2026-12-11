// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "AudioEngine.h"
#include "DailyController.h"
#include "TestWav.h"

#include <catch2/catch_test_macros.hpp>

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

using castcue::AudioEngine;
using castcue::DailyController;

namespace {
/** JUCE broadcasters and audio formats want a message thread; make the test
    thread one so assertions pass in headless runs. */
struct MessageThreadScope {
    MessageThreadScope() { juce::MessageManager::getInstance()->setCurrentThreadAsMessageThread(); }
};

/** A controller wired the way the app wires it, but without an audio device:
    voices are started against a prepared player and nothing renders. */
struct ControllerFixture : MessageThreadScope {
    juce::AudioFormatManager manager;
    juce::TimeSliceThread thread{"daily-controller-tests"};
    juce::TemporaryFile settingsFile{".settings"};
    AudioEngine engine;
    juce::PropertiesFile::Options makeOptions() const {
        juce::PropertiesFile::Options opts;
        opts.applicationName = "castcue-daily-controller-tests";
        opts.filenameSuffix = "settings";
        opts.millisecondsBeforeSaving = 0;
        return opts;
    }
    juce::PropertiesFile settings{settingsFile.getFile(), makeOptions()};
    std::unique_ptr<DailyController> controller;

    ControllerFixture() {
        manager.registerBasicFormats();
        thread.startThread();

        controller = std::make_unique<DailyController>(engine, manager, settings);
        engine.getPlayer().prepareToPlay(512, 48000.0);
    }

    ~ControllerFixture() {
        controller.reset();
        engine.shutdown();
        thread.stopThread(1000);
    }

    void renderOneBlock(DailyController& target) {
        juce::AudioBuffer<float> buffer(2, 512);
        juce::AudioSourceChannelInfo info;
        info.buffer = &buffer;
        info.startSample = 0;
        info.numSamples = 512;
        target.getEngine().getPlayer().getNextAudioBlock(info);
        target.getEngine().getPlayer().pump();
    }
};
} // namespace

TEST_CASE("daily controller pauses and resumes via togglePlayPause", "[control][daily]") {
    ControllerFixture fixture;
    juce::TemporaryFile wavFile{".wav"};
    const juce::File wav = castcue::testhelpers::makeTestWav(wavFile.getFile().getParentDirectory(),
                                                             "toggle.wav", 2.0, 48000.0);
    fixture.controller->addFiles(juce::Array<juce::File>(wav));

    // Playing after an explicit start. The pending voice becomes active only
    // inside a render callback, so render one block the way the device would.
    fixture.controller->playTrack(0);
    fixture.renderOneBlock(*fixture.controller);
    CHECK(fixture.controller->isPlaying());
    CHECK_FALSE(fixture.controller->isPaused());

    // Pause: the voice must report inaudible but stay active.
    fixture.controller->togglePlayPause();
    CHECK(fixture.controller->isPlaying());
    CHECK(fixture.controller->isPaused());

    // Resume through the same toggle.
    fixture.controller->togglePlayPause();
    CHECK(fixture.controller->isPlaying());
    CHECK_FALSE(fixture.controller->isPaused());

    // A pause clicked while already paused is a no-op toggle that resumes.
    fixture.controller->togglePlayPause();
    CHECK(fixture.controller->isPaused());
}
