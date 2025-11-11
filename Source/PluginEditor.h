#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "CustomLookAndFeel.h"

class MoogVSTAudioProcessorEditor : public juce::AudioProcessorEditor,
                                     private juce::Timer
{
public:
    MoogVSTAudioProcessorEditor(MoogVSTAudioProcessor&);
    ~MoogVSTAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;

private:
    MoogVSTAudioProcessor& audioProcessor;
    MoogLookAndFeel moogLookAndFeel;

    // MIDI Keyboard
    juce::MidiKeyboardState keyboardState;
    juce::MidiKeyboardComponent keyboardComponent;

    // UI Components
    // Preset selector
    juce::ComboBox presetSelector;
    juce::Label presetLabel;
    juce::TextButton savePresetButton;
    
    // THE ONE KNOB
    juce::Slider ghostIntensitySlider;
    juce::Label ghostIntensityLabel;

    // Drop shadow / glow effects owned by the editor so we can share them across components
    std::unique_ptr<juce::DropShadowEffect> knobShadowEffect;
    std::unique_ptr<juce::GlowEffect> glowEffect;

    // Image sequence for ghost animation
    std::vector<juce::Image> ghostFrames;
    int currentFrame = 0;
    bool framesLoaded = false;
    bool idleReverse = false; // For ping-pong idle animation
    bool isSinging = false;
    bool wasSinging = false; // Track previous singing state
    int transitionFrameDelay = 0; // Counter to slow down transitions

    // UI background and layer images
    juce::Image backgroundImage;
    juce::Image barsImage;
    juce::Image spectrumImage;

    // Add inTransition to private members for paint access
    bool getInTransition() const { return inTransition; }

    // Attachment
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ghostIntensityAttachment;

    // Ghost state
    double currentIntensity = 0.0;
    juce::String currentEmotion = "sad";
    juce::String previousEmotion = "sad";
    bool inTransition = false;

    // Knob snap animation
    bool isSnapping = false;
    float snapTargetValue = 0.0f;
    float snapStartValue = 0.0f;
    float snapProgress = 0.0f;

    void updateGhostAnimation(float intensity, float audioLevel);
    void updateFramePlayback();
    juce::String getEmotionFromIntensity(float intensity);
    float getAudioLevel();
    void refreshPresetList();

    // Timer for animation
    void timerCallback() override;
    int animationFrame = 0;

    // Audio level detection
    float currentAudioLevel = 0.0f;
    float audioLevelSmoothed = 0.0f;
    float singingDarkness = 0.0f; // Smooth darkness when singing (0.0 to 1.0)
    static constexpr float SINGING_THRESHOLD = 0.5f; // Volume threshold for singing
    static constexpr float SINGING_RELEASE_THRESHOLD = 0.2f; // Lower threshold to stop singing

    // FFT for spectrogram
    static constexpr int fftOrder = 10;
    static constexpr int fftSize = 1 << fftOrder; // 1024
    juce::dsp::FFT forwardFFT;
    juce::dsp::WindowingFunction<float> window;

    float fftData[2 * fftSize];
    float scopeData[fftSize / 2];
    int nextFFTBlockReady = 0;

    void pushNextSampleIntoFifo(float sample);
    void drawNextFrameOfSpectrum();

    // Terminal text animation
    juce::String currentTerminalText;
    juce::String currentOutputText;
    int terminalCharIndex = 0;
    int terminalFrameCounter = 0;
    int currentPromptIndex = 0;
    bool showingOutput = false;
    int outputWaitCounter = 0;

    struct TerminalCommand {
        juce::String command;
        juce::String output;
    };

    std::vector<TerminalCommand> ghostCommands = {
        {"R.L.S:~$ ghost -s", "> STATUS: ACTIVE | FREQ: 432Hz"},
        {"R.L.S:~$ scan", "> 3 ENTITIES DETECTED"},
        {"R.L.S:~$ ecto -l", "> LEVELS: 87% | STABLE"},
        {"R.L.S:~$ haunt", "> HAUNTING MODE: ENABLED"},
        {"R.L.S:~$ spirit -c", "> CONNECTION ESTABLISHED"},
        {"R.L.S:~$ osc -p", "> PHANTOM OSC: ONLINE"},
        {"R.L.S:~$ wave -a", "> ANALYZING ETHEREAL WAVEFORM..."}
    };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MoogVSTAudioProcessorEditor)
};
