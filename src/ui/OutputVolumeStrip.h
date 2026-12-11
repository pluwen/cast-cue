// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "DailyController.h"
#include "LevelMeterState.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
/** Compact stereo output control for the window header: two vertical bars
    (left / right) that double as a live level meter and a master-volume
    fader. Dragging vertically on the bars sets the master volume; a clip dot
    above the bars latches on clipping and resets on click. */
class OutputVolumeStrip : public juce::Component, private juce::Timer {
public:
    explicit OutputVolumeStrip(DailyController& controllerToUse)
        : controller(controllerToUse), meter(controller.getEngine().getPlayer().getMeter()) {
        setOpaque(false);
        startTimerHz(30);
    }

    ~OutputVolumeStrip() override { stopTimer(); }

    void paint(juce::Graphics& g) override {
        const auto area = barsBounds();
        const float barWidth = 9.0f;
        const auto leftBar = area.withWidth(barWidth);
        const auto rightBar = area.withX(area.getX() + barWidth + barGap).withWidth(barWidth);

        const bool muted = controller.isMuted();
        const float volume = juce::jlimit(0.0f, 1.0f, controller.getVolume());

        drawChannel(g, leftBar, display[0], volume, muted);
        drawChannel(g, rightBar, display[1], volume, muted);

        // Channel labels under the bars.
        g.setFont(theme::uiFont(9.0f));
        g.setColour(theme::textFaint);
        const float labelY = area.getBottom();
        g.drawText("L", juce::Rectangle<float>(leftBar.getX(), labelY, barWidth, 10.0f),
                   juce::Justification::centred);
        g.drawText("R", juce::Rectangle<float>(rightBar.getX(), labelY, barWidth, 10.0f),
                   juce::Justification::centred);

        // Clip dot centered above the bars.
        auto dot = juce::Rectangle<float>(getWidth() * 0.5f - 3.0f, 2.0f, 6.0f, 6.0f);
        g.setColour(clipShown ? theme::danger : theme::danger.withAlpha(0.25f));
        g.fillEllipse(dot);
    }

    void mouseDown(const juce::MouseEvent& event) override {
        if (event.position.y < 10.0f) {
            meter.resetClip();
            clipShown = false;
            repaint();
            return;
        }
        applyVolumeFrom(event.position.y);
        dragging = true;
    }

    void mouseDrag(const juce::MouseEvent& event) override {
        if (dragging)
            applyVolumeFrom(event.position.y);
    }

    void mouseUp(const juce::MouseEvent&) override { dragging = false; }

    void mouseDoubleClick(const juce::MouseEvent&) override { controller.toggleMute(); }

private:
    juce::Rectangle<float> barsBounds() const {
        const float width = (float)getWidth();
        const float barWidth = 9.0f;
        const float total = barWidth * 2.0f + barGap;
        const float x = (width - total) * 0.5f;
        return {x, 11.0f, total, (float)getHeight() - 23.0f};
    }

    static void drawChannel(juce::Graphics& g, const juce::Rectangle<float>& barRect, float level,
                            float volume, bool muted) {
        juce::Rectangle<float> bar = barRect;
        g.setColour(theme::barTrack);
        g.fillRoundedRectangle(bar, 3.0f);

        const float filled = juce::jlimit(0.0f, 1.0f, level);
        if (filled > 0.0f) {
            auto fill = bar.removeFromBottom(bar.getHeight() * filled);
            g.setColour(muted ? theme::textFaint.withAlpha(0.4f) : theme::accent);
            g.fillRoundedRectangle(fill, 3.0f);
        }

        // Volume handle line across the bar.
        const float handleY = bar.getBottom() - bar.getHeight() * volume;
        g.setColour(muted ? theme::textFaint : theme::textBright);
        g.fillRect(bar.getX() - 2.0f, handleY - 0.75f, bar.getWidth() + 4.0f, 1.5f);
    }

    void applyVolumeFrom(float y) {
        auto bars = barsBounds();
        const float volume = juce::jlimit(0.0f, 1.0f, 1.0f - (y - bars.getY()) / bars.getHeight());
        controller.setVolume(volume);
        repaint();
    }

    void timerCallback() override {
        for (int channel = 0; channel < 2; ++channel) {
            const float consumed = meter.consume(channel);
            display[channel] = juce::jmax(consumed, display[channel] * 0.82f);
        }
        clipShown = meter.clipLatched();
        repaint();
    }

    DailyController& controller;
    LevelMeterState& meter;
    float display[2]{0.0f, 0.0f};
    bool clipShown = false;
    bool dragging = false;
    static constexpr float barGap = 5.0f;
};
} // namespace castcue
