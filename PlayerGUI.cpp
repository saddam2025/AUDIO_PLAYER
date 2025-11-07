#include "PlayerGUI.h"

// ===== DeckComponent Implementation =====

DeckComponent::DeckComponent(const juce::String& deckName, PlayerAudio& audio, juce::AudioThumbnail& thumb)
    : name(deckName), audioPlayer(audio), thumbnail(thumb)
{
    // Transport controls
    addAndMakeVisible(loadButton);
    addAndMakeVisible(playButton);
    addAndMakeVisible(pauseButton);
    addAndMakeVisible(stopButton);
    addAndMakeVisible(restartButton);
    addAndMakeVisible(gotoStartButton);
    addAndMakeVisible(gotoEndButton);
    addAndMakeVisible(loopButton);

    loadButton.addListener(this);
    playButton.addListener(this);
    pauseButton.addListener(this);
    stopButton.addListener(this);
    restartButton.addListener(this);
    gotoStartButton.addListener(this);
    gotoEndButton.addListener(this);
    loopButton.addListener(this);
    loopButton.setClickingTogglesState(true);

    // Loop section - UPDATED WITH CLEAR NAMES
    addAndMakeVisible(setLoopInButton);
    addAndMakeVisible(setLoopOutButton);
    addAndMakeVisible(clearLoopButton);
    setLoopInButton.addListener(this);
    setLoopOutButton.addListener(this);
    clearLoopButton.addListener(this);

    // Speed control
    speedSlider.setRange(0.5, 2.0, 0.01);
    speedSlider.setValue(1.0);
    speedSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
    speedSlider.addListener(this);
    addAndMakeVisible(speedSlider);

    speedLabel.setText("Speed", juce::dontSendNotification);
    speedLabel.attachToComponent(&speedSlider, false);
    speedLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(speedLabel);

    // Volume control
    volumeSlider.setRange(0.0, 1.0, 0.01);
    volumeSlider.setValue(0.5);
    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
    volumeSlider.addListener(this);
    addAndMakeVisible(volumeSlider);

    volumeLabel.setText("Volume", juce::dontSendNotification);
    volumeLabel.attachToComponent(&volumeSlider, false);
    volumeLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(volumeLabel);

    // Mute button
    addAndMakeVisible(muteButton);
    muteButton.addListener(this);

    // Position slider
    positionSlider.setRange(0.0, 1.0);
    positionSlider.addListener(this);
    addAndMakeVisible(positionSlider);

    addAndMakeVisible(positionLabel);
    positionLabel.setText("00:00 / 00:00", juce::dontSendNotification);
    positionLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    // Track info
    addAndMakeVisible(trackInfoLabel);
    trackInfoLabel.setFont(juce::Font(14.0f, juce::Font::bold));
    trackInfoLabel.setJustificationType(juce::Justification::centred);
    trackInfoLabel.setText(name + ": No track loaded", juce::dontSendNotification);
    trackInfoLabel.setColour(juce::Label::textColourId, juce::Colours::white);

    // Style buttons
    for (auto* btn : { &loadButton, &playButton, &pauseButton, &stopButton,
                       &restartButton, &gotoStartButton, &gotoEndButton, &loopButton,
                       &setLoopInButton, &setLoopOutButton, &clearLoopButton,
                       &muteButton })
    {
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(70, 40, 120));
        btn->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    }

    // Listen to audio changes
    audioPlayer.addChangeListener(this);
    thumbnail.addChangeListener(this);
}

DeckComponent::~DeckComponent()
{
    audioPlayer.removeChangeListener(this);
    thumbnail.removeChangeListener(this);
}

void DeckComponent::paint(juce::Graphics& g)
{
    // Background
    g.fillAll(juce::Colour(30, 30, 40));

    // Draw border
    g.setColour(juce::Colours::purple);
    g.drawRect(getLocalBounds(), 2);

    // Draw waveform area
    auto bounds = getLocalBounds();
    auto waveformArea = juce::Rectangle<int>(5, 30, getWidth() - 10, 120);

    if (thumbnail.getTotalLength() > 0.0)
    {
        g.setColour(juce::Colours::darkgrey);
        g.fillRect(waveformArea);

        g.setColour(juce::Colours::lightblue);
        thumbnail.drawChannels(g, waveformArea, 0.0, thumbnail.getTotalLength(), 1.0f);

        // Draw playhead
        auto audioLength = audioPlayer.getTotalLength();
        if (audioLength > 0.0)
        {
            auto currentPos = audioPlayer.getCurrentPosition();
            auto xPos = waveformArea.getX() + (int)(waveformArea.getWidth() * (currentPos / audioLength));
            g.setColour(juce::Colours::red);
            g.drawLine((float)xPos, (float)waveformArea.getY(),
                (float)xPos, (float)waveformArea.getBottom(), 2.0f);
        }

        // Draw loop region if active
        if (isSectionLooping && loopEnd > loopStart && loopStart >= 0)
        {
            auto xStart = waveformArea.getX() + (int)(waveformArea.getWidth() * (loopStart / audioLength));
            auto xEnd = waveformArea.getX() + (int)(waveformArea.getWidth() * (loopEnd / audioLength));

            // Yellow overlay for loop region
            g.setColour(juce::Colours::yellow.withAlpha(0.2f));
            g.fillRect(xStart, waveformArea.getY(), xEnd - xStart, waveformArea.getHeight());

            // Green markers for loop points
            g.setColour(juce::Colours::limegreen);
            g.drawLine((float)xStart, (float)waveformArea.getY(), (float)xStart, (float)waveformArea.getBottom(), 2.0f);
            g.setColour(juce::Colours::orange);
            g.drawLine((float)xEnd, (float)waveformArea.getY(), (float)xEnd, (float)waveformArea.getBottom(), 2.0f);
        }
    }
    else
    {
        g.setColour(juce::Colours::darkgrey);
        g.fillRect(waveformArea);
        g.setColour(juce::Colours::white);
        g.drawFittedText("No audio loaded", waveformArea, juce::Justification::centred, 1);
    }
}

void DeckComponent::resized()
{
    auto area = getLocalBounds().reduced(5);
    const int margin = 3;

    // Track info label at top
    trackInfoLabel.setBounds(area.removeFromTop(25));

    // Waveform display (space reserved, drawn in paint())
    area.removeFromTop(120);

    // Position slider below waveform
    positionSlider.setBounds(area.removeFromTop(20).reduced(margin));
    positionLabel.setBounds(area.removeFromTop(20).reduced(margin));

    area.removeFromTop(5); // spacing

    // Transport controls (3 rows of 3 buttons each)
    auto transportRow1 = area.removeFromTop(35);
    int btnW = (transportRow1.getWidth() - margin * 4) / 3;

    loadButton.setBounds(transportRow1.removeFromLeft(btnW).reduced(margin));
    playButton.setBounds(transportRow1.removeFromLeft(btnW).reduced(margin));
    pauseButton.setBounds(transportRow1.removeFromLeft(btnW).reduced(margin));

    auto transportRow2 = area.removeFromTop(35);
    stopButton.setBounds(transportRow2.removeFromLeft(btnW).reduced(margin));
    restartButton.setBounds(transportRow2.removeFromLeft(btnW).reduced(margin));
    loopButton.setBounds(transportRow2.removeFromLeft(btnW).reduced(margin));

    auto transportRow3 = area.removeFromTop(35);
    gotoStartButton.setBounds(transportRow3.removeFromLeft(btnW).reduced(margin));
    gotoEndButton.setBounds(transportRow3.removeFromLeft(btnW).reduced(margin));
    muteButton.setBounds(transportRow3.removeFromLeft(btnW).reduced(margin));
    area.removeFromTop(5);

    // Loop section (Loop In / Loop Out / Clear Loop)
    auto loopRow = area.removeFromTop(30);
    int loopBtnW = (loopRow.getWidth() - margin * 4) / 3;
    setLoopInButton.setBounds(loopRow.removeFromLeft(loopBtnW).reduced(margin));
    setLoopOutButton.setBounds(loopRow.removeFromLeft(loopBtnW).reduced(margin));
    clearLoopButton.setBounds(loopRow.removeFromLeft(loopBtnW).reduced(margin));

    area.removeFromTop(10);

    // Bottom section: Speed slider, Volume fader, Mute
    auto controlsArea = area;

    // Speed slider on left (40% of width)
    auto speedArea = controlsArea.removeFromLeft((int)(controlsArea.getWidth() * 0.4f));
    speedLabel.setBounds(speedArea.removeFromTop(20));
    speedSlider.setBounds(speedArea.reduced(margin)); 
    controlsArea.removeFromLeft(10);
    auto volumeArea = controlsArea; // Use a clear name

    // Use the *same* pattern as the speed slider:
    volumeLabel.setBounds(volumeArea.removeFromTop(20)); // Use 20px, same as speedLabel
    volumeSlider.setBounds(volumeArea.reduced(margin)); }

void DeckComponent::buttonClicked(juce::Button* button)
{
    if (button == &loadButton)
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select audio file for " + name,
            juce::File{},
            "*.wav;*.mp3;*.flac;*.ogg;*.aac");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    loadFile(file);
                    // onFileLoaded callback is now called inside loadFile()
                }
            });
    }
    else if (button == &playButton)
    {
        audioPlayer.play();
    }
    else if (button == &pauseButton)
    {
        audioPlayer.pause();
    }
    else if (button == &stopButton)
    {
        audioPlayer.stop();
    }
    else if (button == &restartButton)
    {
        audioPlayer.restart();
    }
    else if (button == &gotoStartButton)
    {
        audioPlayer.goToStart();
    }
    else if (button == &gotoEndButton)
    {
        audioPlayer.goToEnd();
    }
    else if (button == &loopButton)
    {
        audioPlayer.setLooping(loopButton.getToggleState());
    }
    else if (button == &setLoopInButton)
    {
        // Set loop start point at current position
        loopStart = audioPlayer.getCurrentPosition();

        // If we don't have an end point yet, set it to end of track
        if (loopEnd <= loopStart)
            loopEnd = audioPlayer.getTotalLength();

        // Enable section looping
        audioPlayer.setLoopPoints(loopStart, loopEnd);
        audioPlayer.setSectionLooping(true);
        isSectionLooping = true;

        repaint();
    }
    else if (button == &setLoopOutButton)
    {
        // Set loop end point at current position
        loopEnd = audioPlayer.getCurrentPosition();

        // If end is before start, reset start to beginning
        if (loopEnd <= loopStart)
            loopStart = 0.0;

        // Enable section looping
        audioPlayer.setLoopPoints(loopStart, loopEnd);
        audioPlayer.setSectionLooping(true);
        isSectionLooping = true;

        repaint();
    }
    else if (button == &clearLoopButton)
    {
        // Clear loop region
        audioPlayer.setSectionLooping(false);
        isSectionLooping = false;
        loopStart = 0.0;
        loopEnd = 0.0;
        repaint();
    }
    else if (button == &muteButton)
    {
        isMuted = !isMuted;
        muteButton.setButtonText(isMuted ? "Unmute" : "Mute");
        if (isMuted)
            audioPlayer.setGain(0.0f);
        else
            audioPlayer.setGain((float)volumeSlider.getValue());
    }
}

void DeckComponent::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &volumeSlider)
    {
        if (!isMuted)
            audioPlayer.setGain((float)volumeSlider.getValue());
    }
    else if (slider == &speedSlider)
    {
        audioPlayer.setSpeed(speedSlider.getValue());
    }
    else if (slider == &positionSlider)
    {
        double len = audioPlayer.getTotalLength();
        if (len > 0.0)
        {
            double newPos = positionSlider.getValue() * len;
            audioPlayer.setPosition(newPos);
        }
    }
}

void DeckComponent::loadFile(const juce::File& file)
{
    if (audioPlayer.loadFile(file))
    {
        trackInfoLabel.setText(name + ": " + file.getFileName(), juce::dontSendNotification);

        thumbnail.clear();
        auto source = std::make_unique<juce::FileInputSource>(file);
        if (source)
            thumbnail.setSource(source.release());

        // Reset loop state when loading new file
        isSectionLooping = false;
        loopStart = 0.0;
        loopEnd = 0.0;

        repaint();

        // Notify parent that file was loaded (this will add to playlist)
        if (onFileLoaded)
            onFileLoaded(file);
    }
    else
    {
        trackInfoLabel.setText(name + ": Error loading file", juce::dontSendNotification);
    }
}

void DeckComponent::updateDisplay()
{
    double pos = audioPlayer.getCurrentPosition();
    double len = audioPlayer.getTotalLength();

    if (len > 0)
    {
        positionSlider.setValue(pos / len, juce::dontSendNotification);

        int posMinutes = (int)(pos / 60);
        int posSeconds = (int)fmod(pos, 60);
        int lenMinutes = (int)(len / 60);
        int lenSeconds = (int)fmod(len, 60);

        positionLabel.setText(
            juce::String::formatted("%02d:%02d / %02d:%02d",
                posMinutes, posSeconds, lenMinutes, lenSeconds),
            juce::dontSendNotification
        );
    }

    repaint();
}

void DeckComponent::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    if (source == &audioPlayer || source == &thumbnail)
    {
        updateDisplay();
    }
}

// ===== MixerComponent Implementation =====

MixerComponent::MixerComponent()
{
    // Crossfader
    crossfader.setRange(-1.0, 1.0, 0.01);
    crossfader.setValue(0.0);
    crossfader.setSliderStyle(juce::Slider::LinearHorizontal);
    crossfader.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    crossfader.addListener(this);
    addAndMakeVisible(crossfader);

    crossfaderLabel.setText("Crossfader (Deck A ←→ Deck B)", juce::dontSendNotification);
    crossfaderLabel.setJustificationType(juce::Justification::centred);
    crossfaderLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(crossfaderLabel);

    // Master volume
    masterVolumeSlider.setRange(0.0, 1.0, 0.01);
    masterVolumeSlider.setValue(0.8);
    masterVolumeSlider.setSliderStyle(juce::Slider::LinearVertical);
    masterVolumeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 20);
    masterVolumeSlider.addListener(this);
    addAndMakeVisible(masterVolumeSlider);

    masterVolumeLabel.setText("Master", juce::dontSendNotification);
    masterVolumeLabel.attachToComponent(&masterVolumeSlider, false);
    masterVolumeLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(masterVolumeLabel);

    // Sync button
    syncButton.addListener(this);
    syncButton.setColour(juce::TextButton::buttonColourId, juce::Colour(70, 40, 120));
    syncButton.setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    addAndMakeVisible(syncButton);
}

void MixerComponent::resized()
{
    auto area = getLocalBounds().reduced(10);

    // Master volume on right
    auto masterArea = area.removeFromRight(80);
    masterVolumeLabel.setBounds(masterArea.removeFromTop(20));
    masterVolumeSlider.setBounds(masterArea);

    area.removeFromRight(10); // spacing

    // Sync button next to master
    auto syncArea = area.removeFromRight(120);
    syncButton.setBounds(syncArea);

    area.removeFromRight(10); // spacing

    // Crossfader takes remaining space
    crossfaderLabel.setBounds(area.removeFromTop(20));
    crossfader.setBounds(area);
}

void MixerComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(40, 40, 50));
    g.setColour(juce::Colours::orange);
    g.drawRect(getLocalBounds(), 2);
}

void MixerComponent::sliderValueChanged(juce::Slider* slider)
{
    if (onMixerChanged)
        onMixerChanged(getCrossfaderValue(), getMasterVolume());
}

void MixerComponent::buttonClicked(juce::Button* button)
{
    if (button == &syncButton && onSyncClicked)
        onSyncClicked();
}

// ===== PlayerGUI Implementation =====

PlayerGUI::PlayerGUI()
{
    formatManager.registerBasicFormats();

    // Create deck components
    deckA = std::make_unique<DeckComponent>("Deck A", playerAudioA, thumbnailA);
    deckB = std::make_unique<DeckComponent>("Deck B", playerAudioB, thumbnailB);
    addAndMakeVisible(deckA.get());
    addAndMakeVisible(deckB.get());

    // Setup callbacks for when files are loaded via deck Load buttons
    deckA->onFileLoaded = [this](const juce::File& file) { addFileToPlaylist(file); };
    deckB->onFileLoaded = [this](const juce::File& file) { addFileToPlaylist(file); };

    // Create mixer component
    mixer = std::make_unique<MixerComponent>();
    addAndMakeVisible(mixer.get());

    // Setup mixer callbacks
    mixer->onSyncClicked = [this]() { syncDecks(); };
    mixer->onMixerChanged = [this](float cross, float master) { updateMixerLevels(); };

    // Playlist controls - UPDATED
    addAndMakeVisible(addTracksButton);
    addAndMakeVisible(removeTrackButton);
    addAndMakeVisible(clearPlaylistButton);
    addAndMakeVisible(previousTrackButton);
    addAndMakeVisible(nextTrackButton);

    addTracksButton.addListener(this);
    removeTrackButton.addListener(this);
    clearPlaylistButton.addListener(this);
    previousTrackButton.addListener(this);
    nextTrackButton.addListener(this);

    // Style playlist buttons
    for (auto* btn : { &addTracksButton, &removeTrackButton, &clearPlaylistButton,
                       &previousTrackButton, &nextTrackButton })
    {
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(70, 40, 120));
        btn->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    }

    // Playlist table
    playlistTable.setModel(this);
    playlistTable.getHeader().addColumn("Track", 1, 50, 50, -1, juce::TableHeaderComponent::notResizable);
    playlistTable.getHeader().addColumn("Filename", 2, 400, 100, -1, juce::TableHeaderComponent::notResizable);
    playlistTable.getHeader().addColumn("Duration", 3, 80, 80, -1, juce::TableHeaderComponent::notResizable);
    playlistTable.setColour(juce::ListBox::backgroundColourId, juce::Colour(40, 40, 50));
    playlistTable.setColour(juce::ListBox::outlineColourId, juce::Colours::purple);
    addAndMakeVisible(playlistTable);

    // Setup audio chain
    mixerSource.addInputSource(&playerAudioA, false);
    mixerSource.addInputSource(&playerAudioB, false);

    startTimer(100);
    setOpaque(true);
}

PlayerGUI::~PlayerGUI()
{
    stopTimer();
}

void PlayerGUI::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(25, 25, 35));
}

void PlayerGUI::resized()
{
    auto area = getLocalBounds();
    const int margin = 10;

    // ===== TOP: MIXER SECTION (80px height) =====
    auto mixerArea = area.removeFromTop(80);
    if (mixer)
        mixer->setBounds(mixerArea.reduced(margin));

    area.removeFromTop(margin);

    // ===== MIDDLE: DUAL DECK SECTION =====
    auto decksArea = area.removeFromTop(450);

    int deckWidth = (decksArea.getWidth() - margin * 3) / 2;

    auto deckAArea = decksArea.removeFromLeft(deckWidth).reduced(margin);
    decksArea.removeFromLeft(margin);
    auto deckBArea = decksArea.removeFromLeft(deckWidth).reduced(margin);

    if (deckA)
        deckA->setBounds(deckAArea);
    if (deckB)
        deckB->setBounds(deckBArea);

    area.removeFromTop(margin);

    // ===== BOTTOM: PLAYLIST SECTION =====
    auto playlistControlsArea = area.removeFromTop(40);

    int btnWidth = 100;
    int btnHeight = 35;
    int x = margin;

    addTracksButton.setBounds(x, playlistControlsArea.getY() + 2, btnWidth + 20, btnHeight);
    x += btnWidth + 25;

    removeTrackButton.setBounds(x, playlistControlsArea.getY() + 2, btnWidth, btnHeight);
    x += btnWidth + 5;

    clearPlaylistButton.setBounds(x, playlistControlsArea.getY() + 2, btnWidth, btnHeight);
    x += btnWidth + 20;

    previousTrackButton.setBounds(x, playlistControlsArea.getY() + 2, btnWidth, btnHeight);
    x += btnWidth + 5;

    nextTrackButton.setBounds(x, playlistControlsArea.getY() + 2, btnWidth, btnHeight);

    area.removeFromTop(5);
    playlistTable.setBounds(area.reduced(margin));
}

void PlayerGUI::buttonClicked(juce::Button* button)
{
    if (button == &addTracksButton)
    {
        // Allow selecting multiple audio files
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select audio files for playlist...",
            juce::File{},
            "*.wav;*.mp3;*.flac;*.ogg;*.aac");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode |
            juce::FileBrowserComponent::canSelectFiles |
            juce::FileBrowserComponent::canSelectMultipleItems,
            [this](const juce::FileChooser& fc)
            {
                auto files = fc.getResults();
                for (auto& file : files)
                {
                    if (file.existsAsFile())
                        addFileToPlaylist(file);
                }
                playlistTable.updateContent();
            });
    }
    else if (button == &removeTrackButton)
    {
        auto selected = playlistTable.getSelectedRow();
        if (selected >= 0 && selected < playlist.size())
        {
            playlist.remove(selected);

            // Update current index if needed
            if (currentPlaylistIndex == selected)
                currentPlaylistIndex = -1;
            else if (currentPlaylistIndex > selected)
                currentPlaylistIndex--;

            playlistTable.updateContent();
        }
    }
    else if (button == &clearPlaylistButton)
    {
        playlist.clear();
        currentPlaylistIndex = -1;
        playlistTable.updateContent();
    }
    else if (button == &previousTrackButton)
    {
        loadPreviousTrack();
    }
    else if (button == &nextTrackButton)
    {
        loadNextTrack();
    }
}

void PlayerGUI::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    mixerSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void PlayerGUI::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    mixerSource.getNextAudioBlock(bufferToFill);
}

void PlayerGUI::releaseResources()
{
    mixerSource.releaseResources();
}

int PlayerGUI::getNumRows()
{
    return playlist.size();
}

void PlayerGUI::paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected)
{
    if (rowIsSelected)
        g.fillAll(juce::Colours::purple.withAlpha(0.5f));
    else if (rowNumber == currentPlaylistIndex)
        g.fillAll(juce::Colours::darkgreen.withAlpha(0.3f));  // Highlight currently playing
    else
        g.fillAll(rowNumber % 2 ? juce::Colour(50, 50, 60) : juce::Colour(40, 40, 50));
}

void PlayerGUI::paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected)
{
    g.setColour(juce::Colours::white);
    g.setFont(14.0f);

    if (rowNumber < playlist.size())
    {
        juce::String text;
        if (columnId == 1)
        {
            text = juce::String(rowNumber + 1);
        }
        else if (columnId == 2)
        {
            text = playlist[rowNumber].getFileName();
        }
        else if (columnId == 3)
        {
            text = "0:00"; // Could add duration metadata here
        }

        g.drawText(text, 2, 0, width - 4, height, juce::Justification::centredLeft, true);
    }
}

void PlayerGUI::cellClicked(int rowNumber, int columnId, const juce::MouseEvent& e)
{
    playlistTable.selectRow(rowNumber);
}

void PlayerGUI::cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent& e)
{
    if (rowNumber >= 0 && rowNumber < playlist.size())
    {
        // Double-click loads to Deck A by default
        loadTrackToDeck(rowNumber, true);
    }
}

void PlayerGUI::timerCallback() noexcept
{
    if (deckA)
        deckA->updateDisplay();
    if (deckB)
        deckB->updateDisplay();
}

void PlayerGUI::updateMixerLevels()
{
    float crossfadeValue = mixer->getCrossfaderValue();
    float masterGain = mixer->getMasterVolume();

    // Equal power crossfade
    float track1Gain = std::cos((crossfadeValue + 1.0f) * juce::MathConstants<float>::pi / 4.0f);
    float track2Gain = std::sin((crossfadeValue + 1.0f) * juce::MathConstants<float>::pi / 4.0f);

    track1Gain *= masterGain;
    track2Gain *= masterGain;

    playerAudioA.setGain(track1Gain);
    playerAudioB.setGain(track2Gain);
}

void PlayerGUI::handleSoloState()
{
    // Implement solo logic if needed
}

void PlayerGUI::syncDecks()
{
    // Sync both tracks to start position and play them both
    playerAudioA.setPosition(0.0);
    playerAudioB.setPosition(0.0);

    // Start playing both decks
    playerAudioA.play();
    playerAudioB.play();
}

void PlayerGUI::loadTrackToDeck(int playlistIndex, bool toDeckA)
{
    if (playlistIndex >= 0 && playlistIndex < playlist.size())
    {
        auto& file = playlist[playlistIndex];
        currentPlaylistIndex = playlistIndex;

        if (toDeckA && deckA)
        {
            deckA->loadFile(file);
        }
        else if (!toDeckA && deckB)
        {
            deckB->loadFile(file);
        }

        playlistTable.repaint();
    }
}

void PlayerGUI::addFileToPlaylist(const juce::File& file)
{
    // Check if file already exists in playlist
    for (const auto& existingFile : playlist)
    {
        if (existingFile == file)
            return; // Don't add duplicates
    }

    playlist.add(file);
    playlistTable.updateContent();
}

void PlayerGUI::loadPreviousTrack()
{
    if (playlist.isEmpty())
        return;

    if (currentPlaylistIndex <= 0)
        currentPlaylistIndex = playlist.size() - 1; // Wrap to end
    else
        currentPlaylistIndex--;

    // Load to Deck A by default
    loadTrackToDeck(currentPlaylistIndex, true);
}

void PlayerGUI::loadNextTrack()
{
    if (playlist.isEmpty())
        return;

    if (currentPlaylistIndex < 0 || currentPlaylistIndex >= playlist.size() - 1)
        currentPlaylistIndex = 0; // Wrap to beginning
    else
        currentPlaylistIndex++;

    // Load to Deck A by default
    loadTrackToDeck(currentPlaylistIndex, true);
}