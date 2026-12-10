// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
/** The one and only application window. */
class MainWindow : public juce::DocumentWindow {
public:
    MainWindow();

    void closeButtonPressed() override;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
};
} // namespace castcue
