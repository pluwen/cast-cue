// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "MainWindow.h"

namespace castcue {
namespace {
class BlankContent : public juce::Component {
public:
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff1c2333));
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.setFont(juce::FontOptions(18.0f));
        g.drawFittedText(juce::String("CastCue ") + CASTCUE_VERSION, getLocalBounds(),
                         juce::Justification::centred, 1);
    }
};
} // namespace

MainWindow::MainWindow()
    : juce::DocumentWindow("CastCue", juce::Colour(0xff1c2333), juce::DocumentWindow::allButtons) {
    setUsingNativeTitleBar(true);
    setResizable(true, false);
    setResizeLimits(960, 600, 8192, 8192);
    setContentOwned(new BlankContent(), true);
    centreWithSize(1200, 800);
    setVisible(true);
}

void MainWindow::closeButtonPressed() {
    if (auto* app = juce::JUCEApplication::getInstance())
        app->systemRequestedQuit();
}
} // namespace castcue
