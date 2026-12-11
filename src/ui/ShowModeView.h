// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "BinaryData.h"
#include "IconButton.h"
#include "Localization.h"
#include "ShowController.h"
#include "WaveformBar.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
/** The show-mode screen: cue list, transport (GO / Stop / Panic), project and
    cue file actions. Clicking a row arms it; GO fires the armed cue (or the
    first one) and advances. Accepts dragged audio files and folders. */
class ShowModeView : public juce::Component,
                     private juce::ChangeListener,
                     private juce::Timer,
                     public juce::FileDragAndDropTarget {
public:
    ShowModeView(ShowController& controller, Localization& localization);
    ~ShowModeView() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void updateTexts();

    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray& files, int x, int y) override;

private:
    class CueTable;

    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void timerCallback() override;
    void refreshTransport();
    void refreshCueEditor();
    void addFilesDialog();
    void addFolderDialog();
    void openShowDialog();
    void saveShowDialog();
    void reportSaveFailure();

    ShowController& controller;
    Localization& loc;

    std::unique_ptr<CueTable> table;
    juce::TextButton addFilesButton;
    juce::TextButton addFolderButton;
    juce::TextButton removeButton;
    juce::TextButton clearButton;
    juce::TextButton openButton;
    juce::TextButton saveButton;
    juce::TextButton goButton;
    juce::TextButton stopButton;
    juce::TextButton panicButton;

    // Media transport icons: arm previous, play/pause the show, panic, arm
    // next. Play and pause share one slot like in the daily view.
    IconButton prevButton{BinaryData::arrowleftdouble_svg, BinaryData::arrowleftdouble_svgSize};
    IconButton playButton{BinaryData::play_svg, BinaryData::play_svgSize};
    IconButton pauseIcon{BinaryData::pause_svg, BinaryData::pause_svgSize};
    IconButton stopIconButton{BinaryData::stop_svg, BinaryData::stop_svgSize};
    IconButton nextButton{BinaryData::arrowrightdouble_svg, BinaryData::arrowrightdouble_svgSize};
    juce::Label stateLabel;
    juce::Label dropHintLabel;

    // Bottom strip: waveform of the selected cue plus its volume / fades.
    WaveformBar waveform;
    juce::Label cueTitleLabel;
    juce::Label volumeLabel;
    juce::Label fadeInLabel;
    juce::Label fadeOutLabel;
    juce::Label volumeValueLabel;
    juce::Label fadeInValueLabel;
    juce::Label fadeOutValueLabel;
    juce::Slider cueVolumeSlider;
    juce::Slider fadeInSlider;
    juce::Slider fadeOutSlider;
    juce::String editedCueId;
    juce::File waveformFile;
};
} // namespace castcue
