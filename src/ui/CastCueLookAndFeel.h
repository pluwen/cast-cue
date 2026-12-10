// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
/** Dark interface theme applied to every standard JUCE widget. */
class CastCueLookAndFeel : public juce::LookAndFeel_V4 {
public:
    CastCueLookAndFeel();

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                              bool highlighted, bool down) override;

    void drawLinearSlider(juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                          float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle,
                          juce::Slider&) override;
};
} // namespace castcue
