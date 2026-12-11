// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "BinaryData.h"
#include "IconButton.h"
#include "Localization.h"
#include "PlaylistTable.h"
#include "Theme.h"
#include "WaveformBar.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
class DailyController;

/** The everyday-mode screen: now-playing display, transport, playlist and the
    bottom output bar (level meters + volume), following the dark design. */
class DailyModeView : public juce::Component,
                      private juce::Timer,
                      private juce::ChangeListener,
                      public juce::FileDragAndDropTarget {
public:
    DailyModeView(DailyController& controller, Localization& localization);
    ~DailyModeView() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag(const juce::StringArray&) override { return true; }
    void filesDropped(const juce::StringArray& files, int, int) override;

    void updateTexts();

private:
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void refreshTransport();
    void addFilesDialog();
    void addFolderDialog();
    void updatePlayModeFromController();
    void removeSelected();

    DailyController& controller;
    Localization& loc;

    // now-playing display
    juce::Label nowPlayingCaption;
    juce::Label trackTitleLabel;
    juce::Label timeLabel;
    WaveformBar waveform;
    int waveformTrackIndex = -2; // -2: nothing loaded yet, -1: no current track

    // transport (hugeicons SVG icons, see IconButton.h)
    IconButton playButton{BinaryData::play_svg, BinaryData::play_svgSize};
    IconButton pauseIcon{BinaryData::pause_svg, BinaryData::pause_svgSize};
    IconButton prevButton{BinaryData::arrowleftdouble_svg, BinaryData::arrowleftdouble_svgSize};
    IconButton stopButton{BinaryData::stop_svg, BinaryData::stop_svgSize};
    IconButton nextButton{BinaryData::arrowrightdouble_svg, BinaryData::arrowrightdouble_svgSize};
    juce::ComboBox playModeBox;

    // library row
    juce::TextButton addFilesButton, addFolderButton, removeButton, clearButton;
    juce::Label emptyHint;
    std::shared_ptr<PlaylistTable> table; // shared: JUCE 9 checks model lifetime via weak_ptr
};
} // namespace castcue
