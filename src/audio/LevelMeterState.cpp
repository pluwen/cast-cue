// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "LevelMeterState.h"

#include <cmath>

namespace castcue {
void LevelMeterState::accumulate(const float* left, const float* right, int numSamples) noexcept {
    accumulateChannel(level[0], left, numSamples);
    accumulateChannel(level[1], right, numSamples);
}

void LevelMeterState::accumulateMono(const float* mono, int numSamples) noexcept {
    accumulateChannel(level[0], mono, numSamples);
    accumulateChannel(level[1], mono, numSamples);
}

float LevelMeterState::consume(int channel) noexcept {
    return level[(size_t)channel].exchange(0.0f, std::memory_order_relaxed);
}

void LevelMeterState::accumulateChannel(std::atomic<float>& levelRef, const float* samples,
                                        int numSamples) noexcept {
    float peak = 0.0f;
    for (int i = 0; i < numSamples; ++i) {
        const float magnitude = std::abs(samples[i]);
        if (magnitude > peak)
            peak = magnitude;
    }

    // Merge into the stored maximum with a lock-free CAS loop.
    float previous = levelRef.load(std::memory_order_relaxed);
    while (peak > previous &&
           !levelRef.compare_exchange_weak(previous, peak, std::memory_order_relaxed)) {
    }

    if (peak >= clipThreshold)
        clip.store(true, std::memory_order_relaxed);
}
} // namespace castcue
