// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {

/** Round button that renders an embedded SVG icon tinted by state.
    Hugeicons SVGs use stroke="currentColor", so tinting is done by
    substituting the colour before parsing. */
class IconButton : public juce::Button {
public:
    IconButton(const void* svgBytesToUse, int svgBytesSizeToUse)
        : juce::Button({}), svgBytes(svgBytesToUse), svgBytesSize(svgBytesSizeToUse) {}

    void paintButton(juce::Graphics& g, bool over, bool down) override {
        auto area = getLocalBounds().toFloat();

        if (over && isEnabled()) {
            g.setColour(theme::raised.brighter(0.07f));
            g.fillRoundedRectangle(area, 8.0f);
        }

        auto tint = theme::textSoft;
        if (down && isEnabled())
            tint = theme::text;
        else if (over && isEnabled())
            tint = theme::text;
        if (getToggleState())
            tint = theme::accent;
        else if (!isEnabled())
            tint = theme::textFaint;

        const float side = juce::jmin(area.getWidth(), area.getHeight());
        auto iconArea = area.withSizeKeepingCentre(side * 0.52f, side * 0.52f);
        if (auto* icon = drawableFor(tint))
            icon->drawWithin(g, iconArea, juce::RectanglePlacement::centred, 1.0f);
    }

private:
    juce::Drawable* drawableFor(const juce::Colour& tint) {
        if (cached && cachedTint == tint)
            return cached.get();

        const juce::String svg = juce::String::createStringFromData(svgBytes, svgBytesSize);
        // LunaSVG (JUCE 9's SVG engine) falls back to "no paint" on invalid
        // colours; toDisplayString() has no leading '#', so add it.
        const juce::String tinted = svg.replace("currentColor", "#" + tint.toDisplayString(false));
        cached = juce::Drawable::createFromImageData(tinted.toUTF8(), tinted.getNumBytesAsUTF8());
        cachedTint = tint;
        return cached.get();
    }

    const void* svgBytes;
    int svgBytesSize;
    juce::Colour cachedTint;
    std::unique_ptr<juce::Drawable> cached;
};

} // namespace castcue
