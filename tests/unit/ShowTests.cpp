// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "Show.h"

#include <juce_core/juce_core.h>

using castcue::Cue;
using castcue::CueType;
using castcue::Show;

namespace {
juce::File fakeFile(int number) {
    return juce::File::getCurrentWorkingDirectory().getChildFile("fixture" + juce::String(number) +
                                                                 ".wav");
}

Cue makeCue(int number) {
    Cue cue;
    cue.name = "Cue " + juce::String(number);
    cue.file = fakeFile(number);
    return cue;
}
} // namespace

TEST_CASE("cue add, move and remove keep the standby pointer consistent", "[model]") {
    Show show;
    const juce::String first = show.addCue(makeCue(1));
    const juce::String second = show.addCue(makeCue(2));
    const juce::String third = show.addCue(makeCue(3));
    show.addCue(makeCue(4));
    REQUIRE(show.size() == 4);
    REQUIRE(first != second);

    show.setStandbyIndex(2);
    REQUIRE(show.getStandbyIndex() == 2);
    REQUIRE(show.nextIndex() == 3);

    // Moving the standby cue keeps it standing by.
    show.moveCue(2, 0);
    REQUIRE(show.getStandbyIndex() == 0);
    REQUIRE(show.cueAt(0).id.toString() == third);

    // Removing the standby cue clears the pointer.
    show.removeCues({0}, nullptr);
    REQUIRE(show.size() == 3);
    REQUIRE(show.getStandbyIndex() == -1);
    REQUIRE(show.nextIndex() == 0);

    // Removing a cue before the standby shifts it down.
    show.setStandbyIndex(1);
    show.removeCues({0}, nullptr);
    REQUIRE(show.getStandbyIndex() == 0);

    // Removing a cue after the standby keeps it in place.
    show.setStandbyIndex(0);
    show.removeCues({1}, nullptr);
    REQUIRE(show.size() == 1);
    REQUIRE(show.getStandbyIndex() == 0);
    REQUIRE(show.cueAt(0).id.toString() == second);
}

TEST_CASE("out-of-range and duplicate removal indices are ignored safely", "[model]") {
    Show show;
    show.addCue(makeCue(1));
    show.addCue(makeCue(2));
    show.addCue(makeCue(3));

    // Index 5 is out of range; the duplicated index 1 removes its cue once.
    show.removeCues({5, 1, 1}, nullptr);
    REQUIRE(show.size() == 2);
    REQUIRE(show.cueAt(0).name == "Cue 1");
    REQUIRE(show.cueAt(1).name == "Cue 3");
}

TEST_CASE("standby pointer and nextIndex walk the show and hit the end", "[model]") {
    Show show;
    REQUIRE(show.nextIndex() == -1); // empty show

    show.addCue(makeCue(1));
    show.addCue(makeCue(2));
    REQUIRE(show.nextIndex() == 0); // nothing standing by: GO starts the show

    show.setStandbyIndex(0);
    REQUIRE(show.nextIndex() == 1);
    show.setStandbyIndex(1);
    REQUIRE(show.nextIndex() == -1); // end of show

    show.setStandbyIndex(7);
    REQUIRE(show.getStandbyIndex() == -1); // out of range clamps to none
    show.setStandbyIndex(-3);
    REQUIRE(show.getStandbyIndex() == -1);
}

TEST_CASE("undo and redo round-trip structural edits", "[model]") {
    Show show;
    juce::UndoManager undo;

    const juce::String a = show.addCue(makeCue(1), &undo);
    const juce::String b = show.addCue(makeCue(2), &undo);
    const juce::String c = show.addCue(makeCue(3), &undo);
    REQUIRE(show.size() == 3);

    // Undoing the last add removes the cue again; redoing brings it back.
    REQUIRE(undo.canUndo());
    undo.undo();
    REQUIRE(show.size() == 2);
    REQUIRE(undo.canRedo());
    undo.redo();
    REQUIRE(show.size() == 3);
    REQUIRE(show.cueAt(2).id.toString() == c);

    show.setStandbyIndex(2);
    show.moveCue(2, 0, &undo);
    REQUIRE(show.getStandbyIndex() == 0);
    undo.undo();
    REQUIRE(show.cueAt(2).id.toString() == c); // the moved cue returned to its slot
    REQUIRE(show.getStandbyIndex() == 2);      // standby followed its cue back
    undo.redo();
    REQUIRE(show.getStandbyIndex() == 0);

    show.removeCues({0, 1}, &undo);
    REQUIRE(show.size() == 1);
    REQUIRE(show.cueAt(0).id.toString() == b);
    undo.undo();
    REQUIRE(show.size() == 3);
    // Removed cues return to the slots they were removed from.
    REQUIRE(show.cueAt(0).id.toString() == c);
    REQUIRE(show.cueAt(1).id.toString() == a);
    REQUIRE(show.cueAt(2).id.toString() == b);
}

TEST_CASE("undo and redo round-trip property edits", "[model]") {
    Show show;
    juce::UndoManager undo;
    const juce::String id = show.addCue(makeCue(1), &undo);

    show.setCueName(id, "Intro", &undo);
    show.setCueVolumeDb(id, -3.5, &undo);
    show.setCueFades(id, 0.5, 2.0, &undo);
    REQUIRE(show.cueById(id)->name == "Intro");
    REQUIRE(show.cueById(id)->volumeDb == Catch::Approx(-3.5));
    REQUIRE(show.cueById(id)->fadeInSeconds == Catch::Approx(0.5));
    REQUIRE(show.cueById(id)->fadeOutSeconds == Catch::Approx(2.0));

    undo.undo(); // revert fades
    REQUIRE(show.cueById(id)->fadeOutSeconds == Catch::Approx(0.0).margin(1e-12));
    undo.undo(); // revert volume
    REQUIRE(show.cueById(id)->volumeDb == Catch::Approx(0.0).margin(1e-12));
    undo.undo(); // revert name
    REQUIRE(show.cueById(id)->name == "Cue 1");
    undo.redo();
    REQUIRE(show.cueById(id)->name == "Intro");

    // Setting the same value is a no-op and must not consume undo history.
    const bool hadUndo = undo.canUndo();
    show.setCueName(id, "Intro", &undo);
    REQUIRE(undo.canUndo() == hadUndo);
}

TEST_CASE("unknown cue ids are ignored by every mutator", "[model]") {
    Show show;
    juce::UndoManager undo;
    show.addCue(makeCue(1));

    show.setCueName("missing", "x", &undo);
    show.setCueVolumeDb("missing", -6.0, &undo);
    show.setCueFades("missing", 1.0, 1.0, &undo);
    show.setCueFile("missing", fakeFile(9), &undo);
    show.setCuePlaybackState("missing", 1.0, false, "broken");

    REQUIRE(show.size() == 1);
    REQUIRE_FALSE(undo.canUndo()); // nothing was recorded
}

TEST_CASE("playback state refresh is not undoable and updates scan results", "[model]") {
    Show show;
    juce::UndoManager undo;
    const juce::String id = show.addCue(makeCue(1), &undo);

    show.setCuePlaybackState(id, 12.5, false, "unsupported container");
    const Cue* cue = show.cueById(id);
    REQUIRE(cue->durationSeconds == Catch::Approx(12.5));
    REQUIRE_FALSE(cue->playable);
    REQUIRE(cue->errorReason == "unsupported container");

    undo.undo(); // reverts the add, not the scan result
    REQUIRE(show.size() == 0);
}

TEST_CASE("json round-trip preserves cues and the standby pointer", "[model]") {
    Show show;
    const juce::String a = show.addCue(makeCue(1));
    const juce::String b = show.addCue(makeCue(2));
    show.setCueName(a, "Intro");
    show.setCueVolumeDb(a, -2.5);
    show.setCueFades(a, 0.25, 1.5);
    show.setCuePlaybackState(a, 95.0, true, {});
    show.setCuePlaybackState(b, 0.0, false, "file is missing");
    show.setStandbyIndex(1);

    bool ok = false;
    const Show restored = Show::fromJson(show.toJson(), &ok);
    REQUIRE(ok);
    REQUIRE(restored.size() == 2);
    REQUIRE(restored.getStandbyIndex() == 1);

    const Cue* restoredA = restored.cueById(a);
    REQUIRE(restoredA != nullptr);
    REQUIRE(restoredA->name == "Intro");
    REQUIRE(restoredA->volumeDb == Catch::Approx(-2.5));
    REQUIRE(restoredA->fadeInSeconds == Catch::Approx(0.25));
    REQUIRE(restoredA->fadeOutSeconds == Catch::Approx(1.5));
    REQUIRE(restoredA->durationSeconds == Catch::Approx(95.0));
    REQUIRE(restoredA->playable);
    REQUIRE(restoredA->file == fakeFile(1));

    const Cue* restoredB = restored.cueById(b);
    REQUIRE(restoredB != nullptr);
    REQUIRE_FALSE(restoredB->playable);
    REQUIRE(restoredB->errorReason == "file is missing");
}

TEST_CASE("json rejects unknown formats and malformed payloads", "[model]") {
    SECTION("wrong format version") {
        auto* root = new juce::DynamicObject();
        root->setProperty("formatVersion", 999);
        bool ok = true;
        Show::fromJson(juce::var(root), &ok);
        REQUIRE_FALSE(ok);
    }

    SECTION("missing cue array") {
        auto* root = new juce::DynamicObject();
        root->setProperty("formatVersion", Show::showFormatVersion);
        bool ok = true;
        Show::fromJson(juce::var(root), &ok);
        REQUIRE_FALSE(ok);
    }

    SECTION("not an object") {
        bool ok = true;
        Show::fromJson(juce::var(42), &ok);
        REQUIRE_FALSE(ok);
    }

    SECTION("cue entries missing fields still produce a usable show") {
        auto* root = new juce::DynamicObject();
        root->setProperty("formatVersion", Show::showFormatVersion);
        juce::Array<juce::var> cueArray;
        auto* cueObject = new juce::DynamicObject();
        cueObject->setProperty("id", juce::Uuid().toString());
        cueArray.add(juce::var(cueObject));
        root->setProperty("cues", cueArray);

        bool ok = false;
        const Show show = Show::fromJson(juce::var(root), &ok);
        REQUIRE(ok);
        REQUIRE(show.size() == 1);
        REQUIRE(show.cueAt(0).type == CueType::audio);
    }
}
