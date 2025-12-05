/*
  ==============================================================================
    SynthVoice.h
    
    Main synthesizer voice that routes to different synthesis engines.
    The engine type is selected by presets via the SYNTH_MODE parameter.
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthEngines.h"
#include "SubtractiveSynthEngine.h"
#include "HammondB3Engine.h"
#include "PluckEngine.h"

// Forward declaration
class MoogVSTAudioProcessor;

class SynthVoice : public juce::SynthesiserVoice
{
public:
    // Engine type constants
    static constexpr int ENGINE_SUBTRACTIVE = 0;
    static constexpr int ENGINE_HAMMOND_B3 = 1;
    static constexpr int ENGINE_GRAND_PIANO = 2;
    static constexpr int ENGINE_HYBRID = 3;
    
    // Polyphony scaling (1/8 for 8 voices)
    static constexpr float POLYPHONY_SCALE = 0.125f;
    
    SynthVoice(juce::AudioProcessorValueTreeState& apvts);
    ~SynthVoice() override = default;
    
    // Set processor reference for PinkNoiseEngine access
    void setProcessorRef(MoogVSTAudioProcessor* proc) { processorRef = proc; }
    
    bool canPlaySound(juce::SynthesiserSound*) override;
    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override;
    void stopNote(float velocity, bool allowTailOff) override;
    void pitchWheelMoved(int newPitchWheelValue) override;
    void controllerMoved(int controllerNumber, int newControllerValue) override;
    void renderNextBlock(juce::AudioBuffer<float>&, int startSample, int numSamples) override;
    
    using juce::SynthesiserVoice::renderNextBlock;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock, int numChannels);

private:
    juce::AudioProcessorValueTreeState& apvts;
    MoogVSTAudioProcessor* processorRef;
    
    // Synthesis engines
    SubtractiveSynthEngine subtractiveEngine;
    HammondB3Engine hammondEngine;
    PluckEngine pluckEngine;
    
    // Current engine selection (from SYNTH_MODE parameter)
    // 0 = Subtractive, 1 = Hammond B3, 2 = Hybrid
    int currentEngineType = 0;
    
    // Voice state
    double currentAngle = 0.0;
    double angleDelta = 0.0;
    double frequency = 440.0;
    float level = 0.0f;
    double sampleRate = 44100.0;
    
    // Amp envelope
    juce::ADSR ampAdsr;
    juce::ADSR::Parameters ampAdsrParams;
    
    // Filter envelope
    juce::ADSR filterAdsr;
    juce::ADSR::Parameters filterAdsrParams;
    
    // Per-voice filter (LFO/Delay/Reverb are now global in PluginProcessor)
    juce::dsp::StateVariableTPTFilter<float> voiceFilterL, voiceFilterR;
    float filterCutoff = 20000.0f;
    float filterResonance = 0.707f;
    
    juce::Random random;
};

