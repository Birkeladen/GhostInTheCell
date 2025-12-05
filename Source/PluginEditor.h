#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "StoneKnobLookAndFeel.h"
#include "CarvedLabelLookAndFeel.h"
#include "GhostAnimation.h"
#include "SlimeAnimation.h"
#include "TVPresetSelector.h"
#include "LeverComponent.h"
#include "RotatedImageComponent.h"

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

    // MIDI Keyboard
    juce::MidiKeyboardState keyboardState;
    juce::MidiKeyboardComponent keyboardComponent;

    // UI Components
    // Preset selector
    juce::ComboBox presetSelector;
    juce::Label presetLabel;
    juce::TextButton savePresetButton;
    // Lever to open TV Preset Selector
    LeverComponent presetLever;
    RotatedImageComponent pullMeDaddyImage;
    juce::ImageComponent titleImage;
    
    // TV Preset Selector overlay
    TVPresetSelector tvPresetSelector;
    
    // THE ONE KNOB
    juce::Slider ghostIntensitySlider;
    juce::Label ghostIntensityLabel;

    // Reverb controls
    juce::Slider reverbMixSlider;
    juce::Slider reverbSizeSlider;
    juce::Slider reverbDecaySlider;
    juce::Slider reverbPredelaySlider;
    juce::Slider reverbDampingSlider;
    juce::Slider reverbWidthSlider;
    
    juce::Label reverbMixLabel;
    juce::Label reverbSizeLabel;
    juce::Label reverbDecayLabel;
    juce::Label reverbPredelayLabel;
    juce::Label reverbDampingLabel;
    juce::Label reverbWidthLabel;
    juce::Label reverbSectionLabel;
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbMixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbSizeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbDecayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbPredelayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbDampingAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> reverbWidthAttachment;
    
    // Filter controls
    juce::Slider filterCutoffSlider, filterResonanceSlider;
    juce::Label filterCutoffLabel, filterResonanceLabel, filterSectionLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterCutoffAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> filterResonanceAttachment;
    
    // ADSR controls
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel, adsrSectionLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attackAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sustainAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> releaseAttachment;
    
    // LFO controls
    juce::Slider lfoRateSlider, lfoDepthSlider;
    juce::Label lfoRateLabel, lfoDepthLabel, lfoSectionLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoRateAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lfoDepthAttachment;
    
    // Delay controls
    juce::Slider delayMixSlider, delayTimeSlider, delayFeedbackSlider;
    juce::Label delayMixLabel, delayTimeLabel, delayFeedbackLabel, delaySectionLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delayMixAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delayTimeAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> delayFeedbackAttachment;
    
    // Chorus controls
    juce::Slider chorusDepthSlider, chorusRateSlider;
    juce::Label chorusDepthLabel, chorusRateLabel, chorusSectionLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusDepthAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> chorusRateAttachment;
    
    // Volume control
    juce::Slider volumeSlider;
    juce::Label volumeLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> volumeAttachment;
    
    // Effect toggle buttons (simple toggles with stone hole indicator)
    juce::ToggleButton reverbToggle { "Reverb" };
    juce::ToggleButton filterToggle { "Filter" };
    juce::ToggleButton lfoToggle { "LFO" };
    juce::ToggleButton delayToggle { "Delay" };
    juce::ToggleButton chorusToggle { "Chorus" };
    
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> reverbToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> filterToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> lfoToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> delayToggleAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> chorusToggleAttachment;
    
    // Custom LookAndFeel for knobs using button images
    StoneKnobLookAndFeel masterKnobLookAndFeel { StoneKnobLookAndFeel::KnobSize::Master };
    StoneKnobLookAndFeel secondaryKnobLookAndFeel { StoneKnobLookAndFeel::KnobSize::Secondary };
    StoneKnobLookAndFeel tertiaryKnobLookAndFeel { StoneKnobLookAndFeel::KnobSize::Tertiary };
    StoneKnobLookAndFeel smallKnobLookAndFeel { StoneKnobLookAndFeel::KnobSize::Small };
    StoneKnobLookAndFeel tinyKnobLookAndFeel { StoneKnobLookAndFeel::KnobSize::Tiny };
    
    // Carved stone label look and feel
    DeepCarvedLabelLookAndFeel carvedLabelLookAndFeel;
    
    // Custom font
    juce::Font creepsterFont;

    // Drop shadow / glow effects owned by the editor so we can share them across components
    std::unique_ptr<juce::DropShadowEffect> knobShadowEffect;
    std::unique_ptr<juce::GlowEffect> glowEffect;
    std::unique_ptr<juce::GlowEffect> titleGlowEffect;
    float titleGlowIntensity = 0.0f;  // Smooth interpolation for title glow

    // Animation handlers (own the frame data)
    GhostAnimation ghostAnimation;
    SlimeAnimation slimeAnimation;

    // Animation state (kept in editor for now, will migrate to animation classes later)
    int currentFrame = 0;
    bool framesLoaded = false;
    bool idleReverse = false;
    bool isSinging = false;
    bool wasSinging = false;
    int transitionFrameDelay = 0;
    int slimeCurrentFrame = 0;
    int slimeCurrentFrameRight = 0;
    bool slimeFramesLoaded = false;
    double currentIntensity = 0.0;
    juce::String currentEmotion = "sad";
    juce::String previousEmotion = "sad";
    bool inTransition = false;
    float audioLevelSmoothed = 0.0f;
    static constexpr float SINGING_THRESHOLD = 0.5f;
    static constexpr float SINGING_RELEASE_THRESHOLD = 0.2f;

    void updateGhostAnimation(float intensity, float audioLevel);
    void updateFramePlayback();
    juce::String getEmotionFromIntensity(float intensity);

    // UI background and layer images
    juce::Image backgroundImage;
    juce::Image barsImage;
    juce::Image spectrumImage;

    // Attachment
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> ghostIntensityAttachment;

    // Knob snap animation
    bool isSnapping = false;
    float snapTargetValue = 0.0f;
    float snapStartValue = 0.0f;
    float snapProgress = 0.0f;

    float getAudioLevel();
    void refreshPresetList();

    // Timer for animation
    void timerCallback() override;
    int animationFrame = 0;

    // Audio level detection
    float singingDarkness = 0.0f; // Smooth darkness when singing (0.0 to 1.0)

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
    
    // Debug engine display
    juce::Label engineDebugLabel;
    void updateEngineDebugLabel();
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MoogVSTAudioProcessorEditor)
};
