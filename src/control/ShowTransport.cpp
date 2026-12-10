// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "ShowTransport.h"

namespace castcue {
namespace {}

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
    sendSynchronousChangeMessage();
}

void ShowTransport::go() {
    // Nothing armed: GO starts the show from the top — unless the pointer
    // cleared because the show already ran past its end (then GO is spent).
    int index = show.getStandbyIndex();
    if (index < 0) {
        if (state == TransportState::playing && lastFiredIndex >= 0) {
            sendSynchronousChangeMessage();
            return;
        }
        index = show.size() > 0 ? 0 : -1;
    }
    if (index < 0) {
        sendSynchronousChangeMessage();
        return;
    }

    // Arm the picked cue so the post-GO pointer advances from it.
    show.setStandbyIndex(index);

    const Cue& cue = show.cueAt(index);
    if (!cue.playable) {
        // A broken cue must not halt the show: skip past it and stay armed.
        show.setStandbyIndex(show.nextIndex());
        sendSynchronousChangeMessage();
        return;
    }

    hooks.playCue(cue);
    lastFiredIndex = index;
    show.setStandbyIndex(show.nextIndex());
    setState(TransportState::playing);
    sendSynchronousChangeMessage();
}

void ShowTransport::stop() {
    // Fade the armed cue; at the end of a show (pointer cleared) fall back to
    // the cue that fired last and re-arm it, so GO can repeat from here.
    int target = show.getStandbyIndex();
    if (target < 0 || target >= show.size())
        target = lastFiredIndex;
    if (target >= 0 && target < show.size() && hooks.anyVoiceActive()) {
        hooks.stopCue(show.cueAt(target).id.toString());
        show.setStandbyIndex(target);
    }
    if (!hooks.anyVoiceActive())
        enterStandbyOrIdle();
    sendSynchronousChangeMessage();
}

void ShowTransport::panic() {
    hooks.stopAll();
    enterStandbyOrIdle();
    sendSynchronousChangeMessage();
}

void ShowTransport::acknowledgeAllSilent() {
    const bool silent = !hooks.anyVoiceActive();
    if (state == TransportState::playing && silent) {
        // The show ran to its end: standby again from the top.
        if (show.getStandbyIndex() < 0 && show.size() > 0)
            show.setStandbyIndex(0);
        enterStandbyOrIdle();
    } else if (state == TransportState::standby && show.getStandbyIndex() < 0) {
        // The armed cue vanished; drop to idle.
        enterStandbyOrIdle();
    }
    sendSynchronousChangeMessage();
}

void ShowTransport::setState(TransportState newState) {
    if (state == newState)
        return;
    state = newState;
    sendSynchronousChangeMessage();
}

void ShowTransport::enterStandbyOrIdle() {
    setState(show.getStandbyIndex() >= 0 ? TransportState::standby : TransportState::idle);
}
} // namespace castcue
