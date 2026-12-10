// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "GainRamp.h"

#include <juce_core/juce_core.h>

#include <cmath>

namespace castcue {
void GainRamp::snapTo(float value) noexcept {
    target.store(value, std::memory_order_relaxed);
    current = value;
}

void GainRamp::setTarget(float value) noexcept {
    target.store(value, std::memory_order_relaxed);
}

float GainRamp::advance() noexcept {
    const float destination = target.load(std::memory_order_relaxed);
    const float delta = destination - current;

    if (std::abs(delta) < 1.0e-6f) {
        current = destination;
        return current;
    }

    // Exponential approach: recompute the step against the remaining
    // distance each sample, so retargeting mid-glide stays smooth.
    const float steps = juce::jmax(1.0f, rampSeconds * (float)sampleRate);
    current += delta / steps;
    return current;
}
} // namespace castcue
