// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "FormatRegistry.h"

namespace castcue {
namespace {
// Lowercase extensions CastCue looks for when scanning folders.
const char* knownExtensions[] = {
#if JUCE_WINDOWS
    ".aac", ".aif", ".aiff", ".alac", ".ape", ".flac", ".m4a", ".mp3", ".ogg", ".wav", ".wma",
#else
    ".aac", ".aif", ".aiff", ".alac", ".ape", ".flac", ".m4a", ".mp3", ".ogg", ".wav",
#endif
};
} // namespace

void FormatRegistry::registerAll(juce::AudioFormatManager& manager) {
    // JUCE 9's basic set already covers everything we support when the
    // corresponding config flags are on: WAV, AIFF, FLAC, MP3, Ogg Vorbis,
    // CoreAudio (M4A/AAC/ALAC) on macOS and Windows Media (WMA, M4A/AAC) on
    // Windows.
    manager.registerBasicFormats();

    // TODO(confirm): APE via Monkey's Audio SDK (10.18+, BSD-3-Clause) is
    // planned for the next round; APE files currently show as unsupported.
}

double FormatRegistry::probeDuration(juce::AudioFormatManager& manager, const juce::File& file) {
    if (auto* reader = manager.createReaderFor(file)) {
        const double seconds =
            (double)reader->lengthInSamples / juce::jmax(1.0, reader->sampleRate);
        delete reader;
        return seconds;
    }
    return 0.0;
}

bool FormatRegistry::looksLikeAudioFile(const juce::File& file) {
    if (!file.existsAsFile())
        return false;

    const juce::String extension = file.getFileExtension().toLowerCase();
    for (const char* known : knownExtensions)
        if (extension == known)
            return true;
    return false;
}
} // namespace castcue
