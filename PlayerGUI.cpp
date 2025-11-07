#include "PlayerGUI.h"

PlayerGUI::PlayerGUI()
{
    formatManager.registerBasicFormats();
    for (auto* btn : { &loadButton, &loadMultipleButton, &restartButton, &stopButton,
                   &playButton, &pauseButton, &muteButton, &loopButton,
                   &endButton, &gotostartButton, &nextTrackButton, &prevTrackButton,
                   &clearPlaylistButton, &removeTrackButton,
                   &setLoopStartButton, &setLoopEndButton, &clearLoopButton,
                   &loadTrack2Button })
    {
        btn->addListener(this);
        addAndMakeVisible(btn);
    }

    loopButton.setClickingTogglesState(true);
    volumeSlider.setRange(0.0, 1.0, 0.01);
    volumeSlider.setValue(0.5);
    volumeSlider.addListener(this);
    volumeSlider2.setRange(0.0, 1.0);
    volumeSlider2.setValue(0.8);
    volumeSlider2.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 20);
    volumeSlider2.addListener(this);
    addAndMakeVisible(volumeSlider2);

    volumeLabel2.setText("Track 2 Volume", juce::dontSendNotification);
    volumeLabel2.attachToComponent(&volumeSlider2, false);
    addAndMakeVisible(volumeLabel2);
    addAndMakeVisible(volumeSlider);
    speedSlider.setRange(0.5, 2.0, 0.01);
    speedSlider.setValue(1.0);
    speedSlider.addListener(this);
    addAndMakeVisible(speedSlider);

    volumeLabel.setText("Volume", juce::dontSendNotification);
    volumeLabel.attachToComponent(&volumeSlider, true);
    addAndMakeVisible(volumeLabel);
    speedLabel.setText("Speed", juce::dontSendNotification);
    speedLabel.attachToComponent(&speedSlider, true);
    addAndMakeVisible(speedLabel);
    volumeSlider2.setRange(0.0, 1.0, 0.01);
    volumeSlider2.setValue(0.5);
    volumeSlider2.addListener(this);
    addAndMakeVisible(volumeSlider2);
    volumeLabel2.attachToComponent(&volumeSlider2, true);
    addAndMakeVisible(volumeLabel2);
    volumeLabel2.setColour(juce::Label::textColourId, juce::Colours::white);
    volumeLabel2.setFont(juce::Font(16.0f, juce::Font::bold));
    volumeSlider2.setColour(juce::Slider::thumbColourId, juce::Colours::mediumseagreen);
    volumeSlider2.setColour(juce::Slider::trackColourId, juce::Colours::seagreen);
    volumeSlider2.setColour(juce::Slider::backgroundColourId, juce::Colours::darkgrey);
    volumeLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    speedLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    volumeLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    speedLabel.setFont(juce::Font(16.0f, juce::Font::bold));
    setOpaque(true);
    volumeSlider.setColour(juce::Slider::thumbColourId, juce::Colours::mediumpurple);
    volumeSlider.setColour(juce::Slider::trackColourId, juce::Colours::purple);
    volumeSlider.setColour(juce::Slider::backgroundColourId, juce::Colours::darkgrey);
    speedSlider.setColour(juce::Slider::thumbColourId, juce::Colours::orchid);
    speedSlider.setColour(juce::Slider::trackColourId, juce::Colours::mediumorchid);
    speedSlider.setColour(juce::Slider::backgroundColourId, juce::Colours::darkgrey);
    metadatalabel.setColour(juce::Label::textColourId, juce::Colours::purple);
    metadatalabel.setFont(juce::Font(20.0f, juce::Font::bold));
    metadatalabel.setJustificationType(juce::Justification::centred);
    metadatalabel.setText("No file loaded", juce::dontSendNotification);
    addAndMakeVisible(metadatalabel);
    for (auto* btn : { &loadButton, &loadMultipleButton, &restartButton, &stopButton,
                 &playButton, &pauseButton, &muteButton, &loopButton,
                 &endButton, &gotostartButton, &nextTrackButton, &prevTrackButton,
                 &clearPlaylistButton, &removeTrackButton,
                 &setLoopStartButton, &setLoopEndButton, &clearLoopButton,
                 &loadTrack2Button })
    {
        btn->setColour(juce::TextButton::buttonColourId, juce::Colour(70, 40, 120));
        btn->setColour(juce::TextButton::textColourOffId, juce::Colours::white);
    }
    playlistTable.setModel(this);
    playlistTable.getHeader().addColumn("Track", 1, 50, 50, -1, juce::TableHeaderComponent::notResizable);
    playlistTable.getHeader().addColumn("Filename", 2, 300, 100, -1, juce::TableHeaderComponent::notResizable);
    playlistTable.setColour(juce::ListBox::backgroundColourId, juce::Colour(40, 40, 50));
    playlistTable.setColour(juce::ListBox::outlineColourId, juce::Colours::purple);
    addAndMakeVisible(playlistTable);
    thumbnail.addChangeListener(this);
    playerAudio.addChangeListener(this);
    addAndMakeVisible(positionSlider);
    positionSlider.setRange(0.0, 1.0);
    positionSlider.addListener(this);

    addAndMakeVisible(positionLabel);
    positionLabel.setText("00:00 / 00:00", juce::dontSendNotification);
    startTimer(100);
    mixerSource.addInputSource(&playerAudio, false);
    mixerSource.addInputSource(&playerAudio2, false);
    playerAudio2.addChangeListener(this);
   
}

PlayerGUI::~PlayerGUI() {}

void PlayerGUI::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(25, 25, 35));
    int controlAreaHeight = 300;
    auto waveformArea = getLocalBounds()
        .withTop(controlAreaHeight)
        .withBottom(getHeight() - 250)
        .reduced(20, 10);
    if (sectionLoopIsActive && guiLoopEnd > guiLoopStart)
    {
        auto audioLength = playerAudio.getTotalLength();
        if (audioLength > 0.0)
        {
            auto xStart = waveformArea.getX() + (int)(waveformArea.getWidth() * (guiLoopStart / audioLength));
            auto xEnd = waveformArea.getX() + (int)(waveformArea.getWidth() * (guiLoopEnd / audioLength));
            g.setColour(juce::Colours::white.withAlpha(0.2f));
            g.fillRect(xStart, waveformArea.getY(), xEnd - xStart, waveformArea.getHeight());

            g.setColour(juce::Colours::limegreen);
            g.drawLine((float)xStart, (float)waveformArea.getY(), (float)xStart, (float)waveformArea.getBottom(), 2.0f);    g.drawLine((float)xEnd, (float)waveformArea.getY(), (float)xEnd, (float)waveformArea.getBottom(), 2.0f);
        }
    }
    if (thumbnail.getTotalLength() > 0.0)
    {
        g.setColour(juce::Colours::lightblue);
        thumbnail.drawChannels(g, waveformArea, 0.0, thumbnail.getTotalLength(), 1.0f);

        auto audioLength = playerAudio.getTotalLength();
        if (audioLength > 0.0)
        {
            auto currentPosition = playerAudio.getCurrentPosition();
            auto xPos = waveformArea.getX() + (int)(waveformArea.getWidth() * (currentPosition / audioLength));
            g.setColour(juce::Colours::red);
            g.drawLine((float)xPos, (float)waveformArea.getY(), (float)xPos, (float)waveformArea.getBottom(), 3.0f);
        }
    }
    else
    {
        g.setColour(juce::Colours::white);
        g.drawFittedText("No audio loaded", waveformArea, juce::Justification::centred, 1);
    }
}
void PlayerGUI::resized()
{

    int y = 20;
    metadatalabel.setBounds(450, 20, getWidth() - 470, 30);
    loadButton.setBounds(20, y, 100, 40);
    loadMultipleButton.setBounds(130, y, 120, 40);
    playButton.setBounds(260, y, 80, 40);
    pauseButton.setBounds(350, y, 80, 40);
    stopButton.setBounds(440, y, 80, 40);
    y += 50;
    restartButton.setBounds(20, y, 100, 40);
    muteButton.setBounds(130, y, 80, 40);
    loopButton.setBounds(220, y, 80, 40);
    gotostartButton.setBounds(310, y, 100, 40);
    endButton.setBounds(420, y, 80, 40);
    y += 50;
    prevTrackButton.setBounds(20, y, 100, 40);
    nextTrackButton.setBounds(130, y, 100, 40);
    removeTrackButton.setBounds(240, y, 120, 40);
    clearPlaylistButton.setBounds(370, y, 130, 40);

    y += 50;
    volumeLabel2.setBounds(20, y, 80, 30);
    volumeSlider2.setBounds(500, 50, 150, 100);
    loadTrack2Button.setBounds(getWidth() - 120, y, 100, 30);
    positionSlider.setBounds(20, y + 50, getWidth() - 40, 20);
    positionLabel.setBounds(20, y + 75, getWidth() - 40, 20);
    int loopButtonY = y + 105;
    int loopButtonWidth = 100;
    int loopButtonGap = 10;
    int totalLoopWidth = (loopButtonWidth * 3) + (loopButtonGap * 2);
    int loopStartX = (getWidth() - totalLoopWidth) / 2;
    setLoopStartButton.setBounds(loopStartX, loopButtonY, loopButtonWidth, 30);
    setLoopEndButton.setBounds(loopStartX + loopButtonWidth + loopButtonGap, loopButtonY, loopButtonWidth, 30);
    clearLoopButton.setBounds(loopStartX + (loopButtonWidth + loopButtonGap) * 2, loopButtonY, loopButtonWidth, 30);
    playlistTable.setBounds(20, getHeight() - 180, getWidth() - 40, 160);
    int waveformAreaTop = y + 30 + 10;
    int playlistHeight = 160;
    playlistTable.setBounds(20, getHeight() - 20 - playlistHeight, getWidth() - 40, playlistHeight);
    int waveformAreaBottom = playlistTable.getY() - 20;
    positionSlider.setBounds(20, waveformAreaBottom - 40, getWidth() - 40, 20);
    positionLabel.setBounds(20, waveformAreaBottom - 20, getWidth() - 40, 20);


}

void PlayerGUI::buttonClicked(juce::Button* button)
{
    if (button == &loadButton)
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select an audio file...",
            juce::File{},
            "*.wav;*.mp3;*.flac;*.ogg;*.aac");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    playlist.add(file);
                    currentTrackIndex = playlist.size() - 1;
                    playlistTable.updateContent();
                    loadTrack(currentTrackIndex);
                }
            });
    }
    else if (button == &loadMultipleButton)
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select audio files...",
            juce::File{},
            "*.wav;*.mp3;*.flac;*.ogg;*.aac");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::canSelectMultipleItems,
            [this](const juce::FileChooser& fc)
            {
                auto files = fc.getResults();
                if (files.size() > 0)
                {
                    for (auto& file : files)
                    {
                        if (file.existsAsFile())
                            playlist.add(file);
                    }

                    if (currentTrackIndex == -1 && playlist.size() > 0)
                    {
                        currentTrackIndex = 0;
                        loadTrack(currentTrackIndex);
                    }

                    playlistTable.updateContent();
                }
            });
    }
   

    else if (button == &nextTrackButton)
    {
        selectNextTrack();
    }
    else if (button == &prevTrackButton)
    {
        selectPreviousTrack();
    }
    else if (button == &removeTrackButton)
    {
        auto selected = playlistTable.getSelectedRow();
        if (selected >= 0 && selected < playlist.size())
        {
            playlist.remove(selected);

            if (selected == currentTrackIndex)
            {
                if (playlist.size() > 0)
                {
                    currentTrackIndex = juce::jmin(selected, playlist.size() - 1);
                    loadTrack(currentTrackIndex);
                }
                else
                {
                    currentTrackIndex = -1;
                    playerAudio.stop();
                    metadatalabel.setText("Playlist empty", juce::dontSendNotification);
                }
            }
            else if (selected < currentTrackIndex)
            {
                currentTrackIndex--;
            }

            playlistTable.updateContent();
        }
    }
    else if (button == &clearPlaylistButton)
    {
        playlist.clear();
        currentTrackIndex = -1;
        playerAudio.stop();
        playlistTable.updateContent();
        metadatalabel.setText("Playlist cleared", juce::dontSendNotification);
        thumbnail.clear();
        repaint();
    }
    else if (button == &gotostartButton)
    {
        playerAudio.goToStart();
    }
    else if (button == &endButton)
    {
        playerAudio.goToEnd();
    }
    else if (button == &restartButton)
    {
        playerAudio.restart();
    }
    else if (button == &stopButton)
    {
        playerAudio.stop();
    }
    else if (button == &playButton)
    {
        playerAudio.play();
        playerAudio2.play();
    }
    else if (button == &pauseButton)
    {
        playerAudio.pause();
        playerAudio2.pause();
    }
    else if (button == &muteButton)
    {
        if (!isMuted)
        {
            lastVolume = volumeSlider.getValue();
            playerAudio.setGain(0.0f);
            volumeSlider.setEnabled(false);
            muteButton.setButtonText("Unmute");
            isMuted = true;
        }
        else
        {
            playerAudio.setGain((float)lastVolume);
            volumeSlider.setEnabled(true);
            muteButton.setButtonText("Mute");
            isMuted = false;
        }
    }
    else if (button == &loopButton)
    {
        playerAudio.setLooping(loopButton.getToggleState());
    }

    else if (button == &setLoopStartButton)
    {
        guiLoopStart = playerAudio.getCurrentPosition();

        if (guiLoopStart >= guiLoopEnd)
            guiLoopEnd = playerAudio.getTotalLength();
        playerAudio.setLoopPoints(guiLoopStart, guiLoopEnd);
        playerAudio.setSectionLooping(true);
        sectionLoopIsActive = true;
        repaint();
        }
    else if (button == &setLoopEndButton)
    {
        guiLoopEnd = playerAudio.getCurrentPosition();

        if (guiLoopEnd <= guiLoopStart)
            guiLoopStart = 0.0;
        playerAudio.setLoopPoints(guiLoopStart, guiLoopEnd);
        playerAudio.setSectionLooping(true);
        sectionLoopIsActive = true;
        repaint();
    }
    else if (button == &clearLoopButton)
    {
        playerAudio.setSectionLooping(false);
        sectionLoopIsActive = false;
        guiLoopStart = 0.0;
        guiLoopEnd = 0.0;
        repaint();
    }
    else if (button == &loadTrack2Button)
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select Track 2...",
            juce::File{},
            "*.wav;*.mp3;*.flac;*.ogg;*.aac");

        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc)
            {
                auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    playerAudio2.loadFile(file);
                    playerAudio2.play(); 
                    playerAudio2.setLooping(true);
                }
            });
            }
}

void PlayerGUI::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &volumeSlider)
    {
        if (isMuted)
        {
            volumeSlider.setEnabled(true);
            muteButton.setButtonText("Mute");
            isMuted = false;
        }
        lastVolume = slider->getValue();
        playerAudio.setGain((float)lastVolume);
    }
    else if (slider == &speedSlider)
    {
        playerAudio.setSpeed(slider->getValue());
    }
    else if (slider == &positionSlider)
    {
        double newPos = positionSlider.getValue() * playerAudio.getLength();
        playerAudio.setPosition(newPos);
    }
    else if (slider == &volumeSlider2)
    {
        playerAudio2.setGain((float)slider->getValue());
    }

    
}

void PlayerGUI::loadTrack(int trackIndex)
{
    if (trackIndex >= 0 && trackIndex < playlist.size())
    {
        auto& file = playlist[trackIndex];
        bool ok = playerAudio.loadFile(file);

        if (ok)
        {
            currentTrackIndex = trackIndex;
            metadatalabel.setText(playerAudio.getDisplayInfo(), juce::dontSendNotification);
            thumbnail.clear();
            auto source = std::make_unique<juce::FileInputSource>(file);
            if (source)
            {
                thumbnail.setSource(source.release());
            }

            playlistTable.selectRow(currentTrackIndex);
            repaint();
        }
        else
        {
            metadatalabel.setText(playerAudio.getDisplayInfo(), juce::dontSendNotification);
        }
    }
}

void PlayerGUI::selectNextTrack()
{
    if (playlist.size() > 0 && currentTrackIndex < playlist.size() - 1)
    {
        loadTrack(currentTrackIndex + 1);
    }
}

void PlayerGUI::selectPreviousTrack()
{
    if (playlist.size() > 0 && currentTrackIndex > 0)
    {
        loadTrack(currentTrackIndex - 1);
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

void PlayerGUI::changeListenerCallback(juce::ChangeBroadcaster* source)
{
    if (source == &thumbnail)
        repaint();
    else if (source == &playerAudio)
        repaint();
}
int PlayerGUI::getNumRows()
{
    return playlist.size();
}

void PlayerGUI::paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected)
{
    if (rowIsSelected)
        g.fillAll(juce::Colours::purple.withAlpha(0.5f));
    else if (rowNumber == currentTrackIndex)
        g.fillAll(juce::Colours::darkblue.withAlpha(0.3f));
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
        loadTrack(rowNumber);
    }
    double pos = playerAudio.getPosition();
    double len = playerAudio.getLength();
    if (len > 0)
    {
        positionSlider.setValue(pos / len, juce::dontSendNotification);
        positionLabel.setText(juce::String(pos, 2) + " / " + juce::String(len, 2), juce::dontSendNotification);
    }
   
    }
void PlayerGUI::timerCallback() noexcept
{
    double pos = playerAudio.getCurrentPosition();
    double len = playerAudio.getTotalLength();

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
}
