// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "AudioEngine.h"

#include <cmath>

namespace castcue {
AudioEngine::AudioEngine() = default;

AudioEngine::~AudioEngine() {
    shutdown();
}

void AudioEngine::start(const OutputConfig& newConfig) {
    config = newConfig;
    openDevice();
    running = true;
}

void AudioEngine::applyOutputConfig(const OutputConfig& newConfig) {
    config = newConfig;
    if (running) {
        deviceManager.closeAudioDevice();
        openDevice();
    }
}

void AudioEngine::shutdown() {
    if (!running)
        return;

    running = false;
    player.stopAllVoices();
    showPlayer.stopAllVoices(0.05f);
    sourcePlayer.setSource(nullptr);
    mixer.removeInputSource(&player);
    mixer.removeInputSource(&showPlayer);
    deviceManager.removeAudioCallback(&sourcePlayer);
    deviceManager.closeAudioDevice();
    if (bufferingThread.isThreadRunning())
        bufferingThread.stopThread(1000);
}

void AudioEngine::openDevice() {
    if (!bufferingThread.isThreadRunning())
        bufferingThread.startThread(juce::Thread::Priority::normal);

    juce::String error;
    if (config.followSystemDefault) {
        error = deviceManager.initialise(0, 2, nullptr, true);
    } else {
        const auto xml = juce::parseXML(config.deviceStateXml);
        error = deviceManager.initialise(0, 2, xml.get(), false);
        // A stale saved setup (device unplugged or renamed) must never leave
        // the app silently deaf: fall back to the system default device.
        if (error.isNotEmpty())
            error = deviceManager.initialise(0, 2, nullptr, true);
    }
    juce::ignoreUnused(error); // a failed open is reported through the UI watchdog

    mixer.addInputSource(&player, false);
    mixer.addInputSource(&showPlayer, false);
    deviceManager.addAudioCallback(&sourcePlayer);
    sourcePlayer.setSource(&mixer);
    syncRoutingFromSetup();

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);
    const double newRate = setup.sampleRate;
    const int newBlock = setup.bufferSize;

    const bool changed =
        activeRate > 0.0 && (std::abs(newRate - activeRate) > 0.5 || newBlock != activeBlock);
    activeRate = newRate;
    activeBlock = newBlock;

    if (changed && onEngineReconfigured != nullptr)
        onEngineReconfigured();
}

void AudioEngine::syncRoutingFromSetup() {
    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);

    // Route to the lowest enabled output-channel pair.
    int firstEnabled = -1;
    const int highestBit = setup.outputChannels.getHighestBit();
    for (int bit = 0; bit <= highestBit; ++bit) {
        if (setup.outputChannels[bit]) {
            firstEnabled = bit;
            break;
        }
    }
    player.setOutputChannelOffset(firstEnabled < 0 ? 0 : firstEnabled);
    showPlayer.setOutputChannelOffset(firstEnabled < 0 ? 0 : firstEnabled);
}

juce::String AudioEngine::getDeviceSummary() const {
    auto* device = deviceManager.getCurrentAudioDevice();
    if (device == nullptr)
        return {};

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);

    return juce::String(device->getName()) + " (" + juce::String(setup.sampleRate / 1000.0, 1) +
           " kHz)";
}

void AudioEngine::tick() {
    if (!running)
        return;

    // Following the system default: bring the device back after an outage.
    if (config.followSystemDefault && deviceManager.getCurrentAudioDevice() == nullptr) {
        deviceManager.closeAudioDevice();
        openDevice();
        return;
    }

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    deviceManager.getAudioDeviceSetup(setup);
    syncRoutingFromSetup();

    const bool changed =
        std::abs(setup.sampleRate - activeRate) > 0.5 || setup.bufferSize != activeBlock;
    if (changed) {
        activeRate = setup.sampleRate;
        activeBlock = setup.bufferSize;
        if (onEngineReconfigured != nullptr)
            onEngineReconfigured();
    }
}
} // namespace castcue
