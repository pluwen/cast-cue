// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#pragma once

#include "Localization.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
class DailyController;

/** The everyday playlist list. Draws the columns itself (index, title,
    artist, duration), supports multi-select, delete-key removal, double-click
    to play and drag-and-drop reordering. */
// ListBoxModel is listed before ListBox on purpose: the ListBox constructor
// stores the model pointer, so the model base must already be constructed.
class PlaylistTable : public juce::ListBoxModel,
                      public juce::DragAndDropTarget,
                      public juce::ListBox,
                      private juce::ChangeListener {
public:
    PlaylistTable(DailyController& controller, Localization& localization);
    ~PlaylistTable() override;

    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int width, int height,
                          bool rowIsSelected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    void deleteKeyPressed(int lastRowSelected) override;

    // drag-and-drop reordering
    void mouseDrag(const juce::MouseEvent&) override;
    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&) override;
    void itemDropped(const juce::DragAndDropTarget::SourceDetails&) override;

    void updateTexts();

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void refresh();

    DailyController& controller;
    Localization& loc;
    bool dragging = false;
};
} // namespace castcue
