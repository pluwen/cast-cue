// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>

namespace castcue {
/** Registers every audio format CastCue can decode.

    WAV, AIFF, FLAC, MP3 and Ogg Vorbis come from JUCE's built-in decoders.
    M4A/AAC (and ALAC where the system supports it) are decoded by the operating
    system: CoreAudio on macOS, Media Foundation on Windows. Files the system
    cannot decode are reported through the playlist error state instead of
    crashing the application. */
class FormatRegistry {
public:
    static void registerAll(juce::AudioFormatManager& manager);

    /** Duration of a file in seconds, or 0 when it cannot be read. */
    static double probeDuration(juce::AudioFormatManager& manager, const juce::File& file);

    /** True when the file extension is one we expect to decode. */
    static bool looksLikeAudioFile(const juce::File& file);
};
} // namespace castcue
