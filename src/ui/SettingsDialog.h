// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "DailyModeView.h"
#include "Localization.h"

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
class DailyController;

/** Settings dialog: audio output page and a general page (language,
    position resume). Changes apply immediately; there is no OK button. */
class SettingsDialog : public juce::DocumentWindow {
public:
    SettingsDialog(DailyController& controller, Localization& localization);
    ~SettingsDialog() override;

    void closeButtonPressed() override;

private:
    class Panel;
    std::unique_ptr<Panel> panel;
};
} // namespace castcue
