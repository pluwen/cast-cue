// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <memory>

// Shared helper for unit tests: writes a short stereo sine WAV and returns
// the file. Lives outside the shipped application code.
namespace castcue::testhelpers {
inline juce::File makeTestWav(const juce::File& directory, const juce::String& name, double seconds,
                              double sampleRate = 44100.0, float amplitude = 0.25f) {
    const int numSamples = (int)(sampleRate * seconds);

    juce::AudioSampleBuffer buffer(2, numSamples);
    for (int channel = 0; channel < 2; ++channel) {
        auto* samples = buffer.getWritePointer(channel);
        for (int i = 0; i < numSamples; ++i)
            samples[i] = amplitude * std::sin(2.0f * juce::MathConstants<float>::pi * 440.0f *
                                              (float)i / (float)sampleRate);
    }

    const juce::File file = directory.getChildFile(name);
    file.deleteFile();

    std::unique_ptr<juce::OutputStream> stream(file.createOutputStream());

    juce::WavAudioFormat wavFormat;
    juce::AudioFormatWriterOptions writerOptions;
    auto writer = wavFormat.createWriterFor(
        stream, writerOptions.withSampleRate(sampleRate).withNumChannels(2).withBitsPerSample(16));
    writer->writeFromAudioSampleBuffer(buffer, 0, numSamples);
    writer->flush();

    return file;
}
} // namespace castcue::testhelpers
