// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "CastCueLookAndFeel.h"

namespace castcue {
namespace {
constexpr float buttonRadius = 10.0f;
constexpr float controlRadius = 8.0f;
} // namespace

CastCueLookAndFeel::CastCueLookAndFeel() {
    setColour(juce::ResizableWindow::backgroundColourId, theme::pageBg);
    setColour(juce::ListBox::backgroundColourId, theme::pageBg);
    setColour(juce::ListBox::textColourId, theme::text);
    setColour(juce::Label::textColourId, theme::text);
    setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    setColour(juce::TextButton::buttonColourId, theme::panel);
    setColour(juce::TextButton::buttonOnColourId, theme::accent);
    setColour(juce::TextButton::textColourOffId, theme::textBright);
    setColour(juce::TextButton::textColourOnId, theme::onAccent);
    setColour(juce::ComboBox::backgroundColourId, theme::panel);
    setColour(juce::ComboBox::outlineColourId, theme::borderStrong);
    setColour(juce::ComboBox::textColourId, theme::text);
    setColour(juce::ComboBox::arrowColourId, theme::textFaint);
    setColour(juce::ComboBox::buttonColourId, theme::panel);
    setColour(juce::PopupMenu::backgroundColourId, theme::panel);
    setColour(juce::PopupMenu::textColourId, theme::text);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, theme::infoTint);
    setColour(juce::PopupMenu::highlightedTextColourId, theme::text);
    setColour(juce::Slider::backgroundColourId, theme::inset);
    setColour(juce::Slider::trackColourId, theme::accent);
    setColour(juce::Slider::thumbColourId, theme::textSoft);
    setColour(juce::Slider::textBoxTextColourId, theme::text);
    setColour(juce::TooltipWindow::backgroundColourId, theme::panel);
    setColour(juce::TooltipWindow::textColourId, theme::text);
    setColour(juce::AlertWindow::backgroundColourId, theme::surface);
    setColour(juce::AlertWindow::textColourId, theme::text);
}

void CastCueLookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& button,
                                              const juce::Colour& backgroundColour,
                                              bool highlighted, bool down) {
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);

    auto base = backgroundColour;
    if (button.getToggleState())
        base = button.findColour(juce::TextButton::buttonOnColourId, true);
    if (base == theme::panel || base.isTransparent())
        base = theme::panel;

    auto fill = base;
    if (down)
        fill = base.darker(0.25f);
    else if (highlighted)
        fill = base.brighter(0.08f);

    g.setColour(fill);
    g.fillRoundedRectangle(bounds, buttonRadius);

    // Hairline border plus a subtle top highlight, like the reference UI.
    auto border = base == theme::accent ? base.darker(0.15f) : theme::borderStrong;
    g.setColour(border);
    g.drawRoundedRectangle(bounds, buttonRadius, 1.0f);

    if (!down) {
        g.setColour(juce::Colours::white.withAlpha(0.04f));
        g.fillRoundedRectangle(bounds.removeFromTop(bounds.getHeight() * 0.45f), buttonRadius);
    }
}

void CastCueLookAndFeel::drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                                          float sliderPos, float /*minSliderPos*/,
                                          float /*maxSliderPos*/, juce::Slider::SliderStyle style,
                                          juce::Slider& slider) {
    if (style != juce::Slider::LinearHorizontal && style != juce::Slider::LinearVertical) {
        LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, 0.0f, 1.0f, style,
                                         slider);
        return;
    }

    const bool horizontal = style == juce::Slider::LinearHorizontal;
    auto bounds = juce::Rectangle<float>((float)x, (float)y, (float)width, (float)height);

    // Fader track: thin dark channel.
    const float trackThickness = 4.0f;
    auto track =
        horizontal
            ? juce::Rectangle<float>(bounds.getX(), bounds.getCentreY() - trackThickness * 0.5f,
                                     bounds.getWidth(), trackThickness)
            : juce::Rectangle<float>(bounds.getCentreX() - trackThickness * 0.5f, bounds.getY(),
                                     trackThickness, bounds.getHeight());

    g.setColour(theme::inset);
    g.fillRoundedRectangle(track, 2.0f);

    // Filled portion.
    auto filled = horizontal ? track.withWidth(juce::jmax(0.0f, sliderPos * track.getWidth()))
                             : track.withTop(track.getBottom() - sliderPos * track.getHeight());
    g.setColour(theme::accent);
    g.fillRoundedRectangle(filled, 2.0f);

    // Fader thumb: small fader cap, light with a darker lower edge.
    constexpr float thumbWidth = 14.0f;
    constexpr float thumbHeight = 22.0f;
    auto thumb =
        horizontal
            ? juce::Rectangle<float>(sliderPos * bounds.getWidth() - thumbWidth * 0.5f,
                                     bounds.getCentreY() - thumbHeight * 0.5f, thumbWidth,
                                     thumbHeight)
            : juce::Rectangle<float>(bounds.getCentreX() - thumbWidth * 0.5f,
                                     (1.0f - sliderPos) * bounds.getHeight() - thumbHeight * 0.5f,
                                     thumbWidth, thumbHeight);

    g.setColour(theme::textSoft);
    g.fillRoundedRectangle(thumb, 3.0f);
    g.setColour(theme::textFaint.withAlpha(0.6f));
    g.fillRoundedRectangle(thumb.removeFromBottom(6.0f).reduced(2.0f, 2.0f), 2.0f);
    juce::ignoreUnused(controlRadius);
}
} // namespace castcue
