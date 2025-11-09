#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "MoogLadderFilter.h"

class SynthVoice : public juce::SynthesiserVoice
{
public:
    SynthVoice(juce::AudioProcessorValueTreeState& apvts);
    
    bool canPlaySound(juce::SynthesiserSound*) override;
    void startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override;
    void stopNote(float velocity, bool allowTailOff) override;
    void pitchWheelMoved(int newPitchWheelValue) override;
    void controllerMoved(int controllerNumber, int newControllerValue) override;
    void renderNextBlock(juce::AudioBuffer<float>&, int startSample, int numSamples) override;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock, int numChannels);

    // Quick toggle to bypass heavy effects for debugging/temporary builds
    void setBypassEffects(bool shouldBypass) { bypassEffects = shouldBypass; }

private:
    juce::AudioProcessorValueTreeState& apvts;
    
    double currentAngle = 0.0;
    double angleDelta = 0.0;
    double level = 0.0;
    double frequency = 0.0;
    double sampleRate = 44100.0;
    
    // Amp envelope
    juce::ADSR ampAdsr;
    juce::ADSR::Parameters ampAdsrParams;
    
    // Filter envelope
    juce::ADSR filterAdsr;
    juce::ADSR::Parameters filterAdsrParams;
    
    // Moog ladder filter
    MoogLadderFilter moogFilter;

    // Bypass flag: when true, skip EQ/filter/spectral effects for a simple signal path
    bool bypassEffects = false;

    // INSANE MODULATION
    double lfoPhase = 0.0;
    double lfoPhase2 = 0.0;
    double chaosPhase = 0.0;
    juce::Random random;
    
    // Delay buffer for ghostly echoes
    std::vector<float> delayBuffer;
    int delayWritePos = 0;
    
    // Shimmer/pitch shift buffer
    std::vector<float> shimmerBuffer;
    int shimmerWritePos = 0;
    float shimmerReadPos = 0.0f;
    
    // Sample and hold for glitchy effects
    float sampleHoldValue = 0.0f;
    int sampleHoldCounter = 0;

    // New: Pitch EQ (peak filters to pull pitched content out of white noise)
    // 3x narrow peak filters (fundamental + two partials) + low/high shelves to attenuate other frequencies
    juce::dsp::ProcessorChain<
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Filter<float>,
        juce::dsp::IIR::Filter<float>
    > pitchEQChain;

    // New helpers
    float getNoiseSample(); // White noise source
    void updatePitchEQ(double baseFreq); // Configure peak filters at fundamental + harmonics
};
