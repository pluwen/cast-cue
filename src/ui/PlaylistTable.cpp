// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "PlaylistTable.h"

#include "DailyController.h"
#include "Theme.h"

namespace castcue {
namespace {
constexpr int playlistRowHeight = 44;
constexpr float badgeWidth = 32.0f;
constexpr int artistWidth = 150;
constexpr int durationWidth = 76;

juce::String formatDuration(double seconds) {
    if (seconds <= 0.0)
        return "--:--";
    const int total = (int)std::lround(seconds);
    return juce::String::formatted("%d:%02d", total / 60, total % 60);
}
} // namespace

PlaylistTable::PlaylistTable(DailyController& controllerToUse, Localization& localizationToUse)
    : juce::ListBox(juce::String(), nullptr), controller(controllerToUse), loc(localizationToUse) {
    // Safe here: the ListBoxModel base is fully constructed by now.
    setModel(this);
    setRowHeight(playlistRowHeight);
    setMultipleSelectionEnabled(true);
    setClickingTogglesRowSelection(false);

    controller.playlistChanged.addChangeListener(this);
    controller.transportChanged.addChangeListener(this);
    loc.addChangeListener(this);
}

PlaylistTable::~PlaylistTable() {
    // The ListBox outlives its model (= this object's base), so detach first.
    setModel(nullptr);

    controller.playlistChanged.removeChangeListener(this);
    controller.transportChanged.removeChangeListener(this);
    loc.removeChangeListener(this);
}

int PlaylistTable::getNumRows() {
    return controller.getPlaylist().size();
}

void PlaylistTable::paintListBoxItem(int row, juce::Graphics& g, int width, int height,
                                     bool rowIsSelected) {
    if (!juce::isPositiveAndBelow(row, controller.getPlaylist().size()))
        return;

    const auto& track = controller.getPlaylist().trackAt(row);
    const int currentIndex = controller.getCurrentTrackIndex();
    const bool isCurrentRow = row == currentIndex && controller.isPlaying();

    // Row background: playing = amber tint, selection = blue tint.
    if (isCurrentRow)
        g.fillAll(theme::accentTint);
    else if (rowIsSelected)
        g.fillAll(theme::infoTint);
    else
        g.fillAll(findColour(juce::ListBox::backgroundColourId));

    g.setColour(theme::divider);
    g.drawRect(0.0f, (float)height - 0.5f, (float)width, 0.5f, 0.5f);

    const float pad = 12.0f;

    // Number badge.
    auto badge = juce::Rectangle<float>(pad, (float)height * 0.5f - 13.0f, badgeWidth, 26.0f);
    auto badgeEdge = theme::badgeBorder;
    auto badgeText = theme::textMuted;
    if (isCurrentRow) {
        badgeEdge = theme::accentBorder;
        badgeText = theme::accent;
    } else if (rowIsSelected) {
        badgeEdge = theme::infoBorder;
        badgeText = theme::info;
    }
    g.setColour(badgeEdge.withAlpha(0.6f));
    g.fillRoundedRectangle(badge, 6.0f);
    g.setColour(badgeEdge);
    g.drawRoundedRectangle(badge, 6.0f, 1.0f);
    g.setFont(theme::monoFont(12.0f));
    g.setColour(badgeText);
    g.drawText(juce::String(row + 1), badge, juce::Justification::centred);

    const float titleX = pad + badgeWidth + 12.0f;
    const float artistX = (float)width - (float)durationWidth - (float)artistWidth - pad;
    const float durationX = (float)width - (float)durationWidth - pad;

    // Title (with the error reason for undecodable files).
    g.setFont(theme::uiFont(14.0f, isCurrentRow));
    if (track.playable) {
        g.setColour(theme::text);
        g.drawText(track.title, (int)titleX, 0, (int)(artistX - titleX - 14.0f), height,
                   juce::Justification::centredLeft);
    } else {
        g.setColour(theme::danger);
        juce::String reason = loc.tr("error." + track.errorReason);
        if (reason.isEmpty())
            reason = track.errorReason;
        g.drawText(track.title + "  (" + reason + ")", (int)titleX, 0,
                   (int)(artistX - titleX - 14.0f), height, juce::Justification::centredLeft);
    }

    // Artist and duration.
    g.setColour(theme::textMuted);
    g.drawText(track.artist, (int)artistX, 0, (int)(artistWidth - 12.0f), height,
               juce::Justification::centredLeft);

    g.setFont(theme::monoFont(13.0f));
    g.setColour(theme::textMuted);
    g.drawText(formatDuration(track.durationSeconds), (int)durationX, 0, (int)durationWidth, height,
               juce::Justification::centredRight);

    // Playing row: thin progress strip along the bottom edge.
    if (isCurrentRow) {
        const double duration = controller.getDurationSeconds();
        const double position = controller.getPositionSeconds();
        const float progress =
            duration > 0.0 ? (float)juce::jlimit(0.0, 1.0, position / duration) : 0.0f;

        auto trackRect =
            juce::Rectangle<float>(pad, (float)height - 5.0f, width - pad * 2.0f, 3.0f);
        g.setColour(theme::barTrack);
        g.fillRoundedRectangle(trackRect, 1.5f);
        if (progress > 0.0f) {
            g.setColour(theme::accent);
            g.fillRoundedRectangle(trackRect.withWidth(trackRect.getWidth() * progress), 1.5f);
        }
    }
}

void PlaylistTable::listBoxItemDoubleClicked(int row, const juce::MouseEvent&) {
    if (row >= 0)
        controller.playTrack(row);
}

void PlaylistTable::deleteKeyPressed(int) {
    juce::Array<int> selected;
    for (int i = 0; i < getNumSelectedRows(); ++i)
        selected.add(getSelectedRow(i));
    if (!selected.isEmpty())
        controller.removeTracks(selected);
}

void PlaylistTable::mouseDrag(const juce::MouseEvent& event) {
    if (dragging || event.getDistanceFromDragStart() < 6) {
        juce::ListBox::mouseDrag(event);
        return;
    }

    const int row = getRowContainingPosition(event.getMouseDownX(), event.getMouseDownY());
    if (row < 0)
        return;

    if (!isRowSelected(row))
        selectRow(row);

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor(this)) {
        dragging = true;
        container->startDragging("playlistRow", this);
    }
}

bool PlaylistTable::isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& source) {
    return source.description == "playlistRow" && source.sourceComponent == this;
}

void PlaylistTable::itemDropped(const juce::DragAndDropTarget::SourceDetails& source) {
    dragging = false;
    const int draggedRow = (int)source.description;
    if (draggedRow < 0)
        return;

    const int dropRow = getRowContainingPosition(source.localPosition.x, source.localPosition.y);
    if (dropRow < 0 || dropRow == draggedRow)
        return;

    controller.moveTrack(draggedRow, dropRow);
}

void PlaylistTable::updateTexts() {
    repaint();
}

void PlaylistTable::refresh() {
    updateContent();
    repaint();
}

void PlaylistTable::changeListenerCallback(juce::ChangeBroadcaster* source) {
    if (source == &loc)
        updateTexts();
    else
        refresh();
}
} // namespace castcue
