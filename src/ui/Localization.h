// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>

namespace castcue {
/** User-visible strings live in JSON language resources (resources/i18n),
    embedded into the binary. Every interface string goes through tr().
    Broadcasts a change when the language switches so views can retranslate. */
class Localization : public juce::ChangeBroadcaster {
public:
    enum class Language { system, english, chinese };

    Localization();

    void setLanguage(Language language);
    Language getLanguage() const { return language; }

    /** Translation for a key. Falls back to English, then to the key itself. */
    juce::String tr(const juce::String& key) const;

    /** "en" or "zh-CN" after resolving the system setting. */
    juce::String effectiveLanguageCode() const;

    static Language languageFromTag(const juce::String& tag); // "" / "system" / "en" / "zh-CN"

private:
    static std::map<juce::String, juce::String> parseTable(const char* data, int size);

    Language language = Language::system;
    std::map<juce::String, juce::String> english;
    std::map<juce::String, juce::String> chinese;
};
} // namespace castcue
