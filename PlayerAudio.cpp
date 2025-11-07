#include "PlayerAudio.h"
#include <taglib/fileref.h>
#include <taglib/tag.h>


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

void PlayerAudio::play()
{
    transportSource.start();
}

void PlayerAudio::pause()
{
    transportSource.stop();
}

void PlayerAudio::stop()
{
    transportSource.stop();
    transportSource.setPosition(0.0);
}

void PlayerAudio::restart()
{
    transportSource.setPosition(0.0);
    transportSource.start();
}

void PlayerAudio::setGain(float gain)
{
    transportSource.setGain(gain);
}

void PlayerAudio::setLooping(bool shouldLoop)
{
    isLooping = shouldLoop;
}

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
        currentFileTitle = "Error loading file";
        currentFileArtist = "";
        currentFileDuration = "0:00";
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr)
    {
        DBG("PlayerAudio::loadFile -> createReaderFor returned nullptr (unsupported format?)");
        currentFileTitle = "Error loading file";
        currentFileArtist = "";
        currentFileDuration = "0:00";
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
    currentFileTitle = "";
    currentFileArtist = "";
    try
    {
        TagLib::FileRef f(file.getFullPathName().toRawUTF8());
        if (!f.isNull() && f.tag())
        {
            TagLib::Tag* tag = f.tag();
            TagLib::String titleTag = tag->title();
            if (!titleTag.isEmpty())
            {
                std::string titleStr = titleTag.to8Bit(true);
                if (!titleStr.empty())
                    currentFileTitle = juce::String::fromUTF8(titleStr.c_str());
            }
            TagLib::String artistTag = tag->artist();
            if (!artistTag.isEmpty())
            {
                std::string artistStr = artistTag.to8Bit(true);
                if (!artistStr.empty())
                    currentFileArtist = juce::String::fromUTF8(artistStr.c_str());
            }

            DBG("TagLib metadata - Title: " + currentFileTitle + ", Artist: " + currentFileArtist);
        }
        else
        {
            DBG("TagLib: File is null or has no tag");
        }
    }
    catch (const std::exception& e)
    {
        DBG("TagLib: Exception occurred while reading metadata: " + juce::String(e.what()));
    }
    catch (...)
    {
        DBG("TagLib: Unknown exception occurred while reading metadata");
    }
    if (currentFileTitle.isEmpty() || currentFileArtist.isEmpty())
    {
        DBG("Trying JUCE metadata...");
        auto& metadata = readerSource->getAudioFormatReader()->metadataValues;
        if (currentFileTitle.isEmpty())
        {
            juce::String titleFromJuce = metadata["title"];
            if (titleFromJuce.isEmpty())
                titleFromJuce = metadata["Title"];
            if (titleFromJuce.isEmpty())
                titleFromJuce = metadata["TITLE"];
            if (titleFromJuce.isEmpty())
                titleFromJuce = metadata["TIT2"];
            if (titleFromJuce.isNotEmpty())
            {
                currentFileTitle = titleFromJuce;
                DBG("JUCE metadata - Title: " + currentFileTitle);
            }
        }
        if (currentFileArtist.isEmpty())
        {
            juce::String artistFromJuce = metadata["artist"];
            if (artistFromJuce.isEmpty())
                artistFromJuce = metadata["Artist"];
            if (artistFromJuce.isEmpty())
                artistFromJuce = metadata["ARTIST"];
            if (artistFromJuce.isEmpty())
                artistFromJuce = metadata["TPE1"];
            if (artistFromJuce.isNotEmpty())
            {
                currentFileArtist = artistFromJuce;
                DBG("JUCE metadata - Artist: " + currentFileArtist);
            }
        }
    }
    if (currentFileTitle.isEmpty())
        currentFileTitle = "Unknown Title";
    if (currentFileArtist.isEmpty())
        currentFileArtist = "Unknown Artist";

    DBG("PlayerAudio::loadFile -> loaded successfully: " + currentFilename
        + "  Title: " + currentFileTitle + "  Artist: " + currentFileArtist
        + "  Duration: " + currentFileDuration);

    return true;
}

juce::String PlayerAudio::getDisplayInfo() const
{
    if (currentFileTitle == "Error loading file")
        return "ERROR: Could not load audio file.";

    const bool hastitle  = (currentFileTitle != "Unknown Title");
    const bool hasartist = (currentFileArtist != "Unknown Artist");

    if (hastitle && hasartist)
        return currentFileTitle + " by " + currentFileArtist + " (" + currentFileDuration + ")";
    else if (hastitle && !hasartist)
        return currentFileTitle + " by Unknown Artist (" + currentFileDuration + ")";
    else if (!hastitle && hasartist)
        return currentFilename + " by " + currentFileArtist + " (" + currentFileDuration + ")";
    else
        return "Unknown by Unknown Artist (" + currentFileDuration + ")";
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
    {
        DBG("Setting speed to: " + juce::String(ratio));
        resampleSource->setResamplingRatio(ratio);
    }
    else
    {
        DBG("ResampleSource is null, cannot set speed");
    }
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