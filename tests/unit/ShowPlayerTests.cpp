// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "DailyPlayer.h"
#include "ShowPlayer.h"
#include "TestWav.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <vector>

using castcue::ShowPlayer;

namespace {
// Renders one block into a fresh buffer and returns its peak amplitude.
float renderPeak(ShowPlayer& player, juce::AudioBuffer<float>& buffer) {
    juce::AudioSourceChannelInfo info;
    info.buffer = &buffer;
    info.startSample = 0;
    info.numSamples = buffer.getNumSamples();

    buffer.clear();
    player.getNextAudioBlock(info);

    float peak = 0.0f;
    for (int s = 0; s < info.numSamples; ++s)
        peak = juce::jmax(peak, std::abs(buffer.getSample(0, s)));
    return peak;
}
} // namespace

TEST_CASE("show player mixes simultaneous cue voices", "[audio]") {
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = castcue::testhelpers::makeTestWav(
        tempFile.getFile().getParentDirectory(), tempFile.getFile().getFileName(), 2.0, 48000.0);

    juce::TimeSliceThread bufferingThread("test buffering");
    bufferingThread.startThread();

    ShowPlayer player(bufferingThread);
    player.prepareToPlay(512, 48000.0);

    // Two voices at full volume.
    auto* readerA = manager.createReaderFor(wav);
    auto* readerB = manager.createReaderFor(wav);
    REQUIRE(readerA != nullptr);
    REQUIRE(readerB != nullptr);
    REQUIRE(player.startVoice(readerA, "cue-a", 1.0f, 0.01f));
    REQUIRE(player.startVoice(readerB, "cue-b", 1.0f, 0.01f));
    REQUIRE(player.anyVoiceActive());

    // Render until the buffering thread has filled both voices.
    juce::AudioBuffer<float> buffer(2, 512);
    float peak = 0.0f;
    for (int i = 0; i < 40 && peak < 0.3f; ++i) {
        peak = juce::jmax(peak, renderPeak(player, buffer));
        player.pump();
        if ((i & 7) == 7)
            juce::Thread::sleep(2);
    }

    // Two summed sine voices exceed one voice's amplitude (0.25).
    REQUIRE(peak > 0.3f);

    player.stopAllVoices(0.05f);
    int blocks = 0;
    while (player.anyVoiceActive() && blocks < 200) {
        renderPeak(player, buffer);
        player.pump();
        ++blocks;
    }
    REQUIRE_FALSE(player.anyVoiceActive());

    // After the fade-out the output is silent.
    REQUIRE(renderPeak(player, buffer) < 0.001f);

    bufferingThread.stopThread(1000);
}

TEST_CASE("show player stops one voice and keeps the other", "[audio]") {
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = castcue::testhelpers::makeTestWav(
        tempFile.getFile().getParentDirectory(), tempFile.getFile().getFileName(), 2.0, 48000.0);

    juce::TimeSliceThread bufferingThread("test buffering");
    bufferingThread.startThread();

    ShowPlayer player(bufferingThread);
    player.prepareToPlay(512, 48000.0);

    REQUIRE(player.startVoice(manager.createReaderFor(wav), "cue-a", 1.0f, 0.005f));
    REQUIRE(player.startVoice(manager.createReaderFor(wav), "cue-b", 1.0f, 0.005f));

    juce::AudioBuffer<float> buffer(2, 512);
    for (int i = 0; i < 20; ++i) {
        renderPeak(player, buffer);
        player.pump();
        if ((i & 7) == 7)
            juce::Thread::sleep(2);
    }

    // Stopping cue-a alone leaves cue-b audible.
    player.stopVoice("cue-a", 0.05f);
    int blocks = 0;
    while (player.anyVoiceActive() && blocks < 200) {
        renderPeak(player, buffer);
        player.pump();
        ++blocks;
        if ((blocks & 7) == 7)
            juce::Thread::sleep(1);
        if (blocks > 60)
            break; // cue-b is still playing; it must remain active
    }
    REQUIRE(player.anyVoiceActive());

    // cue-a's id no longer silences anything: stopping it again is a no-op.
    player.stopVoice("cue-a", 0.05f);
    player.pump();

    player.stopAllVoices(0.05f);
    blocks = 0;
    while (player.anyVoiceActive() && blocks < 200) {
        renderPeak(player, buffer);
        player.pump();
        ++blocks;
    }
    REQUIRE_FALSE(player.anyVoiceActive());

    bufferingThread.stopThread(1000);
}

TEST_CASE("show player rejects voices without a free slot or a reader", "[audio]") {
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = castcue::testhelpers::makeTestWav(
        tempFile.getFile().getParentDirectory(), tempFile.getFile().getFileName(), 2.0, 48000.0);

    juce::TimeSliceThread bufferingThread("test buffering");
    bufferingThread.startThread();

    ShowPlayer player(bufferingThread);
    player.prepareToPlay(512, 48000.0);

    // Fill every slot.
    int started = 0;
    for (int i = 0; i < ShowPlayer::maxVoices; ++i)
        if (player.startVoice(manager.createReaderFor(wav), "cue-" + juce::String(i), 1.0f, 0.005f))
            ++started;
    REQUIRE(started == ShowPlayer::maxVoices);

    // The next voice must be rejected, and its reader must not leak.
    {
        juce::AudioFormatReader* extra = manager.createReaderFor(wav);
        REQUIRE(extra != nullptr);
        // ShowPlayer takes ownership and deletes the reader on rejection.
        REQUIRE_FALSE(player.startVoice(extra, "cue-extra", 1.0f, 0.005f));
    }

    // A null reader is rejected without touching anything.
    REQUIRE_FALSE(player.startVoice(nullptr, "cue-null", 1.0f, 0.005f));

    bufferingThread.stopThread(1000);
}

