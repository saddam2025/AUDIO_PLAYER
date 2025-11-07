#pragma once
#include <JuceHeader.h>

class PlayerAudio : public juce::AudioSource,
    public juce::Timer,
    public juce::ChangeBroadcaster
{
public:
    PlayerAudio();

    double getLength() const;
    double getPosition() const;
    void setPosition(double newPosition);
    void goToStart();
    void goToEnd();
    void play();
    void stop();
    void pause();
    void restart();
    void setGain(float gain);
    void setLooping(bool shouldLoop);
    void setSectionLooping(bool shouldSectionLoop);
    void setLoopPoints(double startInSeconds, double endInSeconds);
    bool loadFile(const juce::File& file);
    juce::String getDisplayInfo() const;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate) override;
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill) override;
    void releaseResources() override;

    void setSpeed(double ratio);
    juce::File getCurrentFile() const { return currentFile; }
    double getCurrentPosition() const { return transportSource.getCurrentPosition(); }
    double getTotalLength() const { return transportSource.getLengthInSeconds(); }

private:
    void timerCallback() override;

    juce::AudioFormatManager formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transportSource;
    std::unique_ptr<juce::ResamplingAudioSource> resampleSource;

    juce::File currentFile;
    juce::String currentFileTitle = "Unknown Title";
    juce::String currentFileArtist = "Unknown Artist";
    juce::String currentFileDuration = "0:00";
    juce::String currentFilename;

    juce::CriticalSection lock;

    bool isLooping = false;
    bool isSectionLooping = false;

    int currentBlockSize = 0;
    double currentSampleRate = 0.0;
    double loopStartPoint = 0.0;
    double loopEndPoint = 0.0;
};