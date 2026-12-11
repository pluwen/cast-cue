// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include <catch2/catch_test_macros.hpp>

#include "ShowTransport.h"

#include <set>

using castcue::Cue;
using castcue::ShowTransport;
using castcue::TransportState;

namespace {
/** Registers the test thread as the JUCE message thread so broadcaster
    assertions pass in headless runs. */
struct MessageThreadScope {
    MessageThreadScope() { juce::MessageManager::getInstance()->setCurrentThreadAsMessageThread(); }
};

/** Records every hook call; voice activity is simulated with a counter. */
struct FakeHooks : castcue::ShowTransportHooks {
    void playCue(const Cue& cue) override {
        played.push_back(cue.id.toString());
        ++activeVoices;
    }

    void stopCue(const juce::String& id) override {
        stopped.push_back(id);
        // One voice per cue in the fake; stopping an unknown id is a no-op.
        if (std::find(played.begin(), played.end(), id) != played.end())
            --activeVoices;
    }

    void stopAll() override {
        stopAllCalls += 1;
        activeVoices = 0;
    }

    bool anyVoiceActive() const override { return activeVoices > 0; }

    std::vector<juce::String> played;
    std::vector<juce::String> stopped;
    int stopAllCalls = 0;
    int activeVoices = 0;
};

/** Counts change messages so tests can assert notification behaviour. */
struct ChangeSpy : juce::ChangeListener {
    explicit ChangeSpy(juce::ChangeBroadcaster& b) : broadcaster(b) {
        broadcaster.addChangeListener(this);
    }
    ~ChangeSpy() override { broadcaster.removeChangeListener(this); }
    void changeListenerCallback(juce::ChangeBroadcaster*) override { ++count; }

    juce::ChangeBroadcaster& broadcaster;
    int count = 0;
};

Cue makePlayableCue(int number) {
    Cue cue;
    cue.name = "Cue " + juce::String(number);
    cue.file = juce::File::getCurrentWorkingDirectory().getChildFile("cue" + juce::String(number) +
                                                                     ".wav");
    return cue;
}

Cue makeBrokenCue(int number) {
    Cue cue = makePlayableCue(number);
    cue.playable = false;
    cue.errorReason = "file is missing";
    return cue;
}

void add(ShowTransport& transport, const Cue& cue) {
    transport.getShow().addCue(cue);
}
} // namespace

TEST_CASE("GO fires the armed cue and advances the standby pointer", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    ChangeSpy spy(transport);
    const Cue first = makePlayableCue(1);
    const Cue second = makePlayableCue(2);
    add(transport, first);
    add(transport, second);

    REQUIRE(transport.getState() == TransportState::idle);

    // Armed GO fires exactly the armed cue and moves the pointer on.
    transport.standby(0);
    transport.go();
    REQUIRE(hooks.played.size() == 1);
    REQUIRE(hooks.played.back() == first.id.toString());
    REQUIRE(transport.getStandbyId() == second.id.toString());
    REQUIRE(transport.getState() == TransportState::playing);
    REQUIRE(spy.count > 0);

    // The next GO fires the following cue.
    transport.go();
    REQUIRE(hooks.played.size() == 2);
    REQUIRE(hooks.played.back() == second.id.toString());
}

TEST_CASE("GO with nothing armed starts the show from the top", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    const Cue first = makePlayableCue(1);
    const Cue second = makePlayableCue(2);
    add(transport, first);
    add(transport, second);

    transport.go();
    REQUIRE(hooks.played.size() == 1);
    REQUIRE(hooks.played.back() == first.id.toString());
    REQUIRE(transport.getStandbyId() == second.id.toString());
}

TEST_CASE("GO on an empty show and on the show end are safe no-ops", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    ChangeSpy spy(transport);

    transport.go(); // empty show
    REQUIRE(hooks.played.empty());
    REQUIRE(transport.getState() == TransportState::idle);

    transport.getShow().addCue(makePlayableCue(1));
    transport.standby(0);
    transport.go(); // fires the last cue, pointer reaches the end
    REQUIRE(hooks.played.size() == 1);
    transport.go(); // past the end: no new voice
    REQUIRE(hooks.played.size() == 1);
    REQUIRE(transport.getState() == TransportState::playing);
    REQUIRE(spy.count > 0);
}

TEST_CASE("a broken cue is skipped without halting the show", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    const Cue broken = makeBrokenCue(1);
    const Cue good = makePlayableCue(2);
    add(transport, broken);
    add(transport, good);

    transport.standby(0);
    transport.go(); // broken: skipped, no audio, pointer advances
    REQUIRE(hooks.played.empty());
    REQUIRE(transport.getStandbyId() == good.id.toString());
    REQUIRE(transport.getState() == TransportState::standby);

    transport.go();
    REQUIRE(hooks.played.size() == 1);
    REQUIRE(hooks.played.back() == good.id.toString());
    REQUIRE(transport.getState() == TransportState::playing);
}

TEST_CASE("stop fades everything and re-arms the fired cue", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    const Cue first = makePlayableCue(1);
    const Cue second = makePlayableCue(2);
    const Cue third = makePlayableCue(3);
    add(transport, first);
    add(transport, second);
    add(transport, third);

    transport.standby(0);
    transport.go();
    REQUIRE(hooks.activeVoices == 1);
    // GO advanced the pointer past the cue that is now sounding.
    REQUIRE(transport.getStandbyId() == second.id.toString());

    transport.stop();
    REQUIRE(hooks.stopAllCalls == 1);
    REQUIRE_FALSE(hooks.anyVoiceActive());
    // The pointer re-arms the cue that fired so GO repeats from there.
    REQUIRE(transport.getStandbyId() == first.id.toString());
    REQUIRE(transport.getState() == TransportState::standby);

    // Stopping when nothing plays is a harmless no-op.
    hooks.stopAllCalls = 0;
    transport.stop();
    REQUIRE(hooks.stopAllCalls == 1);
    REQUIRE(transport.getStandbyId() == first.id.toString());
    REQUIRE(transport.getState() == TransportState::standby);
}

TEST_CASE("panic silences everything immediately and returns to standby", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    add(transport, makePlayableCue(1));
    add(transport, makePlayableCue(2));

    transport.standby(0);
    transport.go();
    REQUIRE(transport.getState() == TransportState::playing);

    transport.panic();
    REQUIRE(hooks.stopAllCalls == 1);
    REQUIRE(hooks.activeVoices == 0);
    REQUIRE(transport.getState() == TransportState::standby);
}

TEST_CASE("removing the armed cue drops the transport back to idle", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    add(transport, makePlayableCue(1));

    transport.standby(0);
    REQUIRE(transport.getState() == TransportState::standby);

    transport.getShow().removeCues({0}, nullptr);
    transport.acknowledgeAllSilent();
    REQUIRE(transport.getStandbyId().isEmpty());
    REQUIRE(transport.getState() == TransportState::idle);
}

TEST_CASE("standby re-arming and clearing keep the state machine honest", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    add(transport, makePlayableCue(1));

    transport.standby(0);
    REQUIRE(transport.getState() == TransportState::standby);
    transport.standby(-1); // clear the arm
    REQUIRE(transport.getStandbyId().isEmpty());
    REQUIRE(transport.getState() == TransportState::standby); // pointer cleared, state unchanged
}

TEST_CASE("voice end is acknowledged only in the playing state", "[control]") {
    MessageThreadScope mt;
    FakeHooks hooks;
    ShowTransport transport(hooks);
    add(transport, makePlayableCue(1));

    // Acknowledging silence while idle/standby must not change the state.
    transport.acknowledgeAllSilent();
    REQUIRE(transport.getState() == TransportState::idle);

    transport.standby(0);
    transport.acknowledgeAllSilent();
    REQUIRE(transport.getState() == TransportState::standby);

    transport.go();
    hooks.activeVoices = 0; // the voice ran to its end
    transport.acknowledgeAllSilent();
    REQUIRE(transport.getState() == TransportState::standby);
    REQUIRE(transport.getStandbyId() == transport.getShow().cueAt(0).id.toString());
}
