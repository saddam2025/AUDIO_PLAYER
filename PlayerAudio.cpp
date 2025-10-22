#include "PlayerAudio.h"

PlayerAudio::PlayerAudio()
{
    formatManager.registerBasicFormats();
    startTimerHz(10);
}

void PlayerAudio::play() { transportSource.start(); }
void PlayerAudio::pause() { transportSource.stop(); }
void PlayerAudio::stop() { transportSource.stop(); transportSource.setPosition(0.0); }
void PlayerAudio::restart() { transportSource.setPosition(0.0); transportSource.start(); }
void PlayerAudio::setGain(float gain) { transportSource.setGain(gain); }
void PlayerAudio::setLooping(bool shouldLoop) { isLooping = shouldLoop; }
void PlayerAudio::goToStart()
{
    transportSource.setPosition(0.0);
    transportSource.stop();
}

void PlayerAudio::goToEnd()
{
    double totalLength = transportSource.getLengthInSeconds();
    transportSource.setPosition(totalLength);
    transportSource.stop();
}
bool PlayerAudio::loadFile(const juce::File& file)
{
    if (auto* reader = formatManager.createReaderFor(file))
    {
        transportSource.stop();
        transportSource.setSource(nullptr);
        readerSource.reset();

        readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader, true);
        transportSource.setSource(readerSource.get(), 0, nullptr, reader->sampleRate);
        transportSource.start();
        return true;
    }
    return false;
}

void PlayerAudio::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void PlayerAudio::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    transportSource.getNextAudioBlock(bufferToFill);
}

void PlayerAudio::releaseResources() { transportSource.releaseResources(); }

void PlayerAudio::timerCallback()
{
    if (isLooping && transportSource.isPlaying())
    {
        auto songLength = transportSource.getLengthInSeconds();
        auto currentPos = transportSource.getCurrentPosition();
        if (currentPos >= songLength && songLength > 0)
        {
            transportSource.setPosition(0.0);
        }
    }
}