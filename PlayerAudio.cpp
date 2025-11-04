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

    // createReaderFor returns a raw pointer (owned by us or transferred into readerSource)
    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr)
    {
        DBG("PlayerAudio::loadFile -> createReaderFor returned nullptr (unsupported format?)");
        return false;
    }

    // Safely disconnect old sources
    transportSource.stop();
    transportSource.setSource(nullptr);
    readerSource.reset();
    resampleSource.reset();

    // Create new reader source and attach it to transport
    readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
    transportSource.setSource(readerSource.get(),
        0,
        nullptr,
        readerSource->getAudioFormatReader()->sampleRate);

    // Create resample source wrapping the transportSource
    resampleSource = std::make_unique<juce::ResamplingAudioSource>(&transportSource, false);
    resampleSource->setResamplingRatio(1.0);

    // If we already have a valid sample rate from prepareToPlay, prepare the new sources
    if (currentSampleRate > 0.0)
    {
        transportSource.prepareToPlay(currentBlockSize, currentSampleRate);
        resampleSource->prepareToPlay(currentBlockSize, currentSampleRate);
    }

    // store file info (safe calculations)
    currentFile = file;
    currentFilename = file.getFileName();

    double lengthInSeconds = 0.0;
    if (readerSource->getAudioFormatReader()->lengthInSamples > 0 && readerSource->getAudioFormatReader()->sampleRate > 0.0)
    {
        lengthInSeconds = double(readerSource->getAudioFormatReader()->lengthInSamples) / readerSource->getAudioFormatReader()->sampleRate;
    }

    int totalSeconds = (int)std::round(lengthInSeconds);
    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;
    currentFileDuration = juce::String(minutes) + ":" + juce::String(seconds).paddedLeft('0', 2);

    // metadata (if present)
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
    currentBlockSize = samplesPerBlockExpected;
    currentSampleRate = sampleRate;

    transportSource.prepareToPlay(samplesPerBlockExpected, sampleRate);
    if (resampleSource)
        resampleSource->prepareToPlay(samplesPerBlockExpected, sampleRate);
}

void PlayerAudio::getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill)
{
    // Get audio from resampleSource for speed control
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
    if (isLooping && transportSource.isPlaying())
    {
        auto songLength = transportSource.getLengthInSeconds();
        auto currentPos = transportSource.getCurrentPosition();
        if (currentPos >= songLength && songLength > 0)
        {
            transportSource.setPosition(0.0);
        }
    }
    sendChangeMessage();
}

void PlayerAudio::setSpeed(double ratio)
{
    if (resampleSource)
        resampleSource->setResamplingRatio(ratio);
}