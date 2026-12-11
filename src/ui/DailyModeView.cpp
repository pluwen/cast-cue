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
    addAndMakeVisible(waveform);
    addAndMakeVisible(playButton);
    addAndMakeVisible(pauseIcon);
    pauseIcon.setVisible(false);
    addAndMakeVisible(prevButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(nextButton);
    addAndMakeVisible(playModeBox);
    addAndMakeVisible(addFilesButton);
    addAndMakeVisible(addFolderButton);
    addAndMakeVisible(removeButton);
    addAndMakeVisible(clearButton);
    addAndMakeVisible(emptyHint);

    nowPlayingCaption.setJustificationType(juce::Justification::centredLeft);
    nowPlayingCaption.setFont(theme::uiFont(11.0f));
    nowPlayingCaption.setColour(juce::Label::textColourId, theme::textFaint);
    trackTitleLabel.setFont(theme::uiFont(26.0f, true));
    trackTitleLabel.setColour(juce::Label::textColourId, theme::text);
    timeLabel.setFont(theme::monoFont(34.0f));
    timeLabel.setColour(juce::Label::textColourId, theme::accent);
    timeLabel.setJustificationType(juce::Justification::centredRight);

    waveform.onSeek = [this](double seconds) {
        if (controller.getDurationSeconds() > 0.0)
            controller.seekToSeconds(seconds);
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
}

void DailyModeView::resized() {
    auto area = getLocalBounds();

    // --- now-playing display -------------------------------------------------
    auto hero = area.removeFromTop(118);
    auto heroPad = hero.reduced(24, 0);

    nowPlayingCaption.setBounds(heroPad.removeFromTop(18));
    timeLabel.setBounds(heroPad.removeFromRight(200).removeFromTop(46));
    trackTitleLabel.setBounds(heroPad.removeFromTop(44));
    waveform.setBounds(heroPad.removeFromTop(40).reduced(0, 4));

    // --- transport row ---------------------------------------------------------
    auto transport = area.removeFromTop(72).reduced(24, 0);
    prevButton.setBounds(transport.removeFromLeft(48).removeFromTop(44));
    transport.removeFromLeft(10);
    playButton.setBounds(transport.removeFromLeft(64).removeFromTop(60).translated(0, -10));
    pauseIcon.setBounds(playButton.getBounds());
    transport.removeFromLeft(10);
    stopButton.setBounds(transport.removeFromLeft(48).removeFromTop(44));
    transport.removeFromLeft(10);
    nextButton.setBounds(transport.removeFromLeft(48).removeFromTop(44));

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

    // --- playlist ------------------------------------------------------------------
    table->setBounds(area);
    emptyHint.setBounds(area);
    emptyHint.setVisible(controller.getPlaylist().isEmpty());
}

void DailyModeView::timerCallback() {
    // Load the waveform whenever the current track changes.
    const int index = controller.getCurrentTrackIndex();
    if (index != waveformTrackIndex) {
        waveformTrackIndex = index;
        if (index >= 0 && index < controller.getPlaylist().size())
            waveform.loadTrack(controller.getPlaylist().trackAt(index).file);
        else
            waveform.clearTrack();
    }

    waveform.setPosition(controller.getPositionSeconds(), controller.getDurationSeconds());

    const double position = controller.getPositionSeconds();
    const double duration = controller.getDurationSeconds();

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

    playButton.setVisible(!audible);
    pauseIcon.setVisible(audible);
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
    playButton.setDescription(loc.tr("transport.play"));
    pauseIcon.setDescription(loc.tr("transport.pause"));
    prevButton.setDescription(loc.tr("transport.previous"));
    stopButton.setDescription(loc.tr("transport.stop"));
    nextButton.setDescription(loc.tr("transport.next"));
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
