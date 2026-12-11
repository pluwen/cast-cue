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
constexpr const char* showFileMask = "*.castcue";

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
                               private juce::DragAndDropTarget,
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
        if (onSelectionChanged != nullptr)
            onSelectionChanged();
    }

    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override {
        controller.audition(row);
    }

    void returnKeyPressed(int row) override { controller.audition(row); }

    void deleteKeyPressed(int) override {
        juce::Array<int> selected;
        for (int i = 0; i < getNumSelectedRows(); ++i)
            selected.add(getSelectedRow(i));
        if (!selected.isEmpty()) {
            std::vector<int> indices(selected.begin(), selected.end());
            controller.removeCues(indices);
        }
    }

    void mouseDown(const juce::MouseEvent& event) override {
        if (!event.mods.isRightButtonDown()) {
            juce::ListBox::mouseDown(event);
            return;
        }
        const int row = getRowContainingPosition(event.x, event.y);
        if (row < 0)
            return;
        if (!isRowSelected(row))
            selectRowsBasedOnModifierKeys(row, event.mods, false);
        showContextMenu();
    }

    void mouseDrag(const juce::MouseEvent& event) override {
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
            container->startDragging("showCueRow", this);
        }
    }

    bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& source) override {
        return source.description == "showCueRow" && source.sourceComponent == this;
    }

    void itemDropped(const juce::DragAndDropTarget::SourceDetails& source) override {
        dragging = false;
        const int draggedRow = (int)source.description;
        if (draggedRow < 0)
            return;

        const int dropRow =
            getRowContainingPosition(source.localPosition.x, source.localPosition.y);
        if (dropRow < 0 || dropRow == draggedRow)
            return;

        controller.moveCue(draggedRow, dropRow);
    }

    void updateTexts() { repaint(); }

    std::function<void()> onSelectionChanged;

private:
    void showContextMenu() {
        const int row = getSelectedRow(0);
        if (row < 0)
            return;

        const Cue& cue = controller.getTransport().getShow().cueAt(row);
        juce::PopupMenu menu;
        menu.addItem(1, loc.tr("show.audition"), cue.playable);
        menu.addItem(2, loc.tr("show.rename"));
        menu.addSeparator();
        menu.addItem(3, loc.tr("show.moveUp"), row > 0);
        menu.addItem(4, loc.tr("show.moveDown"), row < getNumRows() - 1);
        menu.addSeparator();
        menu.addItem(5, loc.tr("show.remove"));

        menu.showMenuAsync(juce::PopupMenu::Options(), [this, row](int choice) {
            const Show& show = controller.getTransport().getShow();
            switch (choice) {
            case 1:
                controller.audition(row);
                break;
            case 2:
                showRenameDialog(show.cueAt(row));
                break;
            case 3:
                controller.moveCue(row, row - 1);
                selectRow(row - 1);
                break;
            case 4:
                controller.moveCue(row, row + 1);
                selectRow(row + 1);
                break;
            case 5:
                controller.removeCues({row});
                break;
            default:
                break;
            }
        });
    }

    void showRenameDialog(const Cue& cue) {
        const juce::String cueId = cue.id.toString();
        const juce::String currentName = cue.name;
        auto dialog = std::make_shared<juce::AlertWindow>("CastCue", juce::String(),
                                                          juce::AlertWindow::NoIcon);
        dialog->addTextEditor("name", currentName, loc.tr("show.rename"));
        dialog->addButton(loc.tr("common.ok"), 1);
        dialog->addButton(loc.tr("common.cancel"), 0);
        dialog->enterModalState(
            true, juce::ModalCallbackFunction::create([this, dialog, cueId](int result) {
                if (result != 1)
                    return;
                if (auto* editor = dialog->getTextEditor("name")) {
                    const juce::String name = editor->getText().trim();
                    if (name.isNotEmpty())
                        controller.setCueName(cueId, name);
                }
            }),
            false);
    }

    void changeListenerCallback(juce::ChangeBroadcaster* source) override {
        juce::ignoreUnused(source);
        updateContent();
        repaint();
    }

    ShowController& controller;
    Localization& loc;
    bool dragging = false;
};

// ---------------------------------------------------------------------------
// ShowModeView
// ---------------------------------------------------------------------------

ShowModeView::ShowModeView(ShowController& controllerToUse, Localization& localizationToUse)
    : controller(controllerToUse), loc(localizationToUse),
      table(std::make_unique<CueTable>(controllerToUse, localizationToUse)) {
    addAndMakeVisible(*table);
    table->onSelectionChanged = [this] { refreshCueEditor(); };
    addAndMakeVisible(addFilesButton);
    addAndMakeVisible(addFolderButton);
    addAndMakeVisible(removeButton);
    addAndMakeVisible(clearButton);
    addAndMakeVisible(openButton);
    addAndMakeVisible(saveButton);
    addAndMakeVisible(goButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(panicButton);
    addAndMakeVisible(prevButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(pauseIcon);
    pauseIcon.setVisible(false);
    addAndMakeVisible(stopIconButton);
    addAndMakeVisible(nextButton);
    addAndMakeVisible(stateLabel);
    addAndMakeVisible(dropHintLabel);
    addAndMakeVisible(waveform);
    addAndMakeVisible(cueTitleLabel);
    addAndMakeVisible(volumeLabel);
    addAndMakeVisible(fadeInLabel);
    addAndMakeVisible(fadeOutLabel);
    addAndMakeVisible(volumeValueLabel);
    addAndMakeVisible(fadeInValueLabel);
    addAndMakeVisible(fadeOutValueLabel);
    addAndMakeVisible(cueVolumeSlider);
    addAndMakeVisible(fadeInSlider);
    addAndMakeVisible(fadeOutSlider);

    addFilesButton.onClick = [this] { addFilesDialog(); };
    addFolderButton.onClick = [this] { addFolderDialog(); };
    openButton.onClick = [this] { openShowDialog(); };
    saveButton.onClick = [this] { saveShowDialog(); };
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
    playButton.onClick = [this] { controller.go(); };
    pauseIcon.onClick = [this] { controller.stop(); };
    stopIconButton.onClick = [this] { controller.panic(); };
    prevButton.onClick = [this] {
        auto& show = controller.getTransport().getShow();
        if (show.isEmpty())
            return;
        const int current = show.getStandbyIndex();
        controller.setStandby(current <= 0 ? 0 : current - 1);
    };
    nextButton.onClick = [this] {
        auto& show = controller.getTransport().getShow();
        if (show.isEmpty())
            return;
        const int current = show.getStandbyIndex();
        controller.setStandby(current < 0 ? 0 : juce::jmin(current + 1, show.size() - 1));
    };

    // GO is the money button; panic reads as danger.
    goButton.setColour(juce::TextButton::buttonColourId, theme::accent);
    goButton.setColour(juce::TextButton::textColourOffId, theme::onAccent);
    panicButton.setColour(juce::TextButton::buttonColourId, theme::dangerTint);
    panicButton.setColour(juce::TextButton::textColourOffId, theme::danger);

    stateLabel.setFont(theme::monoFont(12.0f));
    stateLabel.setColour(juce::Label::textColourId, theme::textSoft);

    dropHintLabel.setFont(theme::uiFont(12.0f));
    dropHintLabel.setColour(juce::Label::textColourId, theme::textSoft);

    cueTitleLabel.setFont(theme::uiFont(13.0f, true));
    cueTitleLabel.setColour(juce::Label::textColourId, theme::text);
    for (auto* label : {&volumeLabel, &fadeInLabel, &fadeOutLabel}) {
        label->setFont(theme::uiFont(12.0f));
        label->setColour(juce::Label::textColourId, theme::textSoft);
    }

    cueVolumeSlider.setRange(-30.0, 6.0, 0.5);
    cueVolumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    cueVolumeSlider.onValueChange = [this] {
        if (editedCueId.isNotEmpty())
            controller.setCueVolumeDb(editedCueId, cueVolumeSlider.getValue());
    };
    fadeInSlider.setRange(0.0, 10.0, 0.1);
    fadeInSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    fadeInSlider.onValueChange = [this] {
        if (editedCueId.isNotEmpty())
            controller.setCueFades(editedCueId, fadeInSlider.getValue(), fadeOutSlider.getValue());
    };
    fadeOutSlider.setRange(0.0, 10.0, 0.1);
    fadeOutSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    fadeOutSlider.onValueChange = [this] {
        if (editedCueId.isNotEmpty())
            controller.setCueFades(editedCueId, fadeInSlider.getValue(), fadeOutSlider.getValue());
    };

    // Numeric readouts next to each editor slider.
    for (auto* label : {&volumeValueLabel, &fadeInValueLabel, &fadeOutValueLabel}) {
        label->setFont(theme::monoFont(11.0f));
        label->setColour(juce::Label::textColourId, theme::textSoft);
        label->setJustificationType(juce::Justification::centredRight);
    }

    // Waveform: click/drag seeks the sounding voice of the edited cue.
    waveform.onSeek = [this](double seconds) {
        if (editedCueId.isNotEmpty())
            controller.seekCue(editedCueId, seconds);
    };

    // Playhead: follow the sounding voice while it moves.
    controller.getTransport().addChangeListener(this);
    controller.showChanged.addChangeListener(this);
    updateTexts();
    refreshTransport();
    startTimerHz(30);
}

ShowModeView::~ShowModeView() {
    stopTimer();
    controller.getTransport().removeChangeListener(this);
    controller.showChanged.removeChangeListener(this);
}

void ShowModeView::paint(juce::Graphics& g) {
    g.fillAll(theme::pageBg);
}

void ShowModeView::resized() {
    auto area = getLocalBounds();

    // Row 1: transport on the left, project file ops on the right, state text
    // in between. Row 2: cue list actions + drag hint.
    auto row1 = area.removeFromTop(64).reduced(20, 0);

    auto project = row1.removeFromRight(120);
    project = project.removeFromTop(40).translated(0, 12);
    saveButton.setBounds(project.removeFromRight(56));
    project.removeFromRight(8);
    openButton.setBounds(project.removeFromRight(56));

    goButton.setBounds(row1.removeFromLeft(110).removeFromTop(40).translated(0, 12));
    row1.removeFromLeft(10);
    stopButton.setBounds(row1.removeFromLeft(88).removeFromTop(40).translated(0, 12));
    row1.removeFromLeft(10);
    panicButton.setBounds(row1.removeFromLeft(88).removeFromTop(40).translated(0, 12));
    row1.removeFromLeft(14);
    stateLabel.setBounds(row1.removeFromTop(64));

    auto row2 = area.removeFromTop(48).reduced(20, 0);

    // Media transport icons on the far left of the cue-actions row.
    auto icons = row2.removeFromLeft(208);
    auto iconRow = icons.removeFromTop(44).translated(0, 2);
    prevButton.setBounds(iconRow.removeFromLeft(40));
    iconRow.removeFromLeft(6);
    playButton.setBounds(iconRow.removeFromLeft(48));
    pauseIcon.setBounds(playButton.getBounds());
    iconRow.removeFromLeft(6);
    stopIconButton.setBounds(iconRow.removeFromLeft(40));
    iconRow.removeFromLeft(6);
    nextButton.setBounds(iconRow.removeFromLeft(40));
    row2.removeFromLeft(12);

    auto cueActions = row2.removeFromTop(36).translated(0, 4);
    clearButton.setBounds(cueActions.removeFromRight(72));
    cueActions.removeFromRight(8);
    removeButton.setBounds(cueActions.removeFromRight(72));
    cueActions.removeFromRight(8);
    addFolderButton.setBounds(cueActions.removeFromRight(88));
    cueActions.removeFromRight(8);
    addFilesButton.setBounds(cueActions.removeFromRight(88));
    dropHintLabel.setBounds(cueActions);

    // Bottom strip: waveform + the selected cue's volume / fade editor.
    auto bottom = area.removeFromBottom(104).reduced(20, 0);
    waveform.setBounds(bottom.removeFromLeft(bottom.getWidth() - 280).removeFromTop(88));
    bottom.removeFromLeft(12);
    cueTitleLabel.setBounds(bottom.removeFromTop(22));
    for (auto* slider : {&cueVolumeSlider, &fadeInSlider, &fadeOutSlider}) {
        auto rowBounds = bottom.removeFromTop(20);
        juce::Label* label = slider == &cueVolumeSlider
                                 ? &volumeLabel
                                 : (slider == &fadeInSlider ? &fadeInLabel : &fadeOutLabel);
        label->setBounds(rowBounds.removeFromLeft(56));
        auto valueBounds = rowBounds.removeFromRight(56);
        (slider == &cueVolumeSlider
             ? &volumeValueLabel
             : (slider == &fadeInSlider ? &fadeInValueLabel : &fadeOutValueLabel))
            ->setBounds(valueBounds);
        slider->setBounds(rowBounds);
    }

    table->setBounds(area.reduced(20, 4));
}

void ShowModeView::updateTexts() {
    addFilesButton.setButtonText(loc.tr("show.addFiles"));
    addFolderButton.setButtonText(loc.tr("show.addFolder"));
    removeButton.setButtonText(loc.tr("show.remove"));
    clearButton.setButtonText(loc.tr("show.clear"));
    openButton.setButtonText(loc.tr("show.open"));
    saveButton.setButtonText(loc.tr("show.save"));
    goButton.setButtonText(loc.tr("show.go"));
    stopButton.setButtonText(loc.tr("show.stop"));
    panicButton.setButtonText(loc.tr("show.panic"));
    dropHintLabel.setText(loc.tr("show.dropHint"), juce::dontSendNotification);
    volumeLabel.setText(loc.tr("show.volume"), juce::dontSendNotification);
    fadeInLabel.setText(loc.tr("show.fadeIn"), juce::dontSendNotification);
    fadeOutLabel.setText(loc.tr("show.fadeOut"), juce::dontSendNotification);
    table->updateTexts();
    refreshTransport();
    refreshCueEditor();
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
    // Play / pause share one slot, driven by the transport state.
    const bool audible = controller.getTransport().getState() == TransportState::playing;
    playButton.setVisible(!audible);
    pauseIcon.setVisible(audible);
    const bool hasCues = !controller.getTransport().getShow().isEmpty();
    prevButton.setEnabled(hasCues);
    playButton.setEnabled(hasCues);
    pauseIcon.setEnabled(hasCues);
    stopIconButton.setEnabled(hasCues);
    nextButton.setEnabled(hasCues);
}

void ShowModeView::addFilesDialog() {
    auto chooser = std::make_shared<juce::FileChooser>(
        "CastCue", juce::File::getSpecialLocation(juce::File::userMusicDirectory),
        ShowController::audioFileMask);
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

void ShowModeView::addFolderDialog() {
    auto chooser = std::make_shared<juce::FileChooser>(
        "CastCue", juce::File::getSpecialLocation(juce::File::userMusicDirectory));
    chooser->launchAsync(juce::FileBrowserComponent::openMode |
                             juce::FileBrowserComponent::canSelectDirectories,
                         [this, chooser](const juce::FileChooser& fc) {
                             if (fc.getURLResult().isLocalFile()) {
                                 const juce::File folder = fc.getURLResult().getLocalFile();
                                 if (folder.isDirectory())
                                     controller.addFolder(folder);
                             }
                         });
}

bool ShowModeView::isInterestedInFileDrag(const juce::StringArray&) {
    return true;
}

void ShowModeView::filesDropped(const juce::StringArray& files, int, int) {
    juce::Array<juce::File> audioFiles;
    for (const auto& path : files) {
        const juce::File file(path);
        if (file.isDirectory())
            controller.addFolder(file);
        else if (file.existsAsFile())
            audioFiles.add(file);
    }
    if (!audioFiles.isEmpty())
        controller.addCues(audioFiles);
}

void ShowModeView::openShowDialog() {
    auto chooser = std::make_shared<juce::FileChooser>(
        loc.tr("show.open"), juce::File::getSpecialLocation(juce::File::userDocumentsDirectory),
        showFileMask);
    chooser->launchAsync(
        juce::FileBrowserComponent::openMode, [this, chooser](const juce::FileChooser& fc) {
            juce::File file = fc.getResult();
            if (file == juce::File())
                return;
            if (!controller.openShow(file))
                juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                                 .withTitle("CastCue")
                                                 .withMessage(loc.tr("show.openFailed"))
                                                 .withButton(loc.tr("common.ok"), 0),
                                             nullptr);
        });
}

void ShowModeView::saveShowDialog() {
    // Saving over the current file needs no dialog; otherwise ask where.
    const juce::File current = controller.getShowFile();
    if (current.existsAsFile()) {
        if (!controller.saveShow(current))
            reportSaveFailure();
        return;
    }
    auto chooser = std::make_shared<juce::FileChooser>(
        loc.tr("show.save"),
        juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
            .getChildFile("My Show.castcue"),
        showFileMask);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode |
                             juce::FileBrowserComponent::canSelectFiles,
                         [this, chooser](const juce::FileChooser& fc) {
                             juce::File file = fc.getResult();
                             if (file == juce::File())
                                 return;
                             if (file.getFileExtension().isEmpty())
                                 file = file.withFileExtension("castcue");
                             if (!controller.saveShow(file))
                                 reportSaveFailure();
                         });
}

void ShowModeView::reportSaveFailure() {
    juce::AlertWindow::showAsync(juce::MessageBoxOptions()
                                     .withTitle("CastCue")
                                     .withMessage(loc.tr("show.saveFailed"))
                                     .withButton(loc.tr("common.ok"), 0),
                                 nullptr);
}

void ShowModeView::timerCallback() {
    // Keep the waveform playhead on the sounding voice of the edited cue.
    const Show& show = controller.getTransport().getShow();
    const int row = table->getSelectedRow(0);
    if (row < 0 || row >= show.size() || editedCueId.isEmpty())
        return;
    const Cue& cue = show.cueAt(row);
    if (cue.file != waveformFile)
        return;
    const double pos = controller.getCuePositionSeconds(editedCueId);
    waveform.setPosition(pos >= 0.0 ? pos : 0.0, cue.durationSeconds);
}

void ShowModeView::changeListenerCallback(juce::ChangeBroadcaster* source) {
    if (source == &loc) {
        updateTexts();
        return;
    }
    refreshTransport();
    table->updateContent();
    table->repaint();
    refreshCueEditor();
}

void ShowModeView::refreshCueEditor() {
    const Show& show = controller.getTransport().getShow();
    const int row = table->getSelectedRow(0);
    const bool valid = row >= 0 && row < show.size();
    const Cue* cue = valid ? &show.cueAt(row) : nullptr;

    // The waveform follows the edited cue's file.
    const juce::File target = (cue != nullptr && cue->playable) ? cue->file : juce::File();
    if (target != waveformFile) {
        waveformFile = target;
        if (target != juce::File()) {
            waveform.loadTrack(target);
            waveform.setPosition(0.0, cue->durationSeconds);
        } else {
            waveform.clearTrack();
        }
    }

    if (cue == nullptr) {
        editedCueId = juce::String();
        cueTitleLabel.setText(loc.tr("show.noCueSelected"), juce::dontSendNotification);
        for (auto* slider : {&cueVolumeSlider, &fadeInSlider, &fadeOutSlider})
            slider->setEnabled(false);
        for (auto* label : {&volumeValueLabel, &fadeInValueLabel, &fadeOutValueLabel})
            label->setText({}, juce::dontSendNotification);
        return;
    }

    editedCueId = cue->id.toString();
    cueTitleLabel.setText(cue->name.isNotEmpty() ? cue->name
                                                 : cue->file.getFileNameWithoutExtension(),
                          juce::dontSendNotification);
    cueVolumeSlider.setValue(cue->volumeDb, juce::dontSendNotification);
    fadeInSlider.setValue(cue->fadeInSeconds, juce::dontSendNotification);
    fadeOutSlider.setValue(cue->fadeOutSeconds, juce::dontSendNotification);
    volumeValueLabel.setText(juce::String(cue->volumeDb, 1) + " dB", juce::dontSendNotification);
    fadeInValueLabel.setText(juce::String(cue->fadeInSeconds, 1) + " s",
                             juce::dontSendNotification);
    fadeOutValueLabel.setText(juce::String(cue->fadeOutSeconds, 1) + " s",
                              juce::dontSendNotification);
    for (auto* slider : {&cueVolumeSlider, &fadeInSlider, &fadeOutSlider})
        slider->setEnabled(true);
}
} // namespace castcue
