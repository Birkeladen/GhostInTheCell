/*
  ==============================================================================
    SynthEngines.h
    
    Common interface for different synthesis engines.
    Presets can select which engine to use.
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// Engine types that presets can select
enum class SynthEngineType
{
    Subtractive = 0,    // Classic subtractive synth (oscillators + filter)
    HammondB3,          // Hammond B3 organ (drawbars + leslie)
    Hybrid,             // Mix of both
    NumEngines
};

// Base interface for synthesis engines
class ISynthEngine
{
public:
    virtual ~ISynthEngine() = default;
    
    virtual void prepareToPlay(double sampleRate, int samplesPerBlock) = 0;
    virtual void reset() = 0;
    
    // Generate a single sample (mono)
    virtual float processSample(double phase, double frequency, float velocity) = 0;
    
    // Generate stereo output
    virtual void processSampleStereo(double phase, double frequency, float velocity,
                                     float& leftOut, float& rightOut) = 0;
    
    // Called when note starts/stops
    virtual void noteOn(int midiNote, float velocity) = 0;
    virtual void noteOff(int midiNote) = 0;
    
    // Update parameters from APVTS
    virtual void updateParameters(juce::AudioProcessorValueTreeState& apvts) = 0;
};

