// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "DailyModeView.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

namespace castcue {
class DailyController;

/** The one and only application window: a header with the mode switch and
    output summary, then the per-mode screens. */
class MainWindow : public juce::DocumentWindow {
public:
    MainWindow(DailyController& controller, Localization& localization);
    ~MainWindow() override;

    void closeButtonPressed() override;

private:
    class Content;
    std::unique_ptr<Content> content;
};
} // namespace castcue
