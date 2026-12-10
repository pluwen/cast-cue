// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

// CastCue visual language, shared by everyday mode and show mode.
// Values come from the approved dark interface design.
namespace castcue::theme {
using juce::Colour;

// Surfaces, darkest to lightest.
inline const Colour pageBg{0xff10141D};
inline const Colour inset{0xff0A0D14};
inline const Colour surface{0xff151B26};
inline const Colour raised{0xff181F2B};
inline const Colour panel{0xff1C2333};

// Lines.
inline const Colour border{0xff222A38};
inline const Colour borderStrong{0xff2A3346};
inline const Colour divider{0xff1A2130};
inline const Colour barTrack{0xff232B3A};

// Text.
inline const Colour text{0xffE8ECF1};
inline const Colour textBright{0xffD5DCE4};
inline const Colour textSoft{0xffC9D1DA};
inline const Colour textMuted{0xffB6C0CA};
inline const Colour textFaint{0xff8D98AD};

// Accent (amber): playing, GO, meter fill.
inline const Colour accent{0xffFFB020};
inline const Colour onAccent{0xff1A1300};
inline const Colour accentTint{0xff221B0E};
inline const Colour accentBorder{0xff5A4214};

// Info (blue): standby, selection.
inline const Colour info{0xff6EA8FF};
inline const Colour infoTint{0xff121C2E};
inline const Colour infoBorder{0xff24406E};

// Danger (red): panic stop.
inline const Colour danger{0xffFF8A8E};
inline const Colour dangerTint{0xff1C1214};
inline const Colour dangerBorder{0xff5C2A2D};

// Badge border for neutral number chips.
inline const Colour badgeBorder{0xff323C50};

/** Monospaced font for times, numbers and technical text. */
inline juce::FontOptions monoFont(float height) {
    return juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), height, juce::Font::plain);
}

inline juce::FontOptions uiFont(float height, bool bold = false) {
    return juce::FontOptions(height, bold ? juce::Font::bold : juce::Font::plain);
}
} // namespace castcue::theme
