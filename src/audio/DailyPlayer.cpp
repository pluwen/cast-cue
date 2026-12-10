// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "DailyPlayer.h"

namespace castcue {
DailyPlayer::DailyPlayer(juce::TimeSliceThread& bufferingThreadToUse)
    : bufferingThread(bufferingThreadToUse) {
    retiring[0].store(nullptr, std::memory_order_relaxed);
    retiring[1].store(nullptr, std::memory_order_relaxed);
    masterGain.setTarget(1.0f);
}

void DailyPlayer::prepareToPlay(int samplesPerBlockExpected, double sampleRate) {
    engineSampleRate = sampleRate;
    engineBlockSize = juce::jmax(128, samplesPerBlockExpected);
    masterGain.setSampleRate(sampleRate);
    mixBuffer.setSize(2, engineBlockSize, /* keepExisting */ false, /* clearExtra */ true,
                      /* avoidReallocating */ false);
}

void DailyPlayer::releaseResources() {}

bool DailyPlayer::startVoice(juce::AudioFormatReader* reader, int trackIndex, double startSeconds) {
    stopAllFlag.store(false, std::memory_order_relaxed);
    listEndedFlag.store(false, std::memory_order_relaxed);

    if (Voice* cancelled = pendingVoice.exchange(nullptr, std::memory_order_acq_rel))
        delete cancelled; // the audio thread never took it

    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        active->setStopRequested(); // fades out on the audio thread, then parks

    forceSwitch.store(true, std::memory_order_relaxed);

    auto voice = std::make_unique<Voice>(bufferingThread, trackIndex);
    if (!voice->load(reader, engineSampleRate, engineBlockSize, startSeconds))
        return false;

    pendingVoice.store(voice.release(), std::memory_order_release);
    return true;
}

void DailyPlayer::prepareNextVoice(juce::AudioFormatReader* reader, int trackIndex) {
    if (Voice* cancelled = pendingVoice.exchange(nullptr, std::memory_order_acq_rel))
        delete cancelled;

    auto voice = std::make_unique<Voice>(bufferingThread, trackIndex);
    if (!voice->load(reader, engineSampleRate, engineBlockSize, 0.0))
        return;

    pendingVoice.store(voice.release(), std::memory_order_release);
}

void DailyPlayer::setPaused(bool shouldPause) {
    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        active->setPaused(shouldPause);
}

void DailyPlayer::stopAllVoices() {
    stopAllFlag.store(true, std::memory_order_relaxed);

    if (Voice* cancelled = pendingVoice.exchange(nullptr, std::memory_order_acq_rel))
        delete cancelled;

    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        active->setStopRequested();

    listEndedFlag.store(false, std::memory_order_relaxed);
}

void DailyPlayer::setMasterVolume(float linearGain) {
    masterGain.setTarget(juce::jlimit(0.0f, 1.0f, linearGain));
}

void DailyPlayer::seekToSeconds(double seconds) {
    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        active->setPositionSeconds(seconds);
}

void DailyPlayer::setOutputChannelOffset(int zeroBasedLeftChannel) {
    channelOffset.store(juce::jmax(0, zeroBasedLeftChannel), std::memory_order_relaxed);
}

double DailyPlayer::getPositionSeconds() const {
    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        return active->getPositionSeconds();
    return 0.0;
}

double DailyPlayer::getDurationSeconds() const {
    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        return active->getDurationSeconds();
    return 0.0;
}

int DailyPlayer::getCurrentTrackIndex() const {
    if (Voice* active = activeVoice.load(std::memory_order_acquire))
        return active->getTrackIndex();
    return -1;
}

bool DailyPlayer::isAudible() const {
    Voice* active = activeVoice.load(std::memory_order_acquire);
    return active != nullptr && !active->isPauseRequested() && !active->isStopRequested();
}

bool DailyPlayer::hasActiveVoice() const {
    return activeVoice.load(std::memory_order_acquire) != nullptr;
}

bool DailyPlayer::hasPendingVoice() const {
    return pendingVoice.load(std::memory_order_acquire) != nullptr;
}

void DailyPlayer::pump() {
    if (Voice* swapped = swappedToVoice.exchange(nullptr, std::memory_order_acq_rel)) {
        if (onTrackSwitched != nullptr)
            onTrackSwitched(swapped->getTrackIndex());
    }

    if (Voice* retired = retiredVoice.exchange(nullptr, std::memory_order_acq_rel))
        delete retired;

    if (listEndedFlag.exchange(false, std::memory_order_acq_rel)) {
        if (onListEnded != nullptr)
            onListEnded();
    }
}

void DailyPlayer::getNextAudioBlock(const juce::AudioSourceChannelInfo& info) {
    auto& out = *info.buffer;
    const int numSamples = juce::jmin(info.numSamples, mixBuffer.getNumSamples());
    const int outChannels = out.getNumChannels();
    const int offset = juce::jlimit(0, juce::jmax(0, outChannels - 2),
                                    channelOffset.load(std::memory_order_relaxed));

    // Channels outside the routed pair stay silent.
    for (int channel = 0; channel < outChannels; ++channel)
        if (channel < offset || channel > offset + 1)
            out.clear(channel, info.startSample, numSamples);

    mixBuffer.clear(0, 0, numSamples);
    mixBuffer.clear(1, 0, numSamples);

    // ---- pick up a waiting voice --------------------------------------------
    Voice* pending = pendingVoice.load(std::memory_order_acquire);
    if (pending != nullptr && !stopAllFlag.load(std::memory_order_relaxed)) {
        Voice* active = activeVoice.load(std::memory_order_acquire);
        const bool take = forceSwitch.load(std::memory_order_relaxed) || active == nullptr ||
                          active->rtDone.load(std::memory_order_relaxed);

        if (take) {
            Voice* fresh = pendingVoice.exchange(nullptr, std::memory_order_acq_rel);
            forceSwitch.store(false, std::memory_order_relaxed);

            if (fresh != nullptr) {
                Voice* old = activeVoice.exchange(fresh, std::memory_order_acq_rel);
                swappedToVoice.store(fresh, std::memory_order_release);

                if (old != nullptr && old != fresh) {
                    old->setStopRequested();
                    parkRetiring(old);
                }
            }
        }
    }

    if (stopAllFlag.load(std::memory_order_relaxed))
        if (Voice* active = activeVoice.load(std::memory_order_acquire))
            active->setStopRequested();

    // ---- render the still-fading voices ---------------------------------------
    for (auto& slot : retiring) {
        Voice* retiringVoice = slot.load(std::memory_order_acquire);
        if (retiringVoice == nullptr)
            continue;

        if (!retiringVoice->rtDone.load(std::memory_order_relaxed))
            retiringVoice->rtRender(mixBuffer, numSamples);

        if (retiringVoice->rtDone.load(std::memory_order_relaxed) &&
            retiredVoice.load(std::memory_order_relaxed) == nullptr) {
            Voice* expected = nullptr;
            if (retiredVoice.compare_exchange_strong(expected, retiringVoice,
                                                     std::memory_order_acq_rel))
                slot.store(nullptr, std::memory_order_release);
        }
    }

    // ---- render the active voice ----------------------------------------------
    Voice* active = activeVoice.load(std::memory_order_acquire);
    if (active != nullptr) {
        active->rtRender(mixBuffer, numSamples);

        if (active->rtDone.load(std::memory_order_relaxed)) {
            const bool naturalEnd = active->isNaturalEnd();
            activeVoice.store(nullptr, std::memory_order_release);
            parkRetiring(active);

            if (naturalEnd && !stopAllFlag.load(std::memory_order_relaxed) &&
                pendingVoice.load(std::memory_order_acquire) == nullptr &&
                !forceSwitch.load(std::memory_order_relaxed)) {
                listEndedFlag.store(true, std::memory_order_release);
            }
        }
    }

    // ---- master gain, routing, metering -----------------------------------------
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

    meter.accumulate(outLeft, outRight, numSamples);
}

void DailyPlayer::parkRetiring(Voice* voice) {
    for (auto& slot : retiring) {
        Voice* expected = nullptr;
        if (slot.compare_exchange_strong(expected, voice, std::memory_order_acq_rel))
            return;
    }

    // Extremely unlikely (more than two voices fading at once): recycle the
    // first slot once its voice finished fading so nothing is lost.
    Voice* first = retiring[0].load(std::memory_order_acquire);
    if (first != nullptr && first->rtDone.load(std::memory_order_relaxed))
        retiring[0].store(voice, std::memory_order_release);
}
} // namespace castcue
