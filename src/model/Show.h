// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include <juce_data_structures/juce_data_structures.h>

#include <functional>
#include <string>
#include <vector>

namespace castcue {

enum class CueType { audio };

juce::String toString(CueType type);
CueType cueTypeFromString(const juce::String& text);

/** One show cue. Pure data; behaviour lives in the audio and control layers. */
struct Cue {
    juce::Uuid id;
    CueType type = CueType::audio;
    juce::String name; // user-facing label; may be empty (UI falls back to the file name)
    juce::File file;
    double volumeDb = 0.0;
    double fadeInSeconds = 0.0;
    double fadeOutSeconds = 0.0;
    double durationSeconds = 0.0;
    bool playable = true; // false: missing, unsupported or damaged; listed in red
    juce::String errorReason;
};

/** The show-mode cue list. Pure data + ordering logic; no audio code.
    Structural and property edits accept a juce::UndoManager and record a
    matching UndoableAction, so undo/redo round-trips the exact change. */
class Show {
public:
    static constexpr int showFormatVersion = 1;

    /** Appends a cue and returns its id. */
    juce::String addCue(Cue cue, juce::UndoManager* undo = nullptr);
    /** Removes the cues at the given indices; indices must be sorted ascending
        and unique, as produced by multi-select views. */
    void removeCues(const std::vector<int>& sortedIndices, juce::UndoManager* undo = nullptr);
    void moveCue(int fromIndex, int toIndex, juce::UndoManager* undo = nullptr);

    void setCueName(const juce::String& id, const juce::String& name,
                    juce::UndoManager* undo = nullptr);
    void setCueFile(const juce::String& id, const juce::File& file,
                    juce::UndoManager* undo = nullptr);
    void setCueVolumeDb(const juce::String& id, double volumeDb, juce::UndoManager* undo = nullptr);
    void setCueFades(const juce::String& id, double fadeInSeconds, double fadeOutSeconds,
                     juce::UndoManager* undo = nullptr);
    /** Refreshes scan results (duration, playability, error text). Deliberately
        not undoable: it reflects the state of the file on disk, not a user edit. */
    void setCuePlaybackState(const juce::String& id, double durationSeconds, bool playable,
                             const juce::String& errorReason);

    int size() const { return (int)cues.size(); }
    bool isEmpty() const { return cues.empty(); }
    const Cue& cueAt(int index) const;
    /** Returns nullptr when no cue carries the id. */
    const Cue* cueById(const juce::String& id) const;
    int indexOf(const juce::String& id) const;

    /** The cue a GO would fire next; -1 when nothing is standing by. */
    int getStandbyIndex() const { return standbyIndex; }
    void setStandbyIndex(int index);
    /** Index right after the standby cue, or -1 when the show has run out. */
    int nextIndex() const;

    juce::var toJson() const;
    static Show fromJson(const juce::var& json, bool* ok = nullptr);

private:
    // Non-undoing primitives, only touched by actions and non-undoable mutators.
    void insertCue(int index, const Cue& cue);
    void removeCueAt(int index);
    void replaceCue(const juce::String& id, const Cue& replacement);
    void applyMove(int fromIndex, int toIndex);
    void adjustStandbyAfterRemoval(int removedIndex);

    struct AddCueAction;
    struct RemoveCuesAction;
    struct MoveCueAction;
    struct ReplaceCueAction;

    /** Shared path for property edits: snapshot, mutate a copy, record a
        ReplaceCueAction when the value actually changed. */
    void applyPropertyEdit(const juce::String& id, const std::function<void(Cue&)>& mutate,
                           juce::UndoManager* undo, const juce::String& transactionName);

    std::vector<Cue> cues;
    int standbyIndex = -1;
};
} // namespace castcue
