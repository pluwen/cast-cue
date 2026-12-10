// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_core/juce_core.h>

namespace castcue {
struct TrackMetadata {
    juce::String title; // tag title, or the file name without extension
    juce::String artist;
    double durationSeconds = 0.0; // 0 when unknown; callers fall back to probing
};

/** Reads title/artist/duration with TagLib. Blocking — call it from a
    background thread; the controller decides when and where. */
class TagReader {
public:
    static TrackMetadata read(const juce::File& file);
};
} // namespace castcue
