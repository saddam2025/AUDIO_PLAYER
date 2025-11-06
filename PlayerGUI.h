#pragma once
#include <JuceHeader.h>
#include "PlayerAudio.h"

class PlayerGUI :
    public juce::Component,
    public juce::Button::Listener,
    public juce::Slider::Listener,
    public juce::ChangeListener,
    public juce::TableListBoxModel,
    public juce::Timer
{
public:
    PlayerGUI();
    ~PlayerGUI();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void buttonClicked(juce::Button* button) override;
    void sliderValueChanged(juce::Slider* slider) override;
    void prepareToPlay(int samplesPerBlockExpected, double sampleRate);
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill);
    void releaseResources();
    int getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) override;
    void cellClicked(int rowNumber, int columnId, const juce::MouseEvent& e) override;
    void cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent& e) override;
    void timerCallback() noexcept override;

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void loadTrack(int trackIndex);
    void selectNextTrack();
    void selectPreviousTrack();
    PlayerAudio playerAudio;
    PlayerAudio playerAudio2;
    juce::MixerAudioSource mixerSource;
    juce::TextButton loadButton{ "Load File 1" };
    juce::TextButton loadMultipleButton{ "Load Multiple" };
    juce::TextButton restartButton{ "Restart" };
    juce::TextButton stopButton{ "Stop 1" };
    juce::TextButton gotostartButton{ "Go to Start" };
    juce::TextButton endButton{ "End" };
    juce::TextButton playButton{ "Play 1" };
    juce::TextButton pauseButton{ "Pause" };
    juce::TextButton muteButton{ "Mute" };
    juce::TextButton loopButton{ "Loop" };
    juce::TextButton nextTrackButton{ "Next" };
    juce::TextButton prevTrackButton{ "Previous" };
    juce::TextButton clearPlaylistButton{ "Clear Playlist" };
    juce::TextButton setLoopStartButton{ "Set Start" };
    juce::TextButton setLoopEndButton{ "Set End" };
    juce::TextButton clearLoopButton{ "Clear Loop" };
    juce::TextButton removeTrackButton{ "Remove Track" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::Slider volumeSlider;
    juce::Slider volumeSlider2;
    juce::Label volumeLabel2;
    juce::Slider speedSlider;
    juce::Label volumeLabel;
    juce::Label speedLabel;
    juce::TextButton loadTrack2Button{ "Load Track 2" };
   
    bool isMuted = false;
    double lastVolume = 0.5;
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache{ 10 };
    juce::AudioThumbnail thumbnail{ 512, formatManager, thumbnailCache };
    juce::Label metadatalabel;
    juce::TableListBox playlistTable;
    juce::Array<juce::File> playlist;
    int currentTrackIndex = -1;
    juce::Slider positionSlider;
    juce::Label positionLabel;
    double guiLoopStart = 0.0;
    double guiLoopEnd = 0.0;
    bool sectionLoopIsActive = false;
};
