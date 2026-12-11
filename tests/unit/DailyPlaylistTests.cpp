// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "DailyPlaylist.h"

#include <juce_core/juce_core.h>

#include <set>

using castcue::DailyPlaylist;
using castcue::PlayMode;

namespace {
juce::File fakeFile(int number) {
    return juce::File::getCurrentWorkingDirectory().getChildFile("fixture" + juce::String(number) +
                                                                 ".wav");
}
} // namespace

TEST_CASE("playlist add, move and remove keep the current track consistent", "[model]") {
    DailyPlaylist playlist;
    playlist.addFiles({fakeFile(1), fakeFile(2), fakeFile(3), fakeFile(4)});
    REQUIRE(playlist.size() == 4);

    playlist.setCurrentIndex(2);
    REQUIRE(playlist.getCurrentIndex() == 2);

    // Moving the current track keeps it current.
    playlist.moveTrack(2, 0);
    REQUIRE(playlist.getCurrentIndex() == 0);
    REQUIRE(playlist.trackAt(0).file == fakeFile(3));

    // Moving another track: the current entry keeps its position when the
    // moved entry starts after it and lands after it ([3,1,2,4] moving 4 to
    // slot 1 becomes [3,4,1,2]).
    playlist.moveTrack(3, 1);
    REQUIRE(playlist.getCurrentIndex() == 0);
    REQUIRE(playlist.trackAt(1).file == fakeFile(4));

    // Removing a track after the current one keeps the selection.
    playlist.removeTracks({1});
    REQUIRE(playlist.size() == 3);
    REQUIRE(playlist.getCurrentIndex() == 0);

    // Removing the current track clears the selection.
    playlist.removeTracks({0});
    REQUIRE(playlist.size() == 2);
    REQUIRE(playlist.getCurrentIndex() == -1);

    // Removing a track before the current one shifts the index down.
    playlist.setCurrentIndex(1);
    playlist.removeTracks({0});
    REQUIRE(playlist.getCurrentIndex() == 0);
}

TEST_CASE("playlist next and previous honour the play modes", "[model]") {
    DailyPlaylist playlist;
    playlist.addFiles({fakeFile(1), fakeFile(2), fakeFile(3)});
    playlist.setCurrentIndex(0);

    playlist.setPlayMode(PlayMode::sequential);
    REQUIRE(playlist.nextIndex() == 1);
    playlist.setCurrentIndex(2);
    REQUIRE(playlist.nextIndex() == -1);
    REQUIRE(playlist.previousIndex() == 1);
    playlist.setCurrentIndex(0);
    REQUIRE(playlist.previousIndex() == -1);

    playlist.setPlayMode(PlayMode::repeatAll);
    REQUIRE(playlist.nextIndex() == 1);
    playlist.setCurrentIndex(2);
    REQUIRE(playlist.nextIndex() == 0);
    REQUIRE(playlist.previousIndex() == 1);
    playlist.setCurrentIndex(0);
    REQUIRE(playlist.previousIndex() == 2);

    playlist.setPlayMode(PlayMode::repeatOne);
    REQUIRE(playlist.nextIndex() == playlist.getCurrentIndex());
    REQUIRE(playlist.previousIndex() == playlist.getCurrentIndex());
}

TEST_CASE("shuffle walks forward without repeats until the list ends", "[model]") {
    DailyPlaylist playlist;
    playlist.addFiles({fakeFile(1), fakeFile(2), fakeFile(3), fakeFile(4), fakeFile(5)});
    playlist.setPlayMode(PlayMode::shuffle);
    playlist.setCurrentIndex(0);

    std::set<int> visited;
    for (int i = 0; i < 5; ++i) {
        const int next = playlist.nextIndex();
        if (next == -1)
            break;
        REQUIRE(next >= 0);
        REQUIRE(next < 5);
        REQUIRE(visited.find(next) == visited.end()); // never repeat within one pass
        visited.insert(next);
        playlist.setCurrentIndex(next);
    }

    // One pass never revisits anything and terminates.
    REQUIRE(playlist.nextIndex() == -1);
}

TEST_CASE("playlist JSON round-trips", "[model]") {
    DailyPlaylist original;
    original.addFiles({fakeFile(1), fakeFile(2), fakeFile(3)});
    original.setTrackMetadata(1, "Second", "Artist", 123.5);
    original.setPlayMode(PlayMode::repeatAll);
    original.setCurrentIndex(1);

    const auto json = original.toJson();
    REQUIRE((int)json.getDynamicObject()->getProperty("formatVersion") == 1);

    bool ok = false;
    const auto restored = DailyPlaylist::fromJson(json, &ok);
    REQUIRE(ok);
    REQUIRE(restored.size() == 3);
    REQUIRE(restored.getCurrentIndex() == 1);
    REQUIRE(restored.getPlayMode() == PlayMode::repeatAll);
    REQUIRE(restored.trackAt(1).title == "Second");
    REQUIRE(restored.trackAt(1).artist == "Artist");
    REQUIRE(restored.trackAt(1).durationSeconds == Catch::Approx(123.5));
}

TEST_CASE("playlist JSON rejects unknown formats and junk", "[model]") {
    bool ok = true;
    juce::var wrongVersion(new juce::DynamicObject());
    wrongVersion.getDynamicObject()->setProperty("formatVersion", 999);
    DailyPlaylist::fromJson(wrongVersion, &ok);
    REQUIRE_FALSE(ok);

    ok = true;
    DailyPlaylist::fromJson(juce::var(42), &ok);
    REQUIRE_FALSE(ok);
}
