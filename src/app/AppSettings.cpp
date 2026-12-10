// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "AppSettings.h"

namespace castcue {
AppSettings::AppSettings() {
    juce::PropertiesFile::Options options;
    options.applicationName = "CastCue";
    options.folderName = "CastCue";
    options.filenameSuffix = "settings";
    options.osxLibrarySubFolder = "Application Support";
    options.storageFormat = juce::PropertiesFile::storeAsXML;

    appProperties.setStorageParameters(options);
}
} // namespace castcue
