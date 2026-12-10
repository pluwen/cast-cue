// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "LevelMeterState.h"
#include "Localization.h"
#include "PlaylistTable.h"
#include "Theme.h"

#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
class DailyController;

/** Horizontal LED-strip peak meter with a click-to-reset clip indicator. */
class LevelMeterBar : public juce::Component {
public:
    void setMeter(LevelMeterState* meterToUse) noexcept { meter = meterToUse; }

    /** Called at ~30 fps from the parent's timer. */
    void tick() {
        if (meter == nullptr)
            return;
        for (int channel = 0; channel < 2; ++channel) {
            const float consumed = meter->consume(channel);
            display[channel] = juce::jmax(consumed, display[channel] * 0.82f);
        }
        clipShown = meter->clipLatched();
        repaint();
    }

    void paint(juce::Graphics& g) override {
        auto bounds = getLocalBounds().toFloat();
        const float rowHeight = 6.0f;
        const float gap = 4.0f;

        for (int channel = 0; channel < 2; ++channel) {
            auto bar = bounds.removeFromTop(rowHeight);
            if (channel == 0)
                bounds.removeFromTop(gap);

            const float level = juce::jlimit(0.0f, 1.0f, display[channel]);
            const float segmentWidth = 4.0f;
            const float segmentGap = 1.0f;
            const int totalSegments =
                juce::jmax(1, (int)((bar.getWidth() + segmentGap) / (segmentWidth + segmentGap)));
            const int litSegments = (int)std::lround(level * (float)totalSegments);

            for (int segment = 0; segment < totalSegments; ++segment) {
                auto segmentRect = bar.removeFromLeft(segmentWidth);
                bounds.removeFromLeft(segmentGap);
                g.setColour(segment < litSegments ? theme::accent : theme::barTrack);
                g.fillRoundedRectangle(segmentRect, 1.0f);
            }

            // Clip indicator at the right end.
            auto clipDot =
                juce::Rectangle<float>(bar.getRight() - 7.0f, bar.getY() - 1.0f, 8.0f, 8.0f);
            g.setColour(clipShown ? theme::danger : theme::danger.withAlpha(0.25f));
            g.fillRoundedRectangle(clipDot, 2.0f);
        }
    }

    void mouseDown(const juce::MouseEvent&) override {
        if (meter != nullptr)
            meter->resetClip();
        clipShown = false;
        repaint();
    }

private:
    LevelMeterState* meter = nullptr;
    float display[2]{0.0f, 0.0f};
    bool clipShown = false;
};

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
    juce::Slider positionSlider{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};

    // transport
    juce::TextButton playButton, prevButton, stopButton, nextButton;
    juce::ComboBox playModeBox;

    // library row
    juce::TextButton addFilesButton, addFolderButton, removeButton, clearButton;
    juce::Label emptyHint;
    std::shared_ptr<PlaylistTable> table; // shared: JUCE 9 checks model lifetime via weak_ptr

    // bottom output bar
    juce::Label mainOutputCaption;
    juce::Label mainVolumeCaption;
    LevelMeterBar meterBar;
    juce::Slider volumeSlider{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    juce::TextButton muteButton;

    bool userDraggingPosition = false;
    juce::Rectangle<int> bottomBarBounds;
};
} // namespace castcue
