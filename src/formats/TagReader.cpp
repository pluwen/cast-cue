// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "TagReader.h"

#include <taglib/audioproperties.h>
#include <taglib/fileref.h>
#include <taglib/tag.h>

namespace castcue {
namespace {
juce::String fromTagString(const TagLib::String& text) {
    return juce::String(juce::CharPointer_UTF8(text.toCString(true)));
}
} // namespace

TrackMetadata TagReader::read(const juce::File& file) {
    TrackMetadata metadata;
    metadata.title = file.getFileNameWithoutExtension();

    const TagLib::FileRef ref(file.getFullPathName().toRawUTF8(),
                              /* readAudioProperties */ true, TagLib::AudioProperties::Accurate);

    if (ref.isNull())
        return metadata;

    if (ref.tag() != nullptr) {
        const auto tagTitle = fromTagString(ref.tag()->title());
        if (tagTitle.isNotEmpty())
            metadata.title = tagTitle;
        metadata.artist = fromTagString(ref.tag()->artist());
    }

    if (ref.audioProperties() != nullptr)
        metadata.durationSeconds = ref.audioProperties()->lengthInSeconds();

    return metadata;
}
} // namespace castcue
