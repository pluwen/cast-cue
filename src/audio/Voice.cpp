// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "Voice.h"

namespace castcue {
Voice::Voice(juce::TimeSliceThread& threadToUse, int trackIndexToUse)
    : bufferingThread(threadToUse), trackIndex(trackIndexToUse) {}

Voice::~Voice() {
    // Tears down the whole chain; BufferingAudioSource detaches itself from
    // the buffering thread in its own destructor.
    resampler = nullptr;
}

bool Voice::load(juce::AudioFormatReader* reader, double engineRate, int engineBlockSize,
                 double startSeconds) {
    if (reader == nullptr || reader->sampleRate <= 0.0) {
        delete reader;
        return false;
    }

    fileSampleRate = reader->sampleRate;
    engineSampleRate = engineRate;
    lengthInSamples = reader->lengthInSamples;
    chainChannels = juce::jlimit(1, 2, (int)reader->numChannels);

    readerSource = new juce::AudioFormatReaderSource(reader, /* deleteReaderWhenDeleted */ true);

    buffering = new juce::BufferingAudioSource(readerSource, bufferingThread,
                                               /* deleteSourceWhenDeleted */ true,
                                               /* numberOfSamplesToBuffer */ 65536, chainChannels,
                                               /* prefillBufferOnPrepareToPlay */ false);
    resampler.reset(new juce::ResamplingAudioSource(buffering, /* deleteInputWhenDeleted */ true,
                                                    chainChannels));
    resampler->setResamplingRatio(engineRate / fileSampleRate);
    resampler->prepareToPlay(engineBlockSize, engineRate);

    if (startSeconds > 0.0)
        buffering->setNextReadPosition((juce::int64)(startSeconds * fileSampleRate));

    renderBuffer.setSize(2, engineBlockSize, /* keepExisting */ false, /* clearExtra */ true,
                         /* avoidReallocating */ false);
    renderBuffer.clear();

    // Fade in from silence so starting never clicks.
    gain.setSampleRate(engineRate);
    gain.snapTo(0.0f);
    gain.setTarget(1.0f);

    rtState.store((int)RtState::playing, std::memory_order_relaxed);
    return true;
}

double Voice::getDurationSeconds() const noexcept {
    return fileSampleRate > 0.0 ? (double)lengthInSamples / fileSampleRate : 0.0;
}

double Voice::getPositionSeconds() const noexcept {
    // Position comes from the buffering source (what has actually been
    // played), not the reader: the background thread reads ahead and would
    // otherwise push the reader position to the end of the file.
    if (buffering == nullptr || fileSampleRate <= 0.0)
        return 0.0;
    return (double)buffering->getNextReadPosition() / fileSampleRate;
}

void Voice::setPositionSeconds(double seconds) {
    if (buffering == nullptr || fileSampleRate <= 0.0)
        return;
    buffering->setNextReadPosition(
        (juce::int64)juce::jlimit(0.0, (double)lengthInSamples, seconds * fileSampleRate));
}

void Voice::rtRender(juce::AudioBuffer<float>& mixOut, int numSamples) {
    if (rtDone.load(std::memory_order_relaxed) || buffering == nullptr)
        return;

    const RtState state = (RtState)rtState.load(std::memory_order_relaxed);

    if (stopRequested.load(std::memory_order_relaxed) && state != RtState::paused) {
        rtState.store((int)RtState::pausing, std::memory_order_relaxed);
        // Pausing and stopping fade through zero: the retired/parked decision
        // below waits for the gain to actually reach it.
        gain.setTarget(0.0f);
    } else if (pauseRequested.load(std::memory_order_relaxed) && state == RtState::playing) {
        rtState.store((int)RtState::pausing, std::memory_order_relaxed);
        gain.setTarget(0.0f);
    } else if (!pauseRequested.load(std::memory_order_relaxed) &&
               !stopRequested.load(std::memory_order_relaxed) && state == RtState::paused) {
        rtState.store((int)RtState::playing, std::memory_order_relaxed);
        gain.setTarget(baseGainTarget.load(std::memory_order_relaxed));
    }

    const RtState effective = (RtState)rtState.load(std::memory_order_relaxed);
    const bool renderSamples = (effective == RtState::playing || effective == RtState::pausing);

    if (renderSamples) {
        juce::AudioSourceChannelInfo info;
        info.buffer = &renderBuffer;
        info.startSample = 0;
        info.numSamples = numSamples;
        buffering->getNextAudioBlock(info);

        // The chain only fills the channels it owns; clear the rest.
        for (int channel = chainChannels; channel < 2; ++channel)
            renderBuffer.clear(channel, 0, numSamples);
    } else {
        renderBuffer.clear(0, numSamples);
        renderBuffer.clear(1, numSamples);
    }

    for (int i = 0; i < numSamples; ++i) {
        const float g = gain.advance();
        mixOut.addFrom(0, i, renderBuffer, 0, i, 1, g);
        mixOut.addFrom(1, i, renderBuffer, 1, i, 1, g);
    }
    // Fade-out bookkeeping.
    if (effective == RtState::pausing && gain.getCurrent() == 0.0f) {
        if (stopRequested.load(std::memory_order_relaxed))
            rtDone.store(true, std::memory_order_relaxed);
        else
            rtState.store((int)RtState::paused, std::memory_order_relaxed);
    }

    const bool atEnd = rtExhausted() && effective != RtState::paused;
    if (atEnd) {
        gain.setTarget(0.0f);
        if (gain.getCurrent() == 0.0f) {
            naturalEnd.store(!stopRequested.load(std::memory_order_relaxed),
                             std::memory_order_relaxed);
            rtDone.store(true, std::memory_order_relaxed);
        }
    }
}

bool Voice::rtExhausted() const noexcept {
    if (buffering == nullptr || lengthInSamples <= 0)
        return false;
    return buffering->getNextReadPosition() >= lengthInSamples;
}
} // namespace castcue
