// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "ShowTransport.h"

namespace castcue {
namespace {
constexpr int noCue = -1;
}

juce::String toString(TransportState state) {
    switch (state) {
    case TransportState::idle:
        return "idle";
    case TransportState::standby:
        return "standby";
    case TransportState::playing:
        return "playing";
    }
    return "idle";
}

ShowTransport::ShowTransport(ShowTransportHooks& transportHooks) : hooks(transportHooks) {}

juce::String ShowTransport::getStandbyId() const {
    const int index = show.getStandbyIndex();
    return index >= 0 ? show.cueAt(index).id.toString() : juce::String();
}

void ShowTransport::standby(int index) {
    show.setStandbyIndex(index);
    if (index >= 0 && state == TransportState::idle)
        setState(TransportState::standby);
    sendChangeMessage();
}

void ShowTransport::go() {
    // Nothing armed: GO starts the show from the top; an empty show ignores GO.
    int index = show.getStandbyIndex();
    if (index < 0)
        index = show.size() > 0 ? 0 : noCue;
    if (index == noCue) {
        sendChangeMessage();
        return;
    }

    const Cue& cue = show.cueAt(index);
    if (!cue.playable) {
        // A broken cue must not halt the show: skip past it and stay armed.
        show.setStandbyIndex(show.nextIndex());
        sendChangeMessage();
        return;
    }

    hooks.playCue(cue);
    show.setStandbyIndex(show.nextIndex());
    setState(TransportState::playing);
    sendChangeMessage();
}

void ShowTransport::stop() {
    const int index = show.getStandbyIndex();
    if (index >= 0)
        hooks.stopCue(show.cueAt(index).id.toString());
    if (!hooks.anyVoiceActive())
        enterStandbyOrIdle();
    sendChangeMessage();
}

void ShowTransport::panic() {
    hooks.stopAll();
    enterStandbyOrIdle();
    sendChangeMessage();
}

void ShowTransport::acknowledgeAllSilent() {
    if (state == TransportState::playing && !hooks.anyVoiceActive())
        enterStandbyOrIdle();
    sendChangeMessage();
}

void ShowTransport::setState(TransportState newState) {
    if (state == newState)
        return;
    state = newState;
    sendChangeMessage();
}

void ShowTransport::enterStandbyOrIdle() {
    setState(show.getStandbyIndex() >= 0 ? TransportState::standby : TransportState::idle);
}
} // namespace castcue
