/*
  ==============================================================================
    EffectsProcessor.h
    Professional Grade Effects Chain
    - StateVariableTPTFilter (12dB/oct)
    - Pro Delay with Ping-Pong, HP Filter, Saturation, Modulation
    - Stereo Chorus with 90° phase offset
    - Parameter Smoothing (no zipper noise)
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

class EffectsProcessor
{
public:
    EffectsProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void reset();
    void updateParameters(juce::AudioProcessorValueTreeState& apvts);
    void processBlock(juce::AudioBuffer<float>& buffer);
    void processSample(float& left, float& right);

private:
    // Linear interpolation for smooth delay/chorus reads
    float getInterpolatedSample(const std::vector<float>& buffer, float pos);
    
    // Soft saturation for analog warmth
    float softClip(float x);

    double sampleRate = 44100.0;

    // --- Filter (JUCE DSP StateVariableTPTFilter - 12dB/oct) ---
    juce::dsp::StateVariableTPTFilter<float> filterL, filterR;
    juce::LinearSmoothedValue<float> filterCutoff { 20000.0f };

    // --- LFO (Tremolo) with smoothing ---
    juce::LinearSmoothedValue<float> lfoRate { 1.0f };
    juce::LinearSmoothedValue<float> lfoDepth { 0.0f };
    double lfoPhase = 0.0;

    // --- Stereo Chorus with interpolation ---
    std::vector<float> chorusBufferL, chorusBufferR;
    int chorusWritePos = 0;
    juce::LinearSmoothedValue<float> chorusDepth { 0.0f };
    juce::LinearSmoothedValue<float> chorusRate { 0.0f };
    double chorusPhase = 0.0;

    // --- PRO DELAY ---
    std::vector<float> delayBufferL, delayBufferR;
    int delayWritePos = 0;
    juce::LinearSmoothedValue<float> smoothDelayTime { 0.5f };
    juce::LinearSmoothedValue<float> delayMix { 0.0f };
    juce::LinearSmoothedValue<float> delayFeedback { 0.0f };
    
    // Delay feedback filters (high-pass to prevent mud, low-pass for warmth)
    juce::dsp::StateVariableTPTFilter<float> delayHPFilterL, delayHPFilterR;
    juce::dsp::StateVariableTPTFilter<float> delayLPFilterL, delayLPFilterR;
    
    // Delay modulation (tape wobble)
    double delayModPhase = 0.0;
    float delayModDepth = 0.002f;  // 2ms max wobble
    float delayModRate = 0.5f;     // 0.5 Hz wobble
    
    // Ping-pong state
    bool pingPongEnabled = false;
    float lastDelayOutL = 0.0f;
    float lastDelayOutR = 0.0f;
    
    // Effect enable toggles
    bool filterEnabled = true;
    bool lfoEnabled = true;
    bool chorusEnabled = true;
    bool delayEnabled = true;
    bool reverbEnabled = true;

    // --- Reverb ---
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    juce::LinearSmoothedValue<float> reverbMix { 0.0f };
};
