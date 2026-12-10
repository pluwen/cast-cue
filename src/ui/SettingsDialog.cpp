// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "SettingsDialog.h"

#include "AudioEngine.h"
#include "DailyController.h"

namespace castcue {
class SettingsDialog::Panel : public juce::Component, private juce::ChangeListener {
public:
    Panel(DailyController& controllerToUse, Localization& localizationToUse)
        : controller(controllerToUse), loc(localizationToUse),
          tabs(juce::TabbedButtonBar::TabsAtTop) {
        addAndMakeVisible(tabs);

        audioPage = std::make_unique<juce::Component>();
        generalPage = std::make_unique<juce::Component>();

        followDefaultButton.setClickingTogglesState(true);
        followDefaultButton.setToggleState(controller.getFollowSystemDefaultDevice(),
                                           juce::dontSendNotification);
        followDefaultButton.onClick = [this] {
            controller.setFollowSystemDefaultDevice(followDefaultButton.getToggleState());
            deviceSelector->setEnabled(!followDefaultButton.getToggleState());
        };
        audioPage->addAndMakeVisible(followDefaultButton);

        deviceSelector = std::make_unique<juce::AudioDeviceSelectorComponent>(
            controller.getEngine().getDeviceManager(),
            /* min inputs */ 0, /* max inputs */ 0,
            /* min outputs */ 2, /* max outputs */ 16,
            /* midi inputs */ false, /* midi outputs */ false,
            /* channels as stereo pairs */ true,
            /* hide advanced behind button */ false);
        deviceSelector->setItemHeight(28);
        deviceSelector->setEnabled(!followDefaultButton.getToggleState());
        audioPage->addAndMakeVisible(*deviceSelector);

        languageBox.onChange = [this] {
            const int id = languageBox.getSelectedId();
            if (id == 0)
                return;
            const juce::String tag = id == 1 ? "system" : (id == 2 ? "en" : "zh-CN");
            controller.getSettings().setValue("general/language", tag);
            loc.setLanguage(Localization::languageFromTag(tag));
        };
        generalPage->addAndMakeVisible(languageBox);

        resumeButton.setClickingTogglesState(true);
        resumeButton.setToggleState(
            controller.getSettings().getBoolValue("general/resumePosition", true),
            juce::dontSendNotification);
        resumeButton.onClick = [this] {
            controller.getSettings().setValue("general/resumePosition",
                                              resumeButton.getToggleState());
            controller.getSettings().saveIfNeeded();
        };
        generalPage->addAndMakeVisible(resumeButton);

        tabs.addTab(loc.tr("settings.page.audio"),
                    findColour(juce::ResizableWindow::backgroundColourId), audioPage.get(),
                    /* deletePageWhenRemoved */ false);
        tabs.addTab(loc.tr("settings.page.general"),
                    findColour(juce::ResizableWindow::backgroundColourId), generalPage.get(),
                    false);

        loc.addChangeListener(this);
        updateTexts();
    }

    ~Panel() override { loc.removeChangeListener(this); }

    void resized() override {
        tabs.setBounds(getLocalBounds());
        if (audioPage != nullptr) {
            auto area = audioPage->getLocalBounds().reduced(12);
            followDefaultButton.setBounds(area.removeFromTop(28));
            deviceSelector->setBounds(area);
        }
        if (generalPage != nullptr) {
            auto area = generalPage->getLocalBounds().reduced(12);
            languageBox.setBounds(area.removeFromTop(28).withWidth(260));
            area.removeFromTop(8);
            resumeButton.setBounds(area.removeFromTop(28));
        }
    }

    void updateTexts() {
        followDefaultButton.setButtonText(loc.tr("settings.followSystemDefault"));
        resumeButton.setButtonText(loc.tr("settings.resumePosition"));

        const int selected = languageBox.getSelectedId();
        languageBox.clear(juce::dontSendNotification);
        languageBox.addItem(loc.tr("settings.language.system"), 1);
        languageBox.addItem("English", 2);
        languageBox.addItem("简体中文", 3);
        const juce::String tag = controller.getSettings().getValue("general/language", "system");
        languageBox.setSelectedId(tag == "en" ? 2 : (tag == "zh-CN" ? 3 : 1),
                                  juce::dontSendNotification);
        if (selected != 0)
            languageBox.setSelectedId(selected, juce::dontSendNotification);

        tabs.setTabName(0, loc.tr("settings.page.audio"));
        tabs.setTabName(1, loc.tr("settings.page.general"));
    }

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        if (source == &loc)
            updateTexts();
    }

    DailyController& controller;
    Localization& loc;
    juce::TabbedComponent tabs;
    std::unique_ptr<juce::Component> audioPage;
    std::unique_ptr<juce::Component> generalPage;
    juce::ToggleButton followDefaultButton;
    std::unique_ptr<juce::AudioDeviceSelectorComponent> deviceSelector;
    juce::ComboBox languageBox;
    juce::ToggleButton resumeButton;
};

SettingsDialog::SettingsDialog(DailyController& controller, Localization& localization)
    : juce::DocumentWindow("CastCue",
                           juce::LookAndFeel::getDefaultLookAndFeel().findColour(
                               juce::ResizableWindow::backgroundColourId),
                           juce::DocumentWindow::closeButton) {
    setUsingNativeTitleBar(true);
    panel = std::make_unique<Panel>(controller, localization);
    setContentNonOwned(panel.get(), true);
    centreWithSize(680, 480);
    setVisible(true);
}

SettingsDialog::~SettingsDialog() = default;

void SettingsDialog::closeButtonPressed() {
    setVisible(false);
}
} // namespace castcue
