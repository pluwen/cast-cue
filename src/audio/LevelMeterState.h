// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <array>
#include <atomic>

namespace castcue {
/** Peak level meter shared between the audio thread and the UI.

    The audio thread only performs lock-free atomic updates (no allocation, no
    locks). Peaks accumulate between UI reads: the UI consumes-and-resets them
    at its own pace (about 30 fps) so fast transients are not lost. */
class LevelMeterState {
public:
    /** Audio thread: accumulate block peaks for a stereo pair. */
    void accumulate(const float* left, const float* right, int numSamples) noexcept;
    void accumulateMono(const float* mono, int numSamples) noexcept;

    /** UI thread: take the accumulated peaks since the last call. */
    float consume(int channel) noexcept;

    bool clipLatched() const noexcept { return clip.load(std::memory_order_relaxed); }
    void resetClip() noexcept { clip.store(false, std::memory_order_relaxed); }

    static constexpr float clipThreshold = 0.999f;

private:
    void accumulateChannel(std::atomic<float>& level, const float* samples,
                           int numSamples) noexcept;

    std::array<std::atomic<float>, 2> level{{{0.0f}, {0.0f}}};
    std::atomic<bool> clip{false};
};
} // namespace castcue
