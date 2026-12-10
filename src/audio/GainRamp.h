// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <atomic>

namespace castcue {
/** One glide-per-sample gain value. Every volume change in the engine goes
    through this so no transition can click.

    The control thread only calls setTarget(); the audio thread calls advance()
    once per sample. Both sides communicate through one atomic target. */
class GainRamp {
public:
    GainRamp() = default;

    /** Length of one glide in seconds (default 10 ms). */
    void setRampSeconds(float seconds) noexcept { rampSeconds = seconds; }

    void setSampleRate(double rate) noexcept { sampleRate = rate; }

    /** Jump without gliding. Only safe while the line is silent. */
    void snapTo(float value) noexcept;

    /** Begin gliding toward the target value. */
    void setTarget(float value) noexcept;

    float getTarget() const noexcept { return target.load(std::memory_order_relaxed); }
    float getCurrent() const noexcept { return current; }

    /** Audio thread: move one sample toward the target and return the gain. */
    float advance() noexcept;

private:
    std::atomic<float> target{1.0f};
    float current = 1.0f;
    float rampSeconds = 0.01f;
    double sampleRate = 48000.0;
};
} // namespace castcue
