/*
  ==============================================================================
    Moog-Style VST Synthesizer

    A vintage Moog-inspired subtractive synthesizer plugin featuring:
    - 3 oscillator waveforms (Sine, Saw, Square)
    - Resonant low-pass filter
    - ADSR envelope
    - 8-voice polyphony
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "EffectsProcessor.h"
#include "PinkNoiseEngine.h"

class MoogVSTAudioProcessor : public juce::AudioProcessor
{
public:
    MoogVSTAudioProcessor();
    ~MoogVSTAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getValueTreeState() { return apvts; }
    juce::MidiMessageCollector& getMidiMessageCollector() { return midiCollector; }

    // Audio buffer for visualization
    juce::AudioBuffer<float>& getVisualizationBuffer() { return visualizationBuffer; }
    
    // Preset management
    void loadPreset(const juce::File& presetFile);
    void savePreset(const juce::File& presetFile);
    juce::Array<juce::File> getAvailablePresets();
    juce::File getPresetsFolder();
    
    // Mood system
    void applyMoodOverrides(const juce::String& moodName);
    void checkAndApplyMood();

private:
    juce::AudioBuffer<float> visualizationBuffer;
    juce::Synthesiser synth;
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiMessageCollector midiCollector;
    
    // Global effects processor (Delay, Chorus, Reverb - applied AFTER all voices)
    EffectsProcessor globalEffects;
    
    // Pink noise hybrid processor (activated by intensity modes: happy/angry)
    PinkNoiseEngine pinkNoiseEngine;
    
public:
    // Access to pink noise engine for note events
    PinkNoiseEngine& getPinkNoiseEngine() { return pinkNoiseEngine; }
    
private:

    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    // Mood system storage
    juce::File currentPresetFile;
    std::unique_ptr<juce::XmlElement> currentPresetXml;
    float lastGhostIntensity = -1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MoogVSTAudioProcessor)
};
