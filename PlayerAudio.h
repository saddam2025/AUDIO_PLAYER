#pragma once
#include <JuceHeader.h>

class PlayerAudio : public juce::Timer
{
public:
    PlayerAudio();

    void goToStart();
    void goToEnd();
    void play();
    void stop();
    void pause();
    void restart();
    void setGain(float gain);
    void setLooping(bool shouldLoop);
    bool loadFile(const juce::File& file);

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate);
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill);
    void releaseResources();

    void timerCallback() override;

private:
    juce::AudioFormatManager formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transportSource;

    bool isLooping = false;
};