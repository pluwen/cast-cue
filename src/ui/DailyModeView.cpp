// SPDX-License-Identifier: MIT
// SPDX-FileCopyrightText: 2026 CastCue contributors

#include "DailyModeView.h"

#include "AudioEngine.h"
#include "DailyController.h"
#include "FormatRegistry.h"
#include "LevelMeterState.h"

namespace castcue {
namespace {
juce::String formatClock(double seconds) {
    const int total = juce::jlimit(0, 36000, (int)seconds);
    return juce::String::formatted("%d:%02d", total / 60, total % 60);
}
} // namespace

DailyModeView::DailyModeView(DailyController& controllerToUse, Localization& localizationToUse)
    : controller(controllerToUse), loc(localizationToUse) {
    table = std::make_shared<PlaylistTable>(controller, localizationToUse);
    addAndMakeVisible(*table);
    addAndMakeVisible(nowPlayingCaption);
    addAndMakeVisible(trackTitleLabel);
    addAndMakeVisible(timeLabel);
    addAndMakeVisible(positionSlider);
    addAndMakeVisible(playButton);
    addAndMakeVisible(prevButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(nextButton);
    addAndMakeVisible(playModeBox);
    addAndMakeVisible(addFilesButton);
    addAndMakeVisible(addFolderButton);
    addAndMakeVisible(removeButton);
    addAndMakeVisible(clearButton);
    addAndMakeVisible(emptyHint);
    addAndMakeVisible(mainOutputCaption);
    addAndMakeVisible(mainVolumeCaption);
    addAndMakeVisible(meterBar);
    addAndMakeVisible(volumeSlider);
    addAndMakeVisible(muteButton);

    meterBar.setMeter(&controller.getEngine().getPlayer().getMeter());

    nowPlayingCaption.setJustificationType(juce::Justification::centredLeft);
    nowPlayingCaption.setFont(theme::uiFont(11.0f));
    nowPlayingCaption.setColour(juce::Label::textColourId, theme::textFaint);
    mainOutputCaption.setFont(theme::uiFont(11.0f));
    mainOutputCaption.setColour(juce::Label::textColourId, theme::textFaint);
    mainVolumeCaption.setFont(theme::uiFont(11.0f));
    mainVolumeCaption.setColour(juce::Label::textColourId, theme::textFaint);
    trackTitleLabel.setFont(theme::uiFont(26.0f, true));
    trackTitleLabel.setColour(juce::Label::textColourId, theme::text);
    timeLabel.setFont(theme::monoFont(34.0f));
    timeLabel.setColour(juce::Label::textColourId, theme::accent);
    timeLabel.setJustificationType(juce::Justification::centredRight);

    positionSlider.setRange(0.0, 1.0, 0.001);
    positionSlider.onDragStart = [this] { userDraggingPosition = true; };
    positionSlider.onValueChange = [this] {
        if (userDraggingPosition)
            controller.seekToSeconds(positionSlider.getValue());
    };
    positionSlider.onDragEnd = [this] {
        userDraggingPosition = false;
        controller.seekToSeconds(positionSlider.getValue());
    };

    playButton.onClick = [this] { controller.togglePlayPause(); };
    prevButton.onClick = [this] { controller.previous(); };
    playModeBox.onChange = [this] {
        const int id = playModeBox.getSelectedId();
        if (id == 1)
            controller.setPlayMode(PlayMode::sequential);
        else if (id == 2)
            controller.setPlayMode(PlayMode::repeatAll);
        else if (id == 3)
            controller.setPlayMode(PlayMode::repeatOne);
        else if (id == 4)
            controller.setPlayMode(PlayMode::shuffle);
    };
    stopButton.onClick = [this] { controller.stop(); };
    nextButton.onClick = [this] { controller.next(); };
    muteButton.onClick = [this] { controller.toggleMute(); };

    volumeSlider.setRange(0.0, 1.0, 0.01);
    volumeSlider.setValue(controller.getVolume(), juce::dontSendNotification);
    volumeSlider.onValueChange = [this] { controller.setVolume((float)volumeSlider.getValue()); };

    addFilesButton.onClick = [this] { addFilesDialog(); };
    addFolderButton.onClick = [this] { addFolderDialog(); };
    removeButton.onClick = [this] { removeSelected(); };
    clearButton.onClick = [this] { controller.clearPlaylist(); };

    controller.playlistChanged.addChangeListener(this);
    controller.transportChanged.addChangeListener(this);
    loc.addChangeListener(this);

    emptyHint.setJustificationType(juce::Justification::centred);
    emptyHint.setFont(theme::uiFont(15.0f));
    emptyHint.setColour(juce::Label::textColourId, theme::textFaint);
    emptyHint.setInterceptsMouseClicks(false, false);

    updateTexts();
    refreshTransport();
    updatePlayModeFromController();
    startTimerHz(30);
}

DailyModeView::~DailyModeView() {
    stopTimer();
    controller.playlistChanged.removeChangeListener(this);
    controller.transportChanged.removeChangeListener(this);
    loc.removeChangeListener(this);
}

void DailyModeView::paint(juce::Graphics& g) {
    g.fillAll(theme::pageBg);
    if (!bottomBarBounds.isEmpty()) {
        g.setColour(theme::surface);
        g.fillRoundedRectangle(bottomBarBounds.toFloat(), 10.0f);
        g.setColour(theme::border);
        g.drawRoundedRectangle(bottomBarBounds.toFloat().reduced(0.5f), 10.0f, 1.0f);
    }
}

void DailyModeView::resized() {
    auto area = getLocalBounds();

    // --- now-playing display -------------------------------------------------
    auto hero = area.removeFromTop(118);
    auto heroPad = hero.reduced(24, 0);

    nowPlayingCaption.setBounds(heroPad.removeFromTop(18));
    timeLabel.setBounds(heroPad.removeFromRight(200).removeFromTop(46));
    trackTitleLabel.setBounds(heroPad.removeFromTop(44));
    positionSlider.setBounds(heroPad.removeFromTop(30).reduced(0, 4));

    // --- transport row ---------------------------------------------------------
    auto transport = area.removeFromTop(72).reduced(24, 0);
    prevButton.setBounds(transport.removeFromLeft(52).removeFromTop(44));
    transport.removeFromLeft(10);
    playButton.setBounds(transport.removeFromLeft(140).removeFromTop(56).translated(0, -6));
    transport.removeFromLeft(10);
    stopButton.setBounds(transport.removeFromLeft(52).removeFromTop(44));
    transport.removeFromLeft(10);
    nextButton.setBounds(transport.removeFromLeft(52).removeFromTop(44));

    // --- library row -----------------------------------------------------------
    auto library = area.removeFromTop(44).reduced(24, 0);
    playModeBox.setBounds(library.removeFromLeft(130).removeFromTop(32).translated(0, 4));
    clearButton.setBounds(library.removeFromRight(84).removeFromTop(32).translated(0, 4));
    library.removeFromRight(8);
    removeButton.setBounds(library.removeFromRight(84).removeFromTop(32).translated(0, 4));
    library.removeFromRight(8);
    addFolderButton.setBounds(library.removeFromRight(104).removeFromTop(32).translated(0, 4));
    library.removeFromRight(8);
    addFilesButton.setBounds(library.removeFromRight(104).removeFromTop(32).translated(0, 4));

    // --- bottom output bar -------------------------------------------------------
    auto bottom = area.removeFromBottom(76);
    bottomBarBounds = bottom.reduced(16, 8);
    auto barContent = bottom.reduced(40, 0).removeFromTop(56);

    mainOutputCaption.setBounds(barContent.removeFromTop(20));
    meterBar.setBounds(barContent.removeFromTop(20).removeFromLeft(240));
    barContent.removeFromLeft(36);
    mainVolumeCaption.setBounds(barContent.removeFromTop(20).removeFromLeft(200));
    volumeSlider.setBounds(barContent.removeFromTop(24).removeFromLeft(200));
    barContent.removeFromLeft(12);
    muteButton.setBounds(barContent.removeFromLeft(76).removeFromTop(32).translated(0, 4));

    // --- playlist ------------------------------------------------------------------
    table->setBounds(area);
    emptyHint.setBounds(area);
    emptyHint.setVisible(controller.getPlaylist().isEmpty());
}

void DailyModeView::timerCallback() {
    meterBar.tick();

    const double position = controller.getPositionSeconds();
    const double duration = controller.getDurationSeconds();

    if (!userDraggingPosition) {
        positionSlider.setEnabled(duration > 0.0);
        if (duration > 0.0 && !juce::exactlyEqual(positionSlider.getMaximum(), duration))
            positionSlider.setRange(0.0, duration, 0.001);
        positionSlider.setValue(position, juce::dontSendNotification);
    }

    timeLabel.setText(formatClock(position) + " / " + formatClock(duration),
                      juce::dontSendNotification);
    refreshTransport();
}

void DailyModeView::changeListenerCallback(juce::ChangeBroadcaster* source) {
    if (source == &loc) {
        updateTexts();
        return;
    }

    emptyHint.setVisible(controller.getPlaylist().isEmpty());
    refreshTransport();
    updatePlayModeFromController();
    resized();
}

void DailyModeView::refreshTransport() {
    const bool audible = controller.isPlaying() && !controller.isPaused();

    juce::String trackText;
    const int index = controller.getCurrentTrackIndex();
    if (index >= 0 && index < controller.getPlaylist().size()) {
        const auto& track = controller.getPlaylist().trackAt(index);
        trackText = track.title;
        if (track.artist.isNotEmpty())
            trackText += "  ·  " + track.artist;
    } else {
        trackText = loc.tr("daily.noTrack");
    }
    trackTitleLabel.setText(trackText, juce::dontSendNotification);

    playButton.setButtonText(audible ? loc.tr("transport.pause") : loc.tr("transport.play"));
    muteButton.setButtonText(controller.isMuted() ? loc.tr("transport.unmute")
                                                  : loc.tr("transport.mute"));
    muteButton.setToggleState(controller.isMuted(), juce::dontSendNotification);
}

void DailyModeView::updatePlayModeFromController() {
    switch (controller.getPlaylist().getPlayMode()) {
    case PlayMode::sequential:
        playModeBox.setSelectedId(1, juce::dontSendNotification);
        break;
    case PlayMode::repeatAll:
        playModeBox.setSelectedId(2, juce::dontSendNotification);
        break;
    case PlayMode::repeatOne:
        playModeBox.setSelectedId(3, juce::dontSendNotification);
        break;
    case PlayMode::shuffle:
        playModeBox.setSelectedId(4, juce::dontSendNotification);
        break;
    }
}

void DailyModeView::updateTexts() {
    nowPlayingCaption.setText(loc.tr("daily.nowPlaying"), juce::dontSendNotification);
    mainOutputCaption.setText(loc.tr("bar.mainOutput"), juce::dontSendNotification);
    mainVolumeCaption.setText(loc.tr("bar.mainVolume"), juce::dontSendNotification);
    prevButton.setButtonText(loc.tr("transport.previous"));
    nextButton.setButtonText(loc.tr("transport.next"));
    stopButton.setButtonText(loc.tr("transport.stop"));
    addFilesButton.setButtonText(loc.tr("daily.addFiles"));
    addFolderButton.setButtonText(loc.tr("daily.addFolder"));
    removeButton.setButtonText(loc.tr("daily.removeSelected"));
    clearButton.setButtonText(loc.tr("daily.clear"));
    emptyHint.setText(loc.tr("daily.emptyHint"), juce::dontSendNotification);

    const int selectedMode = playModeBox.getSelectedId();
    playModeBox.clear(juce::dontSendNotification);
    playModeBox.addItem(loc.tr("playmode.sequential"), 1);
    playModeBox.addItem(loc.tr("playmode.repeatAll"), 2);
    playModeBox.addItem(loc.tr("playmode.repeatOne"), 3);
    playModeBox.addItem(loc.tr("playmode.shuffle"), 4);
    playModeBox.setSelectedId(selectedMode != 0 ? selectedMode : 1, juce::dontSendNotification);

    table->updateTexts();
    refreshTransport();
    repaint();
}

void DailyModeView::addFilesDialog() {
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
                                 controller.addFiles(files);
                         });
}

void DailyModeView::addFolderDialog() {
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

void DailyModeView::removeSelected() {
    juce::Array<int> selected;
    for (int i = 0; i < table->getNumSelectedRows(); ++i)
        selected.add(table->getSelectedRow(i));
    if (!selected.isEmpty())
        controller.removeTracks(selected);
}

void DailyModeView::filesDropped(const juce::StringArray& files, int, int) {
    juce::Array<juce::File> audioFiles;

    for (const auto& path : files) {
        const juce::File file(path);
        if (file.isDirectory()) {
            controller.addFolder(file);
        } else if (file.existsAsFile()) {
            audioFiles.add(file);
        }
    }

    if (!audioFiles.isEmpty())
        controller.addFiles(audioFiles);
}
} // namespace castcue
