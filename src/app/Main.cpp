// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "AppSettings.h"
#include "MainWindow.h"

#include "AudioEngine.h"
#include "CastCueLookAndFeel.h"
#include "DailyController.h"
#include "FormatRegistry.h"
#include "Localization.h"
#include "ShowController.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace {
class CastCueApplication : public juce::JUCEApplication {
public:
    const juce::String getApplicationName() override { return "CastCue"; }
    const juce::String getApplicationVersion() override { return CASTCUE_VERSION; }
    bool moreThanOneInstanceAllowed() override { return false; }

    void initialise(const juce::String&) override {
        appSettings = std::make_unique<castcue::AppSettings>();
        auto& settings = appSettings->file();

        localization = std::make_unique<castcue::Localization>();
        localization->setLanguage(castcue::Localization::languageFromTag(
            settings.getValue("general/language", "system")));

        castcue::FormatRegistry::registerAll(formatManager);

        engine = std::make_unique<castcue::AudioEngine>();
        castcue::AudioEngine::OutputConfig outputConfig;
        outputConfig.followSystemDefault = settings.getBoolValue("audio/followSystemDefault", true);
        outputConfig.deviceStateXml = settings.getValue("audio/deviceState", {});
        engine->start(outputConfig);

        controller = std::make_unique<castcue::DailyController>(*engine, formatManager, settings);
        controller->restoreState();

        showController = std::make_unique<castcue::ShowController>(*engine, formatManager);

        mainWindow =
            std::make_unique<castcue::MainWindow>(*controller, *showController, *localization);
    }

    void shutdown() override {
        mainWindow = nullptr;
        showController = nullptr;
        controller = nullptr; // saves the playlist
        engine->shutdown();
        engine = nullptr;
        if (appSettings != nullptr)
            appSettings->save();
        appSettings = nullptr;
    }

    void systemRequestedQuit() override { quit(); }

private:
    castcue::CastCueLookAndFeel lookAndFeel;
    std::unique_ptr<castcue::AppSettings> appSettings;
    std::unique_ptr<castcue::Localization> localization;
    juce::AudioFormatManager formatManager;
    std::unique_ptr<castcue::AudioEngine> engine;
    std::unique_ptr<castcue::DailyController> controller;
    std::unique_ptr<castcue::ShowController> showController;
    std::unique_ptr<castcue::MainWindow> mainWindow;
};
} // namespace

START_JUCE_APPLICATION(CastCueApplication)
