// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_test_macros.hpp>

#include "NaturalSort.h"

#include <algorithm>
#include <vector>

TEST_CASE("natural sorting orders digit runs numerically", "[model]") {
    const std::vector<juce::String> unsorted = {"track10.mp3", "track2.mp3", "Track1.mp3",
                                                "track1b.mp3", "track01.mp3"};

    std::vector<juce::String> sorted = unsorted;
    std::sort(sorted.begin(), sorted.end(), [](const juce::String& a, const juce::String& b) {
        return castcue::naturalCompare(a, b) < 0;
    });

    // Case-insensitive; equal numbers tie-break with the padded name first.
    REQUIRE(sorted[0] == "track01.mp3");
    REQUIRE(sorted[1] == "Track1.mp3");
    REQUIRE(sorted[2] == "track1b.mp3");
    REQUIRE(sorted[3] == "track2.mp3");
    REQUIRE(sorted[4] == "track10.mp3");
}

TEST_CASE("natural sorting is stable for non-numeric text", "[model]") {
    REQUIRE(castcue::naturalCompare("abc.mp3", "abd.mp3") < 0);
    REQUIRE(castcue::naturalCompare("abd.mp3", "abc.mp3") > 0);
    REQUIRE(castcue::naturalCompare("same.mp3", "same.mp3") == 0);
    REQUIRE(castcue::naturalCompare("ABC.mp3", "abc.mp3") == 0);
}
