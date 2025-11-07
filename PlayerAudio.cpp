#include "PlayerAudio.h"

static juce::String getMetadataTag(const juce::String& tag,
    const juce::StringPairArray& metadata,
    const juce::String& fallback)
{
    if (metadata[tag].isNotEmpty())
        return metadata[tag];
    return fallback;
}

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
    DBG("PlayerAudio::loadFile called with: " + file.getFullPathName());

    if (!file.existsAsFile())
    {
        DBG("PlayerAudio::loadFile -> file does not exist");
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr)
    {
        DBG("PlayerAudio::loadFile -> createReaderFor returned nullptr (unsupported format?)");
        return false;
    }

    const juce::ScopedLock fileLoadLock(lock);

    transportSource.stop();
    transportSource.setSource(nullptr);
    readerSource.reset();
    resampleSource.reset();

    readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
    transportSource.setSource(readerSource.get(),
        0,
        nullptr,
        readerSource->getAudioFormatReader()->sampleRate);

    resampleSource = std::make_unique<juce::ResamplingAudioSource>(&transportSource, false);
    resampleSource->setResamplingRatio(1.0);

    if (currentSampleRate > 0.0)
    {
        transportSource.prepareToPlay(currentBlockSize, currentSampleRate);
        resampleSource->prepareToPlay(currentBlockSize, currentSampleRate);
    }

    currentFile = file;
    currentFilename = file.getFileName();

    double lengthInSeconds = 0.0;
    if (readerSource->getAudioFormatReader()->lengthInSamples > 0 &&
        readerSource->getAudioFormatReader()->sampleRate > 0.0)
    {
        lengthInSeconds = double(readerSource->getAudioFormatReader()->lengthInSamples) /
            readerSource->getAudioFormatReader()->sampleRate;
    }

    int totalSeconds = (int)std::round(lengthInSeconds);
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;
    currentFileDuration = juce::String(minutes) + ":" + juce::String(seconds).paddedLeft('0', 2);

    auto& metadata = readerSource->getAudioFormatReader()->metadataValues;
    currentFileTitle = getMetadataTag("title", metadata, "Unknown Title");
    currentFileArtist = getMetadataTag("artist", metadata, "Unknown Artist");

    DBG("PlayerAudio::loadFile -> loaded successfully: " + currentFilename);
    return true;
}

juce::String PlayerAudio::getDisplayInfo() const
{
    if (currentFileTitle == "Error loading file")
    {
        return "ERROR: Could not load audio file.";
    }

    if (currentFileTitle != "Unknown Title" || currentFileArtist != "Unknown Artist")
    {
        return currentFileTitle + " by " + currentFileArtist + " (" + currentFileDuration + ")";
    }

    return "File: " + currentFilename + " (" + currentFileDuration + ")";
}

void PlayerAudio::prepareToPlay(int samplesPerBlockExpected, double sampleRate)
{
    const juce::ScopedLock fileLoadLock(lock);

    currentBlockSize = samplesPerBlockExpected;
    currentSampleRate = sampleRate;
    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    if (resampleSource)
        resampleSource->prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void PlayerAudio::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    const juce::ScopedLock fileLoadLock(lock);

    if (resampleSource)
        resampleSource->getNextAudioBlock(bufferToFill);
    else
        bufferToFill.clearActiveBufferRegion();
}

void PlayerAudio::releaseResources()
{
    if (resampleSource)
        resampleSource->releaseResources();
    transportSource.releaseResources();
}

void PlayerAudio::timerCallback()
{
    const juce::ScopedLock fileLoadLock(lock);

    if (transportSource.isPlaying())
    {
        auto currentPos = transportSource.getCurrentPosition();

        if (isSectionLooping && loopEndPoint > loopStartPoint && currentPos >= loopEndPoint)
        {
            transportSource.setPosition(loopStartPoint);
        }
        else if (isLooping && !isSectionLooping)
        {
            auto songLength = transportSource.getLengthInSeconds();
            if (currentPos >= songLength && songLength > 0)
            {
                transportSource.setPosition(0.0);
            }
        }
    }

    sendChangeMessage();
}

void PlayerAudio::setSpeed(double ratio)
{
    if (resampleSource)
        resampleSource->setResamplingRatio(ratio);
}

double PlayerAudio::getLength() const
{
    const juce::ScopedLock fileLoadLock(lock);

    if (readerSource.get() != nullptr && readerSource->getAudioFormatReader() != nullptr)
    {
        auto* reader = readerSource->getAudioFormatReader();
        return reader->lengthInSamples / reader->sampleRate;
    }
    return 0.0;
}

double PlayerAudio::getPosition() const
{
    return transportSource.getCurrentPosition();
}

void PlayerAudio::setPosition(double newPosition)
{
    transportSource.setPosition(newPosition);
}

void PlayerAudio::setSectionLooping(bool shouldSectionLoop)
{
    isSectionLooping = shouldSectionLoop;
}

void PlayerAudio::setLoopPoints(double startInSeconds, double endInSeconds)
{
    if (startInSeconds < endInSeconds)
    {
        loopStartPoint = startInSeconds;
        loopEndPoint = endInSeconds;
    }
}