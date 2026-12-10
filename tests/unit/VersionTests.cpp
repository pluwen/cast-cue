// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_test_macros.hpp>

#include <regex>
#include <string>

// The project version lives in the root CMakeLists.txt and is passed to every
// target as a compile definition. Releases are cut from it, so its shape is
// part of the build contract.
TEST_CASE("project version is a plain x.y.z string", "[meta]") {
    const std::string version = CASTCUE_VERSION;
    const std::regex pattern(R"(^\d+\.\d+\.\d+$)");
    REQUIRE(std::regex_match(version, pattern));
}
