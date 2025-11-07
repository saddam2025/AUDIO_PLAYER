#pragma once
#include <JuceHeader.h>
#include "PlayerAudio.h"

// Component for a single DJ deck
class DeckComponent : public juce::Component,
    public juce::Button::Listener,
    public juce::Slider::Listener,
    public juce::ChangeListener
{
public:
    DeckComponent(const juce::String& deckName, PlayerAudio& audio, juce::AudioThumbnail& thumb);
    ~DeckComponent();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void buttonClicked(juce::Button* button) override;
    void sliderValueChanged(juce::Slider* slider) override;
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;

    void loadFile(const juce::File& file);
    void updateDisplay();

    PlayerAudio& getAudioPlayer() { return audioPlayer; }

private:
    juce::String name;
    PlayerAudio& audioPlayer;
    juce::AudioThumbnail& thumbnail;

    // Transport controls
    juce::TextButton loadButton{ "Load" };
    juce::TextButton playButton{ "Play" };
    juce::TextButton pauseButton{ "Pause" };
    juce::TextButton stopButton{ "Stop" };
    juce::TextButton restartButton{ "Restart" };
    juce::TextButton gotoStartButton{ "Go to Start" };
    juce::TextButton gotoEndButton{ "Go to End" };
    juce::TextButton loopButton{ "Loop" };

    // Deck controls
    juce::Slider speedSlider;
    juce::Label speedLabel;
    juce::Slider volumeSlider;
    juce::Label volumeLabel;
    juce::TextButton muteButton{ "Mute" };

    // Loop section controls - CLARIFIED NAMES
    juce::TextButton setLoopInButton{ "Loop In" };      // Set start point
    juce::TextButton setLoopOutButton{ "Loop Out" };    // Set end point
    juce::TextButton clearLoopButton{ "Clear Loop" };   // Clear loop region

    // Position display
    juce::Slider positionSlider;
    juce::Label positionLabel;
    juce::Label trackInfoLabel;

    // State
    bool isMuted = false;
    bool isSectionLooping = false;  // Track if section loop is active
    double loopStart = 0.0;
    double loopEnd = 0.0;

    std::unique_ptr<juce::FileChooser> fileChooser;

    // Callback for notifying parent when file is loaded
    std::function<void(const juce::File&)> onFileLoaded;

    friend class PlayerGUI;  // Allow PlayerGUI to set callback
};

// Mixer section component
class MixerComponent : public juce::Component,
    public juce::Slider::Listener,
    public juce::Button::Listener
{
public:
    MixerComponent();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void sliderValueChanged(juce::Slider* slider) override;
    void buttonClicked(juce::Button* button) override;

    float getCrossfaderValue() const { return (float)crossfader.getValue(); }
    float getMasterVolume() const { return (float)masterVolumeSlider.getValue(); }

    std::function<void()> onSyncClicked;
    std::function<void(float, float)> onMixerChanged;

private:
    juce::Slider crossfader;
    juce::Label crossfaderLabel;
    juce::Slider masterVolumeSlider;
    juce::Label masterVolumeLabel;
    juce::TextButton syncButton{ "Sync & Play Both" };  // Clarified button text
};

// Main PlayerGUI - refactored
class PlayerGUI :
    public juce::Component,
    public juce::Button::Listener,
    public juce::TableListBoxModel,
    public juce::Timer
{
public:
    PlayerGUI();
    ~PlayerGUI();

    void paint(juce::Graphics& g) override;
    void resized() override;
    void buttonClicked(juce::Button* button) override;

    void prepareToPlay(int samplesPerBlockExpected, double sampleRate);
    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill);
    void releaseResources();

    // TableListBoxModel
    int getNumRows() override;
    void paintRowBackground(juce::Graphics& g, int rowNumber, int width, int height, bool rowIsSelected) override;
    void paintCell(juce::Graphics& g, int rowNumber, int columnId, int width, int height, bool rowIsSelected) override;
    void cellClicked(int rowNumber, int columnId, const juce::MouseEvent& e) override;
    void cellDoubleClicked(int rowNumber, int columnId, const juce::MouseEvent& e) override;

    void timerCallback() noexcept override;

private:
    // Audio engine
    PlayerAudio playerAudioA;
    PlayerAudio playerAudioB;
    juce::MixerAudioSource mixerSource;

    // GUI Components
    std::unique_ptr<DeckComponent> deckA;
    std::unique_ptr<DeckComponent> deckB;
    std::unique_ptr<MixerComponent> mixer;

    // Playlist UI - UPDATED BUTTONS
    juce::TableListBox playlistTable;
    juce::TextButton addTracksButton{ "Add Tracks" };
    juce::TextButton removeTrackButton{ "Remove" };
    juce::TextButton clearPlaylistButton{ "Clear All" };
    juce::TextButton previousTrackButton{ "Previous" };
    juce::TextButton nextTrackButton{ "Next" };

    // Playlist data
    juce::Array<juce::File> playlist;
    int currentPlaylistIndex = -1;  // Track current playing track

    // Audio format management
    juce::AudioFormatManager formatManager;
    juce::AudioThumbnailCache thumbnailCache{ 10 };
    juce::AudioThumbnail thumbnailA{ 512, formatManager, thumbnailCache };
    juce::AudioThumbnail thumbnailB{ 512, formatManager, thumbnailCache };

    std::unique_ptr<juce::FileChooser> fileChooser;

    // Helper methods
    void updateMixerLevels();
    void handleSoloState();
    void syncDecks();
    void loadTrackToDeck(int playlistIndex, bool deckA);
    void addFileToPlaylist(const juce::File& file);  // NEW: Add single file
    void loadPreviousTrack();  // NEW: Load previous from playlist
    void loadNextTrack();      // NEW: Load next from playlist
};