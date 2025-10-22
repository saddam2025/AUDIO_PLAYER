#include "PlayerGUI.h"

PlayerGUI::PlayerGUI()
{
    
    for (auto* btn : { &loadButton, &restartButton , &stopButton, &playButton, &pauseButton, &muteButton, &loopButton, &endButton, &gotostartButton })
    {
        btn->addListener(this);
        addAndMakeVisible(btn);
    }

    loopButton.setClickingTogglesState(true);

    volumeSlider.setRange(0.0, 1.0, 0.01);
    volumeSlider.setValue(0.5);
    volumeSlider.addListener(this);
    addAndMakeVisible(volumeSlider);
}

PlayerGUI::~PlayerGUI() {}

void PlayerGUI::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::darkgrey);
}

void PlayerGUI::resized()
{
    int y = 20;
    loadButton.setBounds(20, y, 100, 40);
    playButton.setBounds(130, y, 80, 40);
    pauseButton.setBounds(220, y, 80, 40);
    stopButton.setBounds(310, y, 80, 40);
    restartButton.setBounds(400, y, 80, 40);

    y += 50;
    muteButton.setBounds(20, y, 80, 40);
    loopButton.setBounds(110, y, 80, 40);
    gotostartButton.setBounds(200, y, 100, 40);
    endButton.setBounds(310, y, 80, 40);
    volumeSlider.setBounds(400, y + 5, getWidth() - 420, 30);
}
void PlayerGUI::buttonClicked(juce::Button* button)
{
    if (button == &loadButton)
    {
        fileChooser = std::make_unique<juce::FileChooser>("Select audio file...", juce::File{}, "*.wav;*.mp3");
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [this](const juce::FileChooser& fc) {
                auto file = fc.getResult();
                if (file.existsAsFile())
                {
                    playerAudio.loadFile(file);
                }
            });
    }
    else if (button == &gotostartButton)
    {
        playerAudio.goToStart();
    }
    else if (button == &endButton)
    {
        playerAudio.goToEnd();
    }
    else if (button == &restartButton) { playerAudio.restart(); }
    else if (button == &stopButton) { playerAudio.stop(); }
    else if (button == &playButton) { playerAudio.play(); }
    else if (button == &pauseButton) { playerAudio.pause(); }
    else if (button == &muteButton) {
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
}

void PlayerGUI::sliderValueChanged(juce::Slider* slider)
{
    if (slider == &volumeSlider)
        playerAudio.setGain((float)slider->getValue());
}

void PlayerGUI::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    playerAudio.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void PlayerGUI::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    playerAudio.getNextAudioBlock(bufferToFill);
}

void PlayerGUI::releaseResources()
{
    playerAudio.releaseResources();
}