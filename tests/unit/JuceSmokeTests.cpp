// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_test_macros.hpp>

#include <juce_core/juce_core.h>

// Minimal checks that the JUCE core module links and behaves as expected in
// the test environment.
TEST_CASE("juce core smoke test", "[smoke]") {
    SECTION("strings build and compare") {
        const juce::String combined = juce::String("CastCue ") + CASTCUE_VERSION;
        REQUIRE(combined.startsWith("CastCue "));
        REQUIRE(combined.length() > 8);
    }

    SECTION("values round-trip through a memory stream") {
        juce::MemoryOutputStream stream;
        stream.writeInt64(123456789);
        juce::MemoryInputStream input(stream.getData(), stream.getDataSize(), false);
        REQUIRE(input.readInt64() == 123456789);
    }
}
