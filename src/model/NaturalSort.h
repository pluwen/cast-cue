// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_core/juce_core.h>

namespace castcue {
/** Compares file names the way people expect lists to be sorted:
    digit runs compare as numbers ("track2" before "track10"). */
int naturalCompare(const juce::String& a, const juce::String& b);
} // namespace castcue
