// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "FormatRegistry.h"
#include "TagReader.h"
#include "TestWav.h"

#include <catch2/catch_approx.hpp>

using Catch::Approx;
#include <catch2/catch_test_macros.hpp>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

using namespace castcue;

TEST_CASE("registered formats decode a WAV with the correct duration", "[formats]") {
    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = testhelpers::makeTestWav(tempFile.getFile().getParentDirectory(),
                                                    tempFile.getFile().getFileName(), 2.0);

    juce::AudioFormatManager manager;
    FormatRegistry::registerAll(manager);

    juce::AudioFormatReader* reader = manager.createReaderFor(wav);
    REQUIRE(reader != nullptr);
    REQUIRE(reader->numChannels == 2);
    REQUIRE(reader->sampleRate == Approx(44100.0));
    const double duration = (double)reader->lengthInSamples / reader->sampleRate;
    delete reader;
    REQUIRE(duration == Catch::Approx(2.0).margin(0.05));

    REQUIRE(FormatRegistry::probeDuration(manager, wav) == Catch::Approx(2.0).margin(0.05));
}

TEST_CASE("tag reading falls back to the file name for tagless files", "[formats]") {
    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = testhelpers::makeTestWav(tempFile.getFile().getParentDirectory(),
                                                    tempFile.getFile().getFileName(), 1.0);

    const TrackMetadata metadata = TagReader::read(wav);
    REQUIRE(metadata.title == tempFile.getFile().getFileNameWithoutExtension());
    REQUIRE(metadata.durationSeconds >= 1.0);
    REQUIRE(metadata.artist.isEmpty());
}

TEST_CASE("unsupported files are rejected without crashing", "[formats]") {
    juce::TemporaryFile tempFile(".txt");
    const juce::File text = tempFile.getFile();
    text.replaceWithText("this is not audio");

    juce::AudioFormatManager manager;
    FormatRegistry::registerAll(manager);

    REQUIRE(manager.createReaderFor(text) == nullptr);
    REQUIRE(FormatRegistry::probeDuration(manager, text) == Approx(0.0));

    const TrackMetadata metadata = TagReader::read(text);
    REQUIRE(metadata.title == text.getFileNameWithoutExtension());
    REQUIRE(metadata.durationSeconds == Approx(0.0));
}
