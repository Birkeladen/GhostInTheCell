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

private:
    juce::AudioBuffer<float> visualizationBuffer;
    juce::Synthesiser synth;
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiMessageCollector midiCollector;
    
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MoogVSTAudioProcessor)
};
