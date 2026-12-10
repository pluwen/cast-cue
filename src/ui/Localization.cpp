// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "Localization.h"

#include <CastCueBinaryData.h>

namespace castcue {
namespace {
bool systemPrefersChinese() {
    return juce::SystemStats::getUserLanguage().startsWith("zh");
}
} // namespace

Localization::Localization() {
    english = parseTable(castcue::en_json, castcue::en_jsonSize);
    chinese = parseTable(castcue::zh_CN_json, castcue::zh_CN_jsonSize);
}

std::map<juce::String, juce::String> Localization::parseTable(const char* data, int size) {
    std::map<juce::String, juce::String> table;
    const juce::var parsed = juce::JSON::parse(juce::String::createStringFromData(data, size));
    if (auto* object = parsed.getDynamicObject()) {
        const auto& properties = object->getProperties();
        for (int i = 0; i < properties.size(); ++i)
            table[properties.getName(i).toString()] = properties.getValueAt(i).toString();
    }
    return table;
}

void Localization::setLanguage(Language newLanguage) {
    if (language == newLanguage)
        return;
    language = newLanguage;
    sendChangeMessage();
}

juce::String Localization::effectiveLanguageCode() const {
    const bool chineseActive =
        language == Language::chinese || (language == Language::system && systemPrefersChinese());
    return chineseActive ? "zh-CN" : "en";
}

juce::String Localization::tr(const juce::String& key) const {
    const bool chineseActive =
        language == Language::chinese || (language == Language::system && systemPrefersChinese());

    if (chineseActive) {
        const auto it = chinese.find(key);
        if (it != chinese.end())
            return it->second;
    }

    const auto it = english.find(key);
    if (it != english.end())
        return it->second;

    return key;
}

Localization::Language Localization::languageFromTag(const juce::String& tag) {
    if (tag == "en")
        return Language::english;
    if (tag == "zh-CN")
        return Language::chinese;
    return Language::system;
}
} // namespace castcue
