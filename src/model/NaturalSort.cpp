// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "NaturalSort.h"

namespace castcue {
int naturalCompare(const juce::String& a, const juce::String& b) {
    // juce::String::compareNatural implements the same digit-aware ordering
    // and is case-insensitive by default, which matches Finder/Explorer.
    return a.compareNatural(b);
}
} // namespace castcue
