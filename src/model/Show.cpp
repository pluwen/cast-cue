// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "Show.h"

namespace castcue {
namespace {
constexpr double maxFadeSeconds = 60.0;

double clampedFade(double seconds) {
    return std::max(0.0, std::min(maxFadeSeconds, seconds));
}
} // namespace

juce::String toString(CueType type) {
    switch (type) {
    case CueType::audio:
        return "audio";
    }
    return "audio";
}

CueType cueTypeFromString(const juce::String& text) {
    if (text == "audio")
        return CueType::audio;
    return CueType::audio;
}

// ---------------------------------------------------------------------------
// Undoable actions. Each captures the information needed to apply and revert
// one user edit; Show performs them through its non-undoing primitives.
// ---------------------------------------------------------------------------

struct Show::AddCueAction : juce::UndoableAction {
    AddCueAction(Show& owner, int insertIndex, Cue inserted)
        : show(owner), index(insertIndex), cue(std::move(inserted)) {}

    bool perform() override {
        show.insertCue(index, cue);
        return true;
    }

    bool undo() override {
        show.removeCueAt(index);
        return true;
    }

    Show& show;
    int index;
    Cue cue;
};

struct Show::RemoveCuesAction : juce::UndoableAction {
    RemoveCuesAction(Show& owner, std::vector<int> originalIndices, std::vector<Cue> removedCues)
        : show(owner), indices(std::move(originalIndices)), cues(std::move(removedCues)) {}

    bool perform() override {
        // Remove highest index first so the remaining indices stay valid.
        for (auto it = indices.rbegin(); it != indices.rend(); ++it)
            show.removeCueAt(*it);
        return true;
    }

    bool undo() override {
        // Re-insert lowest index first; each insertion shifts later ones back
        // into their original slots.
        for (size_t i = 0; i < indices.size(); ++i)
            show.insertCue(indices[i], cues[i]);
        return true;
    }

    Show& show;
    std::vector<int> indices;
    std::vector<Cue> cues;
};

struct Show::MoveCueAction : juce::UndoableAction {
    MoveCueAction(Show& owner, int sourceIndex, int targetIndex)
        : show(owner), from(sourceIndex), to(targetIndex) {}

    bool perform() override {
        show.applyMove(from, to);
        return true;
    }

    bool undo() override {
        show.applyMove(to, from);
        return true;
    }

    Show& show;
    int from;
    int to;
};

struct Show::ReplaceCueAction : juce::UndoableAction {
    ReplaceCueAction(Show& owner, juce::String cueId, Cue previous, Cue updated)
        : show(owner), id(std::move(cueId)), oldCue(std::move(previous)),
          newCue(std::move(updated)) {}

    bool perform() override {
        show.replaceCue(id, newCue);
        return true;
    }

    bool undo() override {
        show.replaceCue(id, oldCue);
        return true;
    }

    Show& show;
    juce::String id;
    Cue oldCue;
    Cue newCue;
};

// ---------------------------------------------------------------------------
// Mutators
// ---------------------------------------------------------------------------

juce::String Show::addCue(Cue cue, juce::UndoManager* undo) {
    const int insertIndex = size();
    if (undo != nullptr) {
        undo->beginNewTransaction();
        undo->perform(new AddCueAction(*this, insertIndex, cue), "Add cue");
    } else {
        insertCue(insertIndex, cue);
    }
    return cue.id.toString();
}

void Show::removeCues(const std::vector<int>& sortedIndices, juce::UndoManager* undo) {
    std::vector<int> valid;
    std::vector<Cue> removed;
    for (int index : sortedIndices) {
        if (index < 0 || index >= size())
            continue;
        // Skip duplicates so undo re-inserts each cue exactly once.
        if (!valid.empty() && valid.back() == index)
            continue;
        valid.push_back(index);
        removed.push_back(cueAt(index));
    }
    if (valid.empty())
        return;

    if (undo != nullptr) {
        undo->beginNewTransaction();
        undo->perform(new RemoveCuesAction(*this, valid, removed), "Remove cues");
    } else {
        for (auto it = valid.rbegin(); it != valid.rend(); ++it)
            removeCueAt(*it);
    }
}

void Show::moveCue(int fromIndex, int toIndex, juce::UndoManager* undo) {
    if (fromIndex < 0 || fromIndex >= size())
        return;
    if (toIndex < 0 || toIndex >= size())
        return;
    if (fromIndex == toIndex)
        return;

    if (undo != nullptr) {
        undo->beginNewTransaction();
        undo->perform(new MoveCueAction(*this, fromIndex, toIndex), "Move cue");
    } else {
        applyMove(fromIndex, toIndex);
    }
}

void Show::setCueName(const juce::String& id, const juce::String& name, juce::UndoManager* undo) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    if (cueAt(index).name == name)
        return;
    applyPropertyEdit(id, [&](Cue& cue) { cue.name = name; }, undo, "Rename cue");
}

void Show::setCueFile(const juce::String& id, const juce::File& file, juce::UndoManager* undo) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    if (cueAt(index).file == file)
        return;
    applyPropertyEdit(
        id,
        [&](Cue& cue) {
            cue.file = file;
            // A new file invalidates the previous scan result.
            cue.durationSeconds = 0.0;
            cue.playable = true;
            cue.errorReason = {};
        },
        undo, "Change cue file");
}

void Show::setCueVolumeDb(const juce::String& id, double volumeDb, juce::UndoManager* undo) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    // Exact equality is intentional: the no-op check must skip only truly
    // identical values, a tiny drag delta is a real change.
    if (juce::exactlyEqual(cueAt(index).volumeDb, volumeDb))
        return;
    applyPropertyEdit(id, [&](Cue& cue) { cue.volumeDb = volumeDb; }, undo, "Set cue volume");
}

void Show::setCueFades(const juce::String& id, double fadeInSeconds, double fadeOutSeconds,
                       juce::UndoManager* undo) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    const double fadeIn = clampedFade(fadeInSeconds);
    const double fadeOut = clampedFade(fadeOutSeconds);
    if (juce::exactlyEqual(cueAt(index).fadeInSeconds, fadeIn) &&
        juce::exactlyEqual(cueAt(index).fadeOutSeconds, fadeOut))
        return;
    applyPropertyEdit(
        id,
        [&](Cue& cue) {
            cue.fadeInSeconds = fadeIn;
            cue.fadeOutSeconds = fadeOut;
        },
        undo, "Set cue fades");
}

void Show::setCuePlaybackState(const juce::String& id, double durationSeconds, bool playable,
                               const juce::String& errorReason) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    Cue updated = cueAt(index);
    updated.durationSeconds = durationSeconds;
    updated.playable = playable;
    updated.errorReason = errorReason;
    replaceCue(id, updated);
}

void Show::applyPropertyEdit(const juce::String& id, const std::function<void(Cue&)>& mutate,
                             juce::UndoManager* undo, const juce::String& transactionName) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    const Cue oldCue = cueAt(index);
    Cue newCue = oldCue;
    mutate(newCue);
    if (undo != nullptr) {
        undo->beginNewTransaction();
        undo->perform(new ReplaceCueAction(*this, id, oldCue, newCue), transactionName);
    } else {
        replaceCue(id, newCue);
    }
}

// ---------------------------------------------------------------------------
// Queries
// ---------------------------------------------------------------------------

const Cue& Show::cueAt(int index) const {
    return cues[(size_t)index];
}

const Cue* Show::cueById(const juce::String& id) const {
    const int index = indexOf(id);
    return index < 0 ? nullptr : &cues[(size_t)index];
}

int Show::indexOf(const juce::String& id) const {
    for (int i = 0; i < size(); ++i) {
        if (cueAt(i).id.toString() == id)
            return i;
    }
    return -1;
}

void Show::setStandbyIndex(int index) {
    if (index < -1 || index >= size())
        index = -1;
    standbyIndex = index;
}

int Show::nextIndex() const {
    if (standbyIndex < 0)
        return size() > 0 ? 0 : -1;
    const int next = standbyIndex + 1;
    return next < size() ? next : -1;
}

// ---------------------------------------------------------------------------
// Serialisation
// ---------------------------------------------------------------------------

juce::var Show::toJson() const {
    auto* root = new juce::DynamicObject();
    root->setProperty("formatVersion", showFormatVersion);
    root->setProperty("standbyId",
                      standbyIndex >= 0 ? cueAt(standbyIndex).id.toString() : juce::String());

    juce::Array<juce::var> cueArray;
    for (const auto& cue : cues) {
        auto* object = new juce::DynamicObject();
        object->setProperty("id", cue.id.toString());
        object->setProperty("type", toString(cue.type));
        object->setProperty("name", cue.name);
        object->setProperty("path", cue.file.getFullPathName());
        object->setProperty("volumeDb", cue.volumeDb);
        object->setProperty("fadeIn", cue.fadeInSeconds);
        object->setProperty("fadeOut", cue.fadeOutSeconds);
        object->setProperty("duration", cue.durationSeconds);
        object->setProperty("playable", cue.playable);
        object->setProperty("error", cue.errorReason);
        cueArray.add(juce::var(object));
    }
    root->setProperty("cues", cueArray);
    return juce::var(root);
}

Show Show::fromJson(const juce::var& json, bool* ok) {
    Show show;
    if (ok != nullptr)
        *ok = false;

    auto* object = json.getDynamicObject();
    if (object == nullptr)
        return show;

    const int version = object->getProperty("formatVersion");
    if (version != showFormatVersion)
        return show;

    const juce::Array<juce::var>* cueArray = object->getProperty("cues").getArray();
    if (cueArray == nullptr) {
        if (ok != nullptr)
            *ok = false;
        return show;
    }

    for (const auto& entry : *cueArray) {
        auto* cueObject = entry.getDynamicObject();
        if (cueObject == nullptr)
            continue;

        Cue cue;
        cue.id = juce::Uuid(cueObject->getProperty("id").toString());
        cue.type = cueTypeFromString(cueObject->getProperty("type").toString());
        cue.name = cueObject->getProperty("name").toString();
        cue.file = juce::File(cueObject->getProperty("path").toString());
        cue.volumeDb = (double)cueObject->getProperty("volumeDb");
        cue.fadeInSeconds = clampedFade((double)cueObject->getProperty("fadeIn"));
        cue.fadeOutSeconds = clampedFade((double)cueObject->getProperty("fadeOut"));
        cue.durationSeconds = (double)cueObject->getProperty("duration");
        cue.playable = (bool)cueObject->getProperty("playable");
        cue.errorReason = cueObject->getProperty("error").toString();
        show.insertCue(show.size(), cue);
    }

    const juce::String standbyId = object->getProperty("standbyId").toString();
    show.setStandbyIndex(standbyId.isNotEmpty() ? show.indexOf(standbyId) : -1);

    if (ok != nullptr)
        *ok = true;
    return show;
}

// ---------------------------------------------------------------------------
// Private primitives
// ---------------------------------------------------------------------------

void Show::insertCue(int index, const Cue& cue) {
    cues.insert(cues.begin() + index, cue);
    // The standby pointer stays on its cue, so shift when the insertion lands
    // at or before it.
    if (standbyIndex >= index)
        ++standbyIndex;
}

void Show::removeCueAt(int index) {
    adjustStandbyAfterRemoval(index);
    cues.erase(cues.begin() + index);
}

void Show::replaceCue(const juce::String& id, const Cue& replacement) {
    const int index = indexOf(id);
    if (index < 0)
        return;
    cues[(size_t)index] = replacement;
}

void Show::applyMove(int fromIndex, int toIndex) {
    Cue cue = cues[(size_t)fromIndex];
    cues.erase(cues.begin() + fromIndex);
    cues.insert(cues.begin() + toIndex, cue);

    if (standbyIndex == fromIndex) {
        standbyIndex = toIndex;
    } else {
        // Same shift rules as an out-of-band remove followed by an insert.
        adjustStandbyAfterRemoval(fromIndex);
        if (standbyIndex >= toIndex)
            ++standbyIndex;
    }
}

void Show::adjustStandbyAfterRemoval(int removedIndex) {
    if (standbyIndex == removedIndex)
        standbyIndex = -1;
    else if (standbyIndex > removedIndex)
        --standbyIndex;
}
} // namespace castcue
