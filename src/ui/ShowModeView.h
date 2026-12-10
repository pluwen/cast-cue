// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "Localization.h"
#include "ShowController.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
/** The show-mode screen: cue list on the left, transport panel (GO / Stop /
    Panic) and cue actions on the right. Clicking a row arms it; GO fires the
    armed cue (or the first one) and advances. */
class ShowModeView : public juce::Component, private juce::ChangeListener {
public:
    ShowModeView(ShowController& controller, Localization& localization);
    ~ShowModeView() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void updateTexts();

private:
    class CueTable;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void refreshTransport();
    void addFilesDialog();

    ShowController& controller;
    Localization& loc;

    std::unique_ptr<CueTable> table;
    juce::TextButton addFilesButton;
    juce::TextButton removeButton;
    juce::TextButton clearButton;
    juce::TextButton goButton;
    juce::TextButton stopButton;
    juce::TextButton panicButton;
    juce::Label stateLabel;
};
} // namespace castcue
