// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "MainWindow.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace {
class CastCueApplication : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "CastCue"; }
    const juce::String getApplicationVersion() override { return CASTCUE_VERSION; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String&) override {
        mainWindow = std::make_unique<castcue::MainWindow>();
    }

    void shutdown() override { mainWindow = nullptr; }

    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<castcue::MainWindow> mainWindow;
};
} // namespace

START_JUCE_APPLICATION(CastCueApplication)
