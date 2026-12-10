// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "MainWindow.h"

#include "AudioEngine.h"
#include "DailyController.h"
#include "SettingsDialog.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
namespace {
/** Small brand mark: rounded plate, amber play triangle, sound arcs. */
class LogoComponent : public juce::Component {
public:
    void paint(juce::Graphics& g) override {
        auto area = getLocalBounds().toFloat();
        const float side = juce::jmin(area.getWidth(), area.getHeight());
        auto plate = area.withSizeKeepingCentre(side, side);
        g.setColour(theme::panel);
        g.fillRoundedRectangle(plate, side * 0.25f);

        const float scale = side / 26.0f;
        juce::Path triangle;
        const float cx = plate.getCentreX() - 1.5f * scale;
        const float cy = plate.getCentreY();
        const float h = 3.4f * scale;
        triangle.addTriangle(cx - 2.6f * scale, cy - h, cx - 2.6f * scale, cy + h, cx + h * 0.88f,
                             cy);
        g.setColour(theme::accent);
        g.fillPath(triangle);

        for (const float radius : {4.6f, 8.0f}) {
            juce::Path arc;
            const float r = radius * scale * 0.92f;
            arc.addArc(cx - r, cy - r, r * 2.0f, r * 2.0f, -1.05f, 1.05f, true);
            g.setColour(theme::accent);
            juce::Path stroke;
            stroke.addPath(arc);
            juce::PathStrokeType(1.4f * scale, juce::PathStrokeType::curved)
                .createStrokedPath(stroke, arc, juce::AffineTransform(), 4.0f);
            g.fillPath(stroke);
        }
    }
};

/** Pill-shaped status chip (device summary, MIDI status). */
class PillButton : public juce::Button {
public:
    PillButton(juce::String textToUse, bool withAmberDot)
        : juce::Button({}), text(std::move(textToUse)), dot(withAmberDot) {}

    void setText(juce::String newText) {
        text = std::move(newText);
        repaint();
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override {
        auto area = getLocalBounds().toFloat();
        auto fill = theme::raised;
        if (down)
            fill = fill.darker(0.2f);
        else if (over && isEnabled())
            fill = fill.brighter(0.07f);
        g.setColour(fill);
        g.fillRoundedRectangle(area, 8.0f);
        g.setColour(theme::borderStrong);
        g.drawRoundedRectangle(area.reduced(0.5f), 8.0f, 1.0f);

        auto content = area.reduced(12.0f, 0.0f);
        g.setFont(theme::uiFont(12.0f));
        g.setColour(isEnabled() ? theme::textSoft : theme::textFaint);

        // Speaker glyph.
        const float cy = content.getCentreY();
        const float gx = content.getX();
        juce::Path speaker;
        speaker.addRectangle(gx, cy - 4.0f, 4.0f, 8.0f);
        speaker.addQuadrilateral(gx + 4.0f, cy - 4.0f, gx + 4.0f, cy + 4.0f, gx + 9.5f, cy + 7.0f,
                                 gx + 9.5f, cy - 7.0f);
        g.fillPath(speaker);
        content.removeFromLeft(15.0f);

        if (dot)
            content.removeFromRight(12.0f);
        g.drawText(text, content, juce::Justification::centredLeft);

        if (dot) {
            g.setColour(theme::accent);
            g.fillEllipse(area.getRight() - 18.0f, cy - 3.0f, 6.0f, 6.0f);
        }
    }

private:
    juce::String text;
    bool dot = false;
};

/** Lock button placeholder (lock mode arrives with the control milestone). */
class LockButton : public juce::Button {
public:
    LockButton() : juce::Button("lock") { setEnabled(false); }

    void paintButton(juce::Graphics& g, bool, bool) override {
        auto area = getLocalBounds().toFloat();
        g.setColour(theme::panel);
        g.fillRoundedRectangle(area, 8.0f);
        g.setColour(theme::borderStrong);
        g.drawRoundedRectangle(area.reduced(0.5f), 8.0f, 1.0f);

        auto body =
            juce::Rectangle<float>(area.getCentreX() - 7.0f, area.getCentreY() - 1.5f, 14.0f, 9.5f);
        g.setColour(theme::textFaint);
        g.fillRoundedRectangle(body, 2.0f);
        juce::Path shackle;
        const float cx = area.getCentreX();
        const float cy = area.getCentreY() - 1.5f;
        shackle.addArc(cx - 3.5f, cy - 6.5f, 7.0f, 10.0f, juce::MathConstants<float>::pi, 0.0f);
        juce::Path stroke;
        juce::PathStrokeType(1.6f).createStrokedPath(stroke, shackle);
        g.fillPath(stroke);
    }
};
} // namespace

class MainWindow::Content : public juce::Component,
                            public juce::DragAndDropContainer,
                            private juce::ChangeListener {
public:
    Content(DailyController& controllerToUse, Localization& localizationToUse)
        : controller(controllerToUse), loc(localizationToUse),
          dailyView(controllerToUse, localizationToUse) {
        addAndMakeVisible(logo);
        addAndMakeVisible(appTitle);
        addAndMakeVisible(versionLabel);
        addAndMakeVisible(dailyButton);
        addAndMakeVisible(showButton);
        addAndMakeVisible(deviceButton);
        addAndMakeVisible(midiChip);
        addAndMakeVisible(lockButton);
        addAndMakeVisible(dailyView);

        dailyButton.setClickingTogglesState(true);
        showButton.setClickingTogglesState(true);
        dailyButton.setRadioGroupId(4001);
        showButton.setRadioGroupId(4001);
        dailyButton.setToggleState(true, juce::dontSendNotification);

        dailyButton.onClick = [this] { setMode(true); };
        showButton.onClick = [this] { setMode(false); };

        deviceButton.onClick = [this] {
            if (settingsDialog == nullptr)
                settingsDialog = std::make_unique<SettingsDialog>(controller, loc);
            else
                settingsDialog->setVisible(true);
            settingsDialog->toFront(true);
        };

        appTitle.setFont(theme::uiFont(15.0f, true));
        appTitle.setColour(juce::Label::textColourId, theme::text);
        versionLabel.setFont(theme::monoFont(12.0f));
        versionLabel.setColour(juce::Label::textColourId, theme::textFaint);
        versionLabel.setText(CASTCUE_VERSION, juce::dontSendNotification);

        loc.addChangeListener(this);
        controller.transportChanged.addChangeListener(this);
        updateTexts();
        refreshDeviceSummary();
        setMode(true);
    }

    ~Content() override {
        loc.removeChangeListener(this);
        controller.transportChanged.removeChangeListener(this);
    }

    void paint(juce::Graphics& g) override { g.fillAll(theme::pageBg); }

    void resized() override {
        auto area = getLocalBounds();

        // Header: surface strip with the brand, mode switch, device chips.
        auto header = area.removeFromTop(52);
        {
            auto content = header.reduced(20, 0);
            logo.setBounds(content.removeFromLeft(26).removeFromTop(26).translated(0, 0));
            content.removeFromLeft(10);
            appTitle.setBounds(content.removeFromLeft(76).removeFromTop(52));
            content.removeFromLeft(10);
            content.removeFromLeft(12);
            versionLabel.setBounds(content.removeFromLeft(60).removeFromTop(52));

            lockButton.setBounds(content.removeFromRight(36).removeFromTop(36).translated(0, 8));
            content.removeFromRight(10);
            midiChip.setBounds(content.removeFromRight(92).removeFromTop(32).translated(0, 10));
            content.removeFromRight(8);
            deviceButton.setBounds(
                content.removeFromRight(230).removeFromTop(32).translated(0, 10));
        }

        dailyView.setBounds(area);
        if (showModeActive && showPlaceholder != nullptr)
            showPlaceholder->setBounds(area);
    }

private:
    void setMode(bool daily) {
        showModeActive = !daily;

        dailyView.setVisible(daily);

        // Show mode arrives in a later milestone; keep the placeholder handy.
        if (showModeActive) {
            if (showPlaceholder == nullptr) {
                showPlaceholder = std::make_unique<juce::Label>("showPlaceholder",
                                                                loc.tr("show.placeholder.body"));
                showPlaceholder->setJustificationType(juce::Justification::centred);
                showPlaceholder->setFont(theme::uiFont(15.0f));
                showPlaceholder->setColour(juce::Label::textColourId, theme::textFaint);
            }
            addAndMakeVisible(*showPlaceholder);
            showPlaceholder->setText(loc.tr("show.placeholder.body"), juce::dontSendNotification);
            showPlaceholder->toFront(false);
        } else if (showPlaceholder != nullptr) {
            removeChildComponent(showPlaceholder.get());
        }

        updateTexts();
        resized();
    }

    void refreshDeviceSummary() {
        const juce::String summary = controller.getEngine().getDeviceSummary();
        deviceButton.setText(summary.isNotEmpty() ? summary
                                                  : loc.tr("settings.followSystemDefault"));
    }

    void updateTexts() {
        dailyButton.setButtonText(loc.tr("mode.daily"));
        showButton.setButtonText(loc.tr("mode.show"));
        midiChip.setText("MIDI");
        if (showPlaceholder != nullptr)
            showPlaceholder->setText(loc.tr("show.placeholder.body"), juce::dontSendNotification);
        refreshDeviceSummary();
    }

    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        if (source == &loc)
            updateTexts();
        else
            refreshDeviceSummary();
    }

    DailyController& controller;
    Localization& loc;
    DailyModeView dailyView;

    LogoComponent logo;
    juce::Label appTitle;
    juce::Label versionLabel;
    juce::TextButton dailyButton;
    juce::TextButton showButton;
    PillButton deviceButton{"Output", false};
    PillButton midiChip{"MIDI", true};
    LockButton lockButton;
    std::unique_ptr<juce::Label> showPlaceholder;
    std::unique_ptr<SettingsDialog> settingsDialog;
    bool showModeActive = false;
};

MainWindow::MainWindow(DailyController& controller, Localization& localization)
    : juce::DocumentWindow("CastCue", theme::pageBg, juce::DocumentWindow::allButtons) {
    setUsingNativeTitleBar(true);
    setResizable(true, false);
    setResizeLimits(960, 600, 8192, 8192);
    content = std::make_unique<Content>(controller, localization);
    setContentNonOwned(content.get(), true);
    centreWithSize(1280, 780);
    setVisible(true);
}

void MainWindow::closeButtonPressed() {
    if (auto* app = juce::JUCEApplication::getInstance())
        app->systemRequestedQuit();
}

MainWindow::~MainWindow() = default;
} // namespace castcue
