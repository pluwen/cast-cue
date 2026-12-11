// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "ShortcutController.h"

#include <catch2/catch_test_macros.hpp>

namespace castcue {
TEST_CASE("show shortcuts resolve keys to transport commands", "[shortcuts]") {
    SECTION("space fires GO") {
        const auto resolved = ShortcutController::resolve(' ', false);
        REQUIRE(resolved.command == ShowCommand::go);
    }

    SECTION("escape stops") {
        const auto resolved = ShortcutController::resolve(27, false);
        REQUIRE(resolved.command == ShowCommand::stop);
    }

    SECTION("p triggers panic, case-insensitive") {
        REQUIRE(ShortcutController::resolve('P', false).command == ShowCommand::panic);
        REQUIRE(ShortcutController::resolve('p', false).command == ShowCommand::panic);
    }

    SECTION("digits 1-9 arm the matching cue") {
        const auto first = ShortcutController::resolve('1', false);
        REQUIRE(first.command == ShowCommand::standby);
        REQUIRE(first.standbyIndex == 0);

        const auto ninth = ShortcutController::resolve('9', false);
        REQUIRE(ninth.command == ShowCommand::standby);
        REQUIRE(ninth.standbyIndex == 8);

        // 0 is not a shortcut.
        REQUIRE(ShortcutController::resolve('0', false).command == ShowCommand::none);
    }

    SECTION("modifier keys disable every shortcut") {
        for (const int key : {(int)' ', 27, (int)'P', (int)'p', (int)'1', (int)'9'})
            REQUIRE(ShortcutController::resolve(key, true).command == ShowCommand::none);
    }

    SECTION("unmapped keys resolve to none") {
        for (const int key : {120, 81, 9, 0})
            REQUIRE(ShortcutController::resolve(key, false).command == ShowCommand::none);
    }
}
} // namespace castcue
