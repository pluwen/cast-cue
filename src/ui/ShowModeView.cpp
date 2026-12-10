// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "ShowModeView.h"

#include "Theme.h"

#include <juce_gui_basics/juce_gui_basics.h>

namespace castcue {
namespace {
constexpr int cueRowHeight = 40;
constexpr int indexWidth = 44;
constexpr int durationWidth = 76;
constexpr int statusWidth = 120;

juce::String formatDuration(double seconds) {
    if (seconds <= 0.0)
        return "--:--";
    const int total = (int)std::lround(seconds);
    return juce::String::formatted("%d:%02d", total / 60, total % 60);
}
} // namespace

// ---------------------------------------------------------------------------
// CueTable: ListBoxModel and ListBox in one object (PlaylistTable's pattern).
// ---------------------------------------------------------------------------

class ShowModeView::CueTable : public juce::ListBoxModel,
                               private juce::ChangeListener,
                               public juce::ListBox {
public:
    CueTable(ShowController& controllerToUse, Localization& localizationToUse)
        : juce::ListBox(juce::String(), nullptr), controller(controllerToUse),
          loc(localizationToUse) {
        // Safe here: the ListBoxModel base is fully constructed by now.
        setModel(this);
        setRowHeight(cueRowHeight);
        setClickingTogglesRowSelection(false);

        controller.getTransport().addChangeListener(this);
        controller.showChanged.addChangeListener(this);
        loc.addChangeListener(this);
    }

    ~CueTable() override {
        // The ListBox outlives its model (= this object's base), detach first.
        setModel(nullptr);
        controller.getTransport().removeChangeListener(this);
        controller.showChanged.removeChangeListener(this);
        loc.removeChangeListener(this);
    }

    int getNumRows() override { return controller.getTransport().getShow().size(); }

    void paintListBoxItem(int row, juce::Graphics& g, int width, int height,
                          bool rowIsSelected) override {
        const Show& show = controller.getTransport().getShow();
        if (!juce::isPositiveAndBelow(row, show.size()))
            return;

        const Cue& cue = show.cueAt(row);
        const bool isStandby = row == show.getStandbyIndex();

        // Row background: standby = amber tint, selection = blue tint.
        if (isStandby)
            g.fillAll(theme::accentTint);
        else if (rowIsSelected)
            g.fillAll(theme::infoTint);

        // Standby marker: an amber triangle like a play arrow.
        if (isStandby) {
            juce::Path arrow;
            const float cy = height * 0.5f;
            const float cx = 16.0f;
            arrow.addTriangle(cx - 5.0f, cy - 6.0f, cx - 5.0f, cy + 6.0f, cx + 7.0f, cy);
            g.setColour(theme::accent);
            g.fillPath(arrow);
        }

        auto textBounds = getLocalBounds().removeFromTop(height).withTrimmedLeft(indexWidth);
        textBounds =
            textBounds.withX(textBounds.getX() + 8).withWidth(width - textBounds.getX() - 8);

        // Name (falls back to the file name).
        g.setFont(theme::uiFont(14.0f));
        g.setColour(cue.playable ? theme::text : theme::danger);
        const int nameWidth = juce::jmax(120, textBounds.getWidth() - durationWidth - statusWidth);
        g.drawText(cue.name.isNotEmpty() ? cue.name : cue.file.getFileNameWithoutExtension(),
                   textBounds.removeFromLeft(nameWidth), juce::Justification::centredLeft);

        // Duration.
        g.setFont(theme::monoFont(12.0f));
        g.setColour(theme::textSoft);
        g.drawText(
            formatDuration(cue.durationSeconds),
            textBounds.removeFromRight(durationWidth + statusWidth).removeFromLeft(durationWidth),
            juce::Justification::centredRight);

        // Status: nothing when ready, the error reason when broken.
        g.setColour(theme::danger);
        g.drawText(cue.playable ? juce::String() : cue.errorReason,
                   textBounds.removeFromRight(statusWidth), juce::Justification::centredLeft);
    }

    void selectedRowsChanged(int) override {
        // Clicking a row arms it for the next GO.
        controller.setStandby(getSelectedRow());
    }

    void deleteKeyPressed(int) override {
        juce::Array<int> selected;
        for (int i = 0; i < getNumSelectedRows(); ++i)
            selected.add(getSelectedRow(i));
        if (!selected.isEmpty()) {
            std::vector<int> indices(selected.begin(), selected.end());
            controller.removeCues(indices);
        }
    }

    void updateTexts() { repaint(); }

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        juce::ignoreUnused(source);
        updateContent();
        repaint();
    }

    ShowController& controller;
    Localization& loc;
};

// ---------------------------------------------------------------------------
// ShowModeView
// ---------------------------------------------------------------------------

ShowModeView::ShowModeView(ShowController& controllerToUse, Localization& localizationToUse)
    : controller(controllerToUse), loc(localizationToUse),
      table(std::make_unique<CueTable>(controllerToUse, localizationToUse)) {
    addAndMakeVisible(*table);
    addAndMakeVisible(addFilesButton);
    addAndMakeVisible(removeButton);
    addAndMakeVisible(clearButton);
    addAndMakeVisible(goButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(panicButton);
    addAndMakeVisible(stateLabel);

    addFilesButton.onClick = [this] { addFilesDialog(); };
    removeButton.onClick = [this] {
        std::vector<int> selected;
        for (int i = 0; i < table->getNumSelectedRows(); ++i)
            selected.push_back(table->getSelectedRow(i));
        if (!selected.empty())
            controller.removeCues(selected);
    };
    clearButton.onClick = [this] { controller.clearShow(); };
    goButton.onClick = [this] { controller.go(); };
    stopButton.onClick = [this] { controller.stop(); };
    panicButton.onClick = [this] { controller.panic(); };

    // GO is the money button; panic reads as danger.
    goButton.setColour(juce::TextButton::buttonColourId, theme::accent);
    goButton.setColour(juce::TextButton::textColourOffId, theme::onAccent);
    panicButton.setColour(juce::TextButton::buttonColourId, theme::dangerTint);
    panicButton.setColour(juce::TextButton::textColourOffId, theme::danger);

    stateLabel.setFont(theme::monoFont(12.0f));
    stateLabel.setColour(juce::Label::textColourId, theme::textSoft);

    controller.getTransport().addChangeListener(this);
    controller.showChanged.addChangeListener(this);
    updateTexts();
    refreshTransport();
}

ShowModeView::~ShowModeView() {
    controller.getTransport().removeChangeListener(this);
    controller.showChanged.removeChangeListener(this);
}

void ShowModeView::paint(juce::Graphics& g) {
    g.fillAll(theme::pageBg);
}

void ShowModeView::resized() {
    auto area = getLocalBounds();

    // Transport bar on top: GO / Stop / Panic, then list actions right.
    auto bar = area.removeFromTop(64).reduced(20, 0);

    goButton.setBounds(bar.removeFromLeft(120).removeFromTop(40).translated(0, 4));
    bar.removeFromLeft(10);
    stopButton.setBounds(bar.removeFromLeft(96).removeFromTop(40).translated(0, 4));
    bar.removeFromLeft(10);
    panicButton.setBounds(bar.removeFromLeft(96).removeFromTop(40).translated(0, 4));
    bar.removeFromLeft(14);
    stateLabel.setBounds(bar.removeFromLeft(bar.getWidth() / 2).removeFromTop(64));

    auto actions = bar.removeFromRight(280);
    actions = actions.removeFromTop(40).translated(0, 4);
    clearButton.setBounds(actions.removeFromRight(88));
    actions.removeFromRight(8);
    removeButton.setBounds(actions.removeFromRight(88));
    actions.removeFromRight(8);
    addFilesButton.setBounds(actions.removeFromRight(96));

    table->setBounds(area.reduced(20, 4));
}

void ShowModeView::updateTexts() {
    addFilesButton.setButtonText(loc.tr("show.addFiles"));
    removeButton.setButtonText(loc.tr("show.remove"));
    clearButton.setButtonText(loc.tr("show.clear"));
    goButton.setButtonText(loc.tr("show.go"));
    stopButton.setButtonText(loc.tr("show.stop"));
    panicButton.setButtonText(loc.tr("show.panic"));
    table->updateTexts();
    refreshTransport();
}

void ShowModeView::refreshTransport() {
    const juce::String key = [&] {
        switch (controller.getTransport().getState()) {
        case TransportState::idle:
            return "show.state.idle";
        case TransportState::standby:
            return "show.state.standby";
        case TransportState::playing:
            return "show.state.playing";
        }
        return "show.state.idle";
    }();
    stateLabel.setText(loc.tr(key), juce::dontSendNotification);
}

void ShowModeView::addFilesDialog() {
    auto chooser = std::make_shared<juce::FileChooser>(
        "CastCue", juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.ogg;*.m4a;*.aac;*.wma;*.ape;*.alac");
    chooser->launchAsync(juce::FileBrowserComponent::openMode |
                             juce::FileBrowserComponent::canSelectMultipleItems,
                         [this, chooser](const juce::FileChooser& fc) {
                             juce::Array<juce::File> files;
                             for (const auto& url : fc.getURLResults())
                                 if (url.isLocalFile())
                                     files.add(url.getLocalFile());
                             if (!files.isEmpty())
                                 controller.addCues(files);
                         });
}

void ShowModeView::changeListenerCallback(juce::ChangeBroadcaster* source) {
    if (source == &loc) {
        updateTexts();
        return;
    }
    refreshTransport();
    table->updateContent();
    table->repaint();
}
} // namespace castcue
