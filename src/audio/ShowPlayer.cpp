// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "ShowPlayer.h"

namespace castcue {
ShowPlayer::ShowPlayer(juce::TimeSliceThread& bufferingThreadToUse)
    : bufferingThread(bufferingThreadToUse) {
    for (auto& slot : voices)
        slot.store(nullptr, std::memory_order_relaxed);
    for (auto& slot : retired)
        slot.store(nullptr, std::memory_order_relaxed);
    masterGain.snapTo(1.0f);
}

void ShowPlayer::prepareToPlay(int samplesPerBlockExpected, double sampleRate) {
    engineSampleRate = sampleRate;
    engineBlockSize = juce::jmax(128, samplesPerBlockExpected);
    masterGain.setSampleRate(sampleRate);
    mixBuffer.setSize(2, engineBlockSize, /* keepExisting */ false, /* clearExtra */ true,
                      /* avoidReallocating */ false);
}

void ShowPlayer::releaseResources() {}

bool ShowPlayer::startVoice(juce::AudioFormatReader* reader, const juce::String& cueId,
                            float linearGain, float fadeInSeconds) {
    if (reader == nullptr)
        return false;

    const int slotIndex = [&] {
        for (int i = 0; i < maxVoices; ++i)
            if (voices[i].load(std::memory_order_acquire) == nullptr)
                return i;
        return -1;
    }();

    if (slotIndex < 0) {
        delete reader; // the reader was handed to us; nothing took it over
        return false;
    }

    auto voice = std::make_unique<Voice>(bufferingThread, slotIndex);
    if (!voice->load(reader, engineSampleRate, engineBlockSize, 0.0))
        return false;

    // Configure the envelope before publishing: once the pointer is in the
    // slot the audio thread may render this voice at any time.
    voice->setGainRampSeconds(juce::jmax(0.005f, fadeInSeconds));
    voice->setGainTarget(juce::jlimit(0.0f, 4.0f, linearGain));

    slotCueIds[slotIndex] = cueId;
    voices[slotIndex].store(voice.release(), std::memory_order_release);
    return true;
}

void ShowPlayer::stopVoice(const juce::String& cueId, float fadeOutSeconds) {
    for (int i = 0; i < maxVoices; ++i) {
        Voice* voice = voices[i].load(std::memory_order_acquire);
        if (voice != nullptr && slotCueIds[i] == cueId) {
            voice->setGainRampSeconds(juce::jmax(0.005f, fadeOutSeconds));
            voice->setStopRequested();
        }
    }
}

void ShowPlayer::stopAllVoices(float fadeOutSeconds) {
    for (int i = 0; i < maxVoices; ++i) {
        Voice* voice = voices[i].load(std::memory_order_acquire);
        if (voice != nullptr) {
            voice->setGainRampSeconds(juce::jmax(0.005f, fadeOutSeconds));
            voice->setStopRequested();
        }
    }
}

bool ShowPlayer::anyVoiceActive() const {
    for (const auto& slot : voices) {
        Voice* voice = slot.load(std::memory_order_acquire);
        if (voice != nullptr && !voice->rtDone.load(std::memory_order_acquire))
            return true;
    }
    return false;
}

void ShowPlayer::pump() {
    int readIndex = retiredReadIndex.load(std::memory_order_relaxed);
    while (readIndex != retiredWriteIndex.load(std::memory_order_acquire)) {
        Voice* voice =
            retired[readIndex & (retiredCapacity - 1)].exchange(nullptr, std::memory_order_acq_rel);
        delete voice; // the audio thread parked it; nobody else references it
        ++readIndex;
        retiredReadIndex.store(readIndex, std::memory_order_release);
    }
}

double ShowPlayer::getVoicePositionSeconds(const juce::String& cueId) const {
    for (int i = 0; i < maxVoices; ++i) {
        Voice* voice = voices[i].load(std::memory_order_acquire);
        if (voice != nullptr && slotCueIds[i] == cueId &&
            !voice->rtDone.load(std::memory_order_acquire))
            return voice->getPositionSeconds();
    }
    return -1.0;
}

void ShowPlayer::seekVoice(const juce::String& cueId, double seconds) {
    for (int i = 0; i < maxVoices; ++i) {
        Voice* voice = voices[i].load(std::memory_order_acquire);
        if (voice != nullptr && slotCueIds[i] == cueId)
            voice->setPositionSeconds(seconds);
    }
}

void ShowPlayer::setOutputChannelOffset(int zeroBasedLeftChannel) {
    channelOffset.store(juce::jmax(0, zeroBasedLeftChannel), std::memory_order_relaxed);
}

void ShowPlayer::getNextAudioBlock(const juce::AudioSourceChannelInfo& info) {
    auto& out = *info.buffer;
    const int numSamples = juce::jmin(info.numSamples, mixBuffer.getNumSamples());
    const int outChannels = out.getNumChannels();
    const int offset = juce::jlimit(0, juce::jmax(0, outChannels - 2),
                                    channelOffset.load(std::memory_order_relaxed));

    for (int channel = 0; channel < outChannels; ++channel)
        if (channel < offset || channel > offset + 1)
            out.clear(channel, info.startSample, numSamples);

    mixBuffer.clear(0, 0, numSamples);
    mixBuffer.clear(1, 0, numSamples);

    // ---- render every live voice ----------------------------------------------
    for (int i = 0; i < maxVoices; ++i) {
        Voice* voice = voices[i].load(std::memory_order_acquire);
        if (voice == nullptr)
            continue;

        if (!voice->rtDone.load(std::memory_order_relaxed))
            voice->rtRender(mixBuffer, numSamples);

        if (voice->rtDone.load(std::memory_order_relaxed)) {
            // Hand the voice to the control thread: park it in the retired
            // ring, then clear the slot so the audio thread stops seeing it.
            const int writeIndex =
                retiredWriteIndex.load(std::memory_order_relaxed) & (retiredCapacity - 1);
            Voice* expected = nullptr;
            if (retired[writeIndex].compare_exchange_strong(expected, voice,
                                                            std::memory_order_acq_rel)) {
                retiredWriteIndex.store(retiredWriteIndex.load(std::memory_order_relaxed) + 1,
                                        std::memory_order_release);
                voices[i].store(nullptr, std::memory_order_release);
            }
            // Ring full (grossly undersized for real use): leave the slot
            // occupied; the voice is already done, the next block retries.
        }
    }

    // ---- master gain, routing ---------------------------------------------------
    float* outLeft = out.getWritePointer(offset, info.startSample);
    float* outRight =
        offset + 1 < outChannels ? out.getWritePointer(offset + 1, info.startSample) : outLeft;
    const float* mixLeft = mixBuffer.getReadPointer(0);
    const float* mixRight = mixBuffer.getReadPointer(1);

    for (int i = 0; i < numSamples; ++i) {
        const float g = masterGain.advance();
        outLeft[i] = mixLeft[i] * g;
        if (outRight != outLeft)
            outRight[i] = mixRight[i] * g;
    }

    // Header level display: measure what actually reaches the device.
    meter.accumulate(outLeft, outRight, numSamples);
}
} // namespace castcue
