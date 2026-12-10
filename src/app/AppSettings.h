// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_data_structures/juce_data_structures.h>

namespace castcue {
/** Application settings stored in the system app-data directory
    (Windows: %APPDATA%\CastCue, macOS: ~/Library/Application Support/CastCue). */
class AppSettings {
public:
    AppSettings();

    juce::PropertiesFile& file() noexcept { return *appProperties.getUserSettings(); }
    void save() { appProperties.saveIfNeeded(); }

private:
    juce::ApplicationProperties appProperties;
};
} // namespace castcue
