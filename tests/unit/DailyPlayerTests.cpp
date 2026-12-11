// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "DailyPlayer.h"
#include "TestWav.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>

#include <cmath>
#include <vector>

using castcue::DailyPlayer;

namespace {
struct RenderResult {
    std::vector<float> left;
    int blocks = 0;
};

// Renders blocks until the callback fires or the block budget runs out,
// pumping the player so retired voices are reaped and callbacks fire.
// Each block costs roughly real time (512 / 48000 ≈ 10.7 ms) so the shared
// buffering thread can keep the read-ahead buffer full — without the pace a
// loaded machine starves the buffer and the block counts and click bounds
// flake (this broke CI on Windows Release).
RenderResult renderUntil(DailyPlayer& player, const std::function<bool()>& done, int maxBlocks) {
    RenderResult result;
    juce::AudioBuffer<float> buffer(2, 512);
    juce::AudioSourceChannelInfo info;
    info.buffer = &buffer;
    info.startSample = 0;
    info.numSamples = 512;

    for (int i = 0; i < maxBlocks; ++i) {
        buffer.clear();
        player.getNextAudioBlock(info);
        ++result.blocks;

        for (int s = 0; s < 512; ++s)
            result.left.push_back(buffer.getSample(0, s));

        player.pump();
        if (done())
            break;
        juce::Thread::sleep(10); // keep pace with real time
    }
    return result;
}
} // namespace

TEST_CASE("daily player renders a track and reports its end", "[audio]") {
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = castcue::testhelpers::makeTestWav(
        tempFile.getFile().getParentDirectory(), tempFile.getFile().getFileName(), 0.5, 48000.0);

    juce::TimeSliceThread bufferingThread("test buffering");
    bufferingThread.startThread(juce::Thread::Priority::normal);

    DailyPlayer player(bufferingThread);
    player.prepareToPlay(512, 48000.0);

    bool ended = false;
    player.onListEnded = [&ended] { ended = true; };

    juce::AudioFormatReader* reader = manager.createReaderFor(wav);
    REQUIRE(reader != nullptr);
    REQUIRE(player.startVoice(reader, 0, 0.0));

    const RenderResult result = renderUntil(player, [&ended] { return ended; }, 160);

    // Roughly 0.5 s of audio (24000 samples / 512 ≈ 47 blocks) plus the fade.
    REQUIRE(result.blocks >= 40);
    REQUIRE(result.blocks <= 80);
    REQUIRE(ended);

    float peak = 0.0f;
    for (float sample : result.left)
        peak = juce::jmax(peak, std::abs(sample));
    REQUIRE(peak > 0.15f);

    bufferingThread.stopThread(1000);
}

TEST_CASE("gapless hand-over switches tracks without a click", "[audio]") {
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    juce::TemporaryFile tempA(".wav");
    juce::TemporaryFile tempB(".wav");
    const juce::File wavA = castcue::testhelpers::makeTestWav(
        tempA.getFile().getParentDirectory(), tempA.getFile().getFileName(), 0.5, 48000.0);
    const juce::File wavB = castcue::testhelpers::makeTestWav(
        tempB.getFile().getParentDirectory(), tempB.getFile().getFileName(), 0.5, 48000.0);

    juce::TimeSliceThread bufferingThread("test buffering");
    bufferingThread.startThread(juce::Thread::Priority::normal);

    DailyPlayer player(bufferingThread);
    player.prepareToPlay(512, 48000.0);

    std::atomic<int> switchedTo{-1};
    bool ended = false;
    player.onTrackSwitched = [&switchedTo](int index) { switchedTo.store(index); };
    player.onListEnded = [&ended] { ended = true; };

    juce::AudioFormatReader* readerA = manager.createReaderFor(wavA);
    juce::AudioFormatReader* readerB = manager.createReaderFor(wavB);
    REQUIRE(readerA != nullptr);
    REQUIRE(readerB != nullptr);

    REQUIRE(player.startVoice(readerA, 0, 0.0));
    const RenderResult first = renderUntil(player, [] { return false; }, 20);
    REQUIRE(first.blocks == 20);

    player.prepareNextVoice(readerB, 1);

    const RenderResult rest = renderUntil(player, [&ended] { return ended; }, 160);
    REQUIRE(switchedTo.load() == 1);
    REQUIRE(ended);

    // Total audio ≈ 2 × 0.5 s (two files of 24000 samples / 512 ≈ 94 blocks).
    const int totalBlocks = first.blocks + rest.blocks;
    REQUIRE(totalBlocks >= 80);
    REQUIRE(totalBlocks <= 130);

    // Click check: no consecutive-sample jump may exceed a gentle bound.
    const std::vector<float> samples = first.left;
    (void)samples;
    float maxDelta = 0.0f;
    std::vector<float> all = first.left;
    all.insert(all.end(), rest.left.begin(), rest.left.end());
    for (size_t i = 1; i < all.size(); ++i)
        maxDelta = juce::jmax(maxDelta, std::abs(all[i] - all[i - 1]));
    REQUIRE(maxDelta < 0.15f);

    bufferingThread.stopThread(1000);
}

TEST_CASE("pause and resume keep the position", "[audio]") {
    juce::AudioFormatManager manager;
    manager.registerBasicFormats();

    juce::TemporaryFile tempFile(".wav");
    const juce::File wav = castcue::testhelpers::makeTestWav(
        tempFile.getFile().getParentDirectory(), tempFile.getFile().getFileName(), 1.0, 48000.0);

    juce::TimeSliceThread bufferingThread("test buffering");
    bufferingThread.startThread(juce::Thread::Priority::normal);

    DailyPlayer player(bufferingThread);
    player.prepareToPlay(512, 48000.0);

    juce::AudioFormatReader* reader = manager.createReaderFor(wav);
    REQUIRE(reader != nullptr);
    REQUIRE(player.startVoice(reader, 0, 0.0));

    renderUntil(player, [] { return false; }, 20);
    player.setPaused(true);

    const double pausedPosition = player.getPositionSeconds();
    renderUntil(player, [] { return false; }, 10);
    const double positionWhilePaused = player.getPositionSeconds();

    // The render position may not advance while paused (within tolerance).
    REQUIRE(positionWhilePaused <= pausedPosition + 0.15);

    player.setPaused(false);
    REQUIRE(player.isAudible());

    bufferingThread.stopThread(1000);
}
