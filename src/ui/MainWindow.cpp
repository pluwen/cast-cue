// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "MainWindow.h"

#include "AudioEngine.h"
#include "BinaryData.h"
#include "DailyController.h"
#include "IconButton.h"
#include "OutputVolumeStrip.h"
#include "SettingsDialog.h"
#include "ShortcutController.h"
#include "ShowController.h"
#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
namespace {
/** Small brand mark: the app icon artwork (see resources/icons). */
class LogoComponent : public juce::Component {
public:
    void paint(juce::Graphics& g) override {
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImageWithin(logoImage, 0, 0, getWidth(), getHeight(),
                          juce::RectanglePlacement::centred, false);
    }

private:
    juce::Image logoImage =
        juce::ImageCache::getFromMemory(BinaryData::CastCue_png, BinaryData::CastCue_pngSize);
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
} // namespace

class MainWindow::Content : public juce::Component,
                            public juce::DragAndDropContainer,
                            private juce::ChangeListener {
public:
    Content(DailyController& dailyControllerToUse, ShowController& showControllerToUse,
            Localization& localizationToUse)
        : dailyController(dailyControllerToUse), showController(showControllerToUse),
          loc(localizationToUse), showView(showControllerToUse, localizationToUse) {
        addAndMakeVisible(logo);
        addAndMakeVisible(appTitle);
        addAndMakeVisible(deviceButton);
        addAndMakeVisible(midiChip);
        addAndMakeVisible(lockButton);
        addAndMakeVisible(unlockButton);
        unlockButton.setVisible(false);
        addAndMakeVisible(muteButton);
        addAndMakeVisible(volumeStrip);
        addAndMakeVisible(volumeSlider);
        addAndMakeVisible(showView);

        volumeSlider.setRange(0.0, 1.0, 0.01);
        volumeSlider.setValue(dailyController.getVolume(), juce::dontSendNotification);
        volumeSlider.setDoubleClickReturnValue(true, 0.8);
        volumeSlider.onValueChange = [this] {
            dailyController.setVolume((float)volumeSlider.getValue());
        };

        lockButton.onClick = [this] { setLocked(true); };
        unlockButton.onClick = [this] { setLocked(false); };
        muteButton.onClick = [this] { dailyController.toggleMute(); };

        // Key events bubble up from the focused child to here, so the show
        // shortcuts also fire while the cue table owns focus.
        setWantsKeyboardFocus(true);

        deviceButton.onClick = [this] {
            if (settingsDialog == nullptr)
                settingsDialog = std::make_unique<SettingsDialog>(dailyController, loc);
            else
                settingsDialog->setVisible(true);
            settingsDialog->toFront(true);
        };

        appTitle.setFont(theme::uiFont(15.0f, true));
        appTitle.setColour(juce::Label::textColourId, theme::text);

        loc.addChangeListener(this);
        dailyController.transportChanged.addChangeListener(this);
        showController.fileChanged.addChangeListener(this);
        updateTexts();
        refreshDeviceSummary();
        refreshWindowTitle();
    }

    ~Content() override {
        loc.removeChangeListener(this);
        dailyController.transportChanged.removeChangeListener(this);
        showController.fileChanged.removeChangeListener(this);
    }

    void paint(juce::Graphics& g) override { g.fillAll(theme::pageBg); }

    void resized() override {
        auto area = getLocalBounds();

        // Header: surface strip with the brand, mode switch, device chips.
        auto header = area.removeFromTop(52);
        {
            auto strip = header.reduced(20, 0);
            logo.setBounds(strip.removeFromLeft(32).removeFromTop(32).translated(0, 8));
            strip.removeFromLeft(10);
            appTitle.setBounds(strip.removeFromLeft(76).removeFromTop(52));
            strip.removeFromLeft(10);

            lockButton.setBounds(strip.removeFromRight(36).removeFromTop(36).translated(0, 8));
            unlockButton.setBounds(lockButton.getBounds());
            strip.removeFromRight(6);
            muteButton.setBounds(strip.removeFromRight(36).removeFromTop(36).translated(0, 8));
            strip.removeFromRight(6);
            volumeStrip.setBounds(strip.removeFromRight(44));
            strip.removeFromRight(6);
            volumeSlider.setBounds(strip.removeFromRight(22).removeFromTop(44).translated(0, 2));
            strip.removeFromRight(8);
            midiChip.setBounds(strip.removeFromRight(92).removeFromTop(32).translated(0, 10));
            strip.removeFromRight(8);
            deviceButton.setBounds(strip.removeFromRight(230).removeFromTop(32).translated(0, 10));
        }

        showView.setBounds(area);
    }

private:
    /** Show-mode shortcuts: Space = GO, Escape = stop, 1-9 = arm cue, P =
        panic. Disabled while locked or while a modal dialog is up, so text
        editors and native panels keep their keystrokes. */
    bool keyPressed(const juce::KeyPress& key) override {
        if (locked || juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0)
            return false;
        const bool modifierDown = key.getModifiers().isAnyModifierKeyDown();
        const ResolvedShortcut shortcut =
            ShortcutController::resolve(key.getKeyCode(), modifierDown);
        switch (shortcut.command) {
        case ShowCommand::go:
            showController.go();
            return true;
        case ShowCommand::stop:
            showController.stop();
            return true;
        case ShowCommand::panic:
            showController.panic();
            return true;
        case ShowCommand::standby:
            showController.setStandby(shortcut.standbyIndex);
            return true;
        case ShowCommand::none:
            return false;
        }
        return false;
    }

    void refreshDeviceSummary() {
        const juce::String summary = dailyController.getEngine().getDeviceSummary();
        deviceButton.setText(summary.isNotEmpty() ? summary
                                                  : loc.tr("settings.followSystemDefault"));
    }

    void updateTexts() {
        midiChip.setText("MIDI");
        lockButton.setDescription(loc.tr("ui.lock"));
        unlockButton.setDescription(loc.tr("ui.unlock"));
        muteButton.setDescription(loc.tr("transport.mute"));
        showView.updateTexts();
        refreshDeviceSummary();
        refreshMute();
    }

    void setLocked(bool lockedToUse) {
        locked = lockedToUse;
        lockButton.setVisible(!locked);
        unlockButton.setVisible(locked);
        deviceButton.setEnabled(!locked);
        volumeSlider.setEnabled(!locked);
        muteButton.setEnabled(!locked);
        showView.setEnabled(!locked);
    }

    void refreshMute() {
        muteButton.setToggleState(dailyController.isMuted(), juce::dontSendNotification);
    }

    void refreshWindowTitle() {
        juce::String title = "CastCue";
        if (showController.getShowFile().existsAsFile()) {
            title += " \u2014 " + showController.getShowFile().getFileName();
            if (showController.isDirty())
                title += " \u2022";
        }
        if (auto* window = findParentComponentOfClass<MainWindow>())
            window->setName(title);
    }

    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        if (source == &loc)
            updateTexts();
        else if (source == &showController.fileChanged)
            refreshWindowTitle();
        else {
            refreshDeviceSummary();
            refreshMute();
        }
    }

    DailyController& dailyController;
    ShowController& showController;
    Localization& loc;
    ShowModeView showView;

    LogoComponent logo;
    juce::Label appTitle;
    PillButton deviceButton{"Output", false};
    PillButton midiChip{"MIDI", true};
    IconButton lockButton{BinaryData::lock_svg, BinaryData::lock_svgSize};
    IconButton unlockButton{BinaryData::lockopen_svg, BinaryData::lockopen_svgSize};
    IconButton muteButton{BinaryData::volumemute01_svg, BinaryData::volumemute01_svgSize};
    OutputVolumeStrip volumeStrip{showController.getEngine().getShowPlayer().getMeter(),
                                  [this] { return dailyController.isMuted(); }};
    juce::Slider volumeSlider{juce::Slider::LinearVertical, juce::Slider::NoTextBox};
    std::unique_ptr<SettingsDialog> settingsDialog;
    bool locked = false;
};

MainWindow::MainWindow(DailyController& dailyController, ShowController& showController,
                       Localization& localization)
    : juce::DocumentWindow("CastCue", theme::pageBg, juce::DocumentWindow::allButtons) {
    setUsingNativeTitleBar(true);
    setResizable(true, false);
    setResizeLimits(800, 600, 8192, 8192);
    content = std::make_unique<Content>(dailyController, showController, localization);
    setContentNonOwned(content.get(), true);
    centreWithSize(800, 600);
    setVisible(true);
}

void MainWindow::closeButtonPressed() {
    if (auto* app = juce::JUCEApplication::getInstance())
        app->systemRequestedQuit();
}

MainWindow::~MainWindow() = default;
} // namespace castcue
