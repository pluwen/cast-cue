// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "Show.h"

#include <juce_data_structures/juce_data_structures.h>
#include <juce_events/juce_events.h>

#include <functional>
#include <string>
#include <vector>

namespace castcue {

/** The audio surface the show transport needs. Implemented by the audio layer
    (ShowPlayer) and by fakes in tests; the transport itself stays headless. */
class ShowTransportHooks {
public:
    virtual ~ShowTransportHooks() = default;

    /** Starts the cue's file on the engine with the cue's volume and fades.
        Called only for playable cues. */
    virtual void playCue(const Cue& cue) = 0;
    /** Fades out and releases the given cue's voice; no-op when it is not
        playing. */
    virtual void stopCue(const juce::String& id) = 0;
    /** Fades out and releases every voice this transport started. */
    virtual void stopAll() = 0;
    /** True while at least one voice started by this transport is audible. */
    virtual bool anyVoiceActive() const = 0;
};

/** Possible states of the show transport. */
enum class TransportState {
    idle,    // nothing loaded or playing
    standby, // a cue is armed, GO fires it
    playing  // at least one cue voice is audible
};

juce::String toString(TransportState state);

/** The show-mode transport state machine: standby / GO / stops. Pure logic;
    all audio effects go through ShowTransportHooks, so the whole machine is
    testable headlessly. Runs on the message thread (like DailyController). */
class ShowTransport : public juce::ChangeBroadcaster {
public:
    explicit ShowTransport(ShowTransportHooks& hooks);

    Show& getShow() noexcept { return show; }
    TransportState getState() const noexcept { return state; }
    /** The cue a GO would fire; empty when none is armed. */
    juce::String getStandbyId() const;

    // ---- commands -----------------------------------------------------------
    /** Arms the cue at the index (or clears with -1). */
    void standby(int index);
    /** Fires the standby cue (or the first cue when nothing is armed) and
        advances the standby pointer. */
    void go();
    /** Fades out every sounding voice and re-arms the cue that fired last,
        so GO can repeat from there. */
    void stop();
    /** Fades out everything immediately; the pointer is kept. */
    void panic();

    /** Called by the UI timer when hooks report no audible voice any more. */
    void acknowledgeAllSilent();

    // ---- change notification ---------------------------------------------------
    using juce::ChangeBroadcaster::sendChangeMessage;

private:
    void setState(TransportState newState);
    void enterStandbyOrIdle();

    ShowTransportHooks& hooks;
    Show show;
    TransportState state = TransportState::idle;
    /** Index of the most recently fired cue; -1 before the first GO. The
        standby pointer clears when the show runs past its end, so this is
        what stop() falls back to at the end of a show. */
    int lastFiredIndex = -1;
};
} // namespace castcue
