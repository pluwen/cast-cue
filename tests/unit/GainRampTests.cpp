// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include "GainRamp.h"
#include "LevelMeterState.h"

#include <cmath>
#include <vector>

using castcue::GainRamp;
using castcue::LevelMeterState;

TEST_CASE("gain ramp reaches its target without large steps", "[audio]") {
    GainRamp ramp;
    ramp.setSampleRate(48000.0);
    ramp.setRampSeconds(0.01f);
    ramp.snapTo(0.0f);
    ramp.setTarget(1.0f);

    std::vector<float> values;
    values.reserve(4800);
    for (int i = 0; i < 4800; ++i) // 100 ms at 48 kHz
        values.push_back(ramp.advance());

    REQUIRE(values.back() > 0.999f);

    // No step may exceed a gentle bound; clicks would show up as huge jumps.
    for (size_t i = 1; i < values.size(); ++i)
        REQUIRE(std::abs(values[i] - values[i - 1]) < 0.01f);
}

TEST_CASE("gain ramp retargets mid-glide smoothly", "[audio]") {
    GainRamp ramp;
    ramp.setSampleRate(48000.0);
    ramp.setRampSeconds(0.01f);
    ramp.snapTo(1.0f);
    ramp.setTarget(0.0f);

    for (int i = 0; i < 100; ++i)
        (void)ramp.advance();

    ramp.setTarget(0.5f);
    for (int i = 0; i < 4800; ++i)
        (void)ramp.advance();

    REQUIRE(ramp.getCurrent() == Catch::Approx(0.5f).margin(0.001f));
    REQUIRE(ramp.getTarget() == Catch::Approx(0.5f).margin(0.001f));
}

TEST_CASE("level meter accumulates peaks and latches clipping", "[audio]") {
    LevelMeterState meter;
    std::vector<float> quiet(256, 0.1f);
    std::vector<float> loud(256, 0.0f);
    loud[100] = 0.995f; // near clipping but below the threshold

    meter.accumulate(quiet.data(), quiet.data(), 256);
    REQUIRE(meter.consume(0) == Catch::Approx(0.1f).margin(0.001f));
    REQUIRE(meter.consume(1) == Catch::Approx(0.1f).margin(0.001f));
    REQUIRE_FALSE(meter.clipLatched());

    meter.accumulate(loud.data(), loud.data(), 256);
    REQUIRE(meter.consume(0) == Catch::Approx(0.995f).margin(0.001f));
    REQUIRE_FALSE(meter.clipLatched());

    loud[100] = 1.0f;
    meter.accumulate(loud.data(), loud.data(), 256);
    REQUIRE(meter.clipLatched());
    REQUIRE(meter.consume(0) == Catch::Approx(1.0f).margin(0.001f));
    meter.resetClip();
    REQUIRE_FALSE(meter.clipLatched());

    // Consume resets to zero between UI reads.
    REQUIRE(meter.consume(0) == Catch::Approx(0.0f).margin(0.001f));
}
