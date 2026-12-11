// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "AudioEngine.h"
#include "ShowController.h"
#include "TestWav.h"
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

using Catch::Approx;

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

using castcue::AudioEngine;
using castcue::ShowController;
using castcue::testhelpers::makeTestWav;

namespace {
struct MessageThreadScope {
    MessageThreadScope() { juce::MessageManager::getInstance()->setCurrentThreadAsMessageThread(); }
};

/** A controller wired the way the app wires it, without an audio device. */
struct ShowControllerFixture : MessageThreadScope {
    juce::AudioFormatManager manager;
    juce::TimeSliceThread thread{"show-controller-tests"};
    AudioEngine engine;
    std::unique_ptr<ShowController> controller;

    ShowControllerFixture() {
        manager.registerBasicFormats();
        thread.startThread();
        controller = std::make_unique<ShowController>(engine, manager);
        engine.getPlayer().prepareToPlay(512, 48000.0);
    }

    ~ShowControllerFixture() {
        controller.reset();
        engine.shutdown();
        thread.stopThread(1000);
    }
};
} // namespace

TEST_CASE("show controller saves and opens project files", "[show][controller]") {
    ShowControllerFixture fixture;
    auto& controller = *fixture.controller;
    juce::TemporaryFile wavDir{".wav"};
    const juce::File dir = wavDir.getFile().getParentDirectory();
    const juce::File intro = makeTestWav(dir, "intro.wav", 0.3);
    const juce::File outro = makeTestWav(dir, "outro.wav", 0.3);

    SECTION("save writes a file and clears the dirty flag") {
        juce::TemporaryFile project{".castcue"};
        controller.addCue(intro);
        REQUIRE(controller.isDirty());
        REQUIRE_FALSE(controller.getShowFile().existsAsFile());

        REQUIRE(controller.saveShow(project.getFile()));
        REQUIRE_FALSE(controller.isDirty());
        REQUIRE(controller.getShowFile() == project.getFile());
        REQUIRE(project.getFile().existsAsFile());
    }

    SECTION("save, edit, open restores the saved cue list") {
        juce::TemporaryFile project{".castcue"};
        controller.addCue(intro);
        REQUIRE(controller.saveShow(project.getFile()));

        controller.addCue(outro);
        REQUIRE(controller.getTransport().getShow().size() == 2);
        REQUIRE(controller.isDirty());

        REQUIRE(controller.openShow(project.getFile()));
        auto& show = controller.getTransport().getShow();
        REQUIRE(show.size() == 1);
        REQUIRE(show.cueAt(0).file == intro);
        REQUIRE_FALSE(controller.isDirty());
    }

    SECTION("opening a malformed file fails and keeps the current show") {
        juce::TemporaryFile bad{".castcue"};
        bad.getFile().replaceWithText("this is not json");

        controller.addCue(intro);
        REQUIRE_FALSE(controller.openShow(bad.getFile()));
        REQUIRE(controller.getTransport().getShow().size() == 1);
    }

    SECTION("opening a missing file fails") {
        REQUIRE_FALSE(controller.openShow(juce::File::getSpecialLocation(juce::File::tempDirectory)
                                              .getChildFile("no-such-show-9f3e1d.castcue")));
    }

    SECTION("opening a valid file clears the previous cue list") {
        juce::TemporaryFile project{".castcue"};
        {
            castcue::Show fresh;
            castcue::Cue cue;
            cue.file = outro;
            cue.name = "Only";
            fresh.addCue(cue);
            project.getFile().replaceWithText(juce::JSON::toString(fresh.toJson()));
        }

        controller.addCue(intro);
        controller.addCue(outro);
        REQUIRE(controller.openShow(project.getFile()));
        auto& show = controller.getTransport().getShow();
        REQUIRE(show.size() == 1);
        REQUIRE(show.cueAt(0).name == "Only");
        // Standby resets: a freshly loaded show starts idle.
        REQUIRE(show.getStandbyIndex() == -1);
        REQUIRE_FALSE(controller.isDirty());
    }
}

TEST_CASE("show controller imports folders with an audio whitelist", "[show][controller]") {
    ShowControllerFixture fixture;
    auto& controller = *fixture.controller;
    juce::TemporaryFile root{".dir"};
    const juce::File dir = root.getFile().getParentDirectory().getChildFile("castcue-audio-test");
    dir.createDirectory();
    const juce::File nested = dir.getChildFile("nested");
    nested.createDirectory();

    const juce::File wav = makeTestWav(dir, "one.wav", 0.2);
    const juce::File deep = makeTestWav(nested, "two.flac", 0.2);
    const juce::File text = dir.getChildFile("notes.txt");
    text.replaceWithText("not audio");
    // An extension the engine cannot decode must be ignored.
    const juce::File ape = dir.getChildFile("broken.ape");
    ape.replaceWithText("placeholder");

    SECTION("addFolder imports supported audio recursively") {
        controller.addFolder(dir);
        auto& show = controller.getTransport().getShow();
        REQUIRE(show.size() == 2);
    }

    SECTION("isSupportedAudio matches the browser mask") {
        REQUIRE(castcue::ShowController::isSupportedAudio(wav));
        REQUIRE(castcue::ShowController::isSupportedAudio(deep));
        REQUIRE_FALSE(castcue::ShowController::isSupportedAudio(text));
        REQUIRE_FALSE(castcue::ShowController::isSupportedAudio(ape));
    }

    SECTION("a missing folder is a no-op") {
        controller.addFolder(dir.getChildFile("does-not-exist"));
        REQUIRE(controller.getTransport().getShow().size() == 0);
    }
}

TEST_CASE("show controller edits cue properties and auditions", "[show][controller]") {
    ShowControllerFixture fixture;
    auto& controller = *fixture.controller;
    juce::TemporaryFile root{".dir"};
    const juce::File dir =
        root.getFile().getParentDirectory().getChildFile("castcue-cue-edit-test");
    dir.createDirectory();
    const juce::File wav = makeTestWav(dir, "cue.wav", 0.2);
    controller.addCues({wav});

    auto& show = controller.getTransport().getShow();
    REQUIRE(show.size() == 1);
    const juce::String id = show.cueAt(0).id.toString();

    SECTION("rename, volume and fades update the cue and mark it dirty") {
        controller.setCueName(id, "Prelude");
        REQUIRE(show.cueAt(0).name == "Prelude");
        REQUIRE(controller.isDirty());

        controller.setCueVolumeDb(id, -3.5);
        REQUIRE(show.cueAt(0).volumeDb == Approx(-3.5));

        controller.setCueFades(id, 1.0, 2.0);
        REQUIRE(show.cueAt(0).fadeInSeconds == Approx(1.0));
        REQUIRE(show.cueAt(0).fadeOutSeconds == Approx(2.0));
    }

    SECTION("moveCue reorders rows and keeps the ids") {
        const juce::File second = makeTestWav(dir, "second.wav", 0.2);
        controller.addCues({second});
        const juce::String firstId = id;
        const juce::String secondId = show.cueAt(1).id.toString();

        controller.moveCue(0, 1);
        REQUIRE(show.cueAt(1).id.toString() == firstId);
        REQUIRE(show.cueAt(0).id.toString() == secondId);
        // The armed row must follow its cue.
        show.setStandbyIndex(0);
        controller.moveCue(0, 1);
        REQUIRE(show.getStandbyIndex() == 1);
    }

    SECTION("audition plays through the engine without touching the transport") {
        const castcue::TransportState before = controller.getTransport().getState();
        controller.audition(0);
        REQUIRE(controller.getEngine().getShowPlayer().anyVoiceActive());
        REQUIRE(controller.getTransport().getState() == before);
        controller.stopAudition();
    }

    SECTION("audition ignores broken cues and out-of-range rows") {
        controller.audition(1);
        REQUIRE_FALSE(controller.getEngine().getShowPlayer().anyVoiceActive());
    }
}
