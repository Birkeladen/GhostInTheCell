/*
  ==============================================================================
    SubtractiveSynthEngine.h
    
    Classic subtractive synthesis engine.
    Features:
    - Multiple oscillator waveforms (Sine, Saw, Square, Triangle)
    - Second oscillator with mix
    - Unison with JP-8000 style detune
    - FM synthesis
    - Ring modulation
    - Wavefold
    - Moog-style ladder filter
    - Distortion, bitcrush, sample rate reduction
    - LFO modulation
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthEngines.h"
#include "MoogLadderFilter.h"

class SubtractiveSynthEngine : public ISynthEngine
{
public:
    SubtractiveSynthEngine();
    ~SubtractiveSynthEngine() override = default;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void reset() override;
    
    float processSample(double phase, double frequency, float velocity) override;
    void processSampleStereo(double phase, double frequency, float velocity,
                             float& leftOut, float& rightOut) override;
    
    void noteOn(int midiNote, float velocity) override;
    void noteOff(int midiNote) override;
    
    void updateParameters(juce::AudioProcessorValueTreeState& apvts) override;
    
    // Filter envelope needs to be advanced externally
    void setFilterEnvelopeValue(float value) { filterEnvValue = value; }
    
    // Pitch envelope for 808-style kicks
    void setPitchEnvelopeValue(float value) { pitchEnvValue = value; }

private:
    double sampleRate = 44100.0;
    juce::Random random;
    
    // Current note state
    double currentAngle = 0.0;
    double angleDelta = 0.0;
    double frequency = 440.0;
    float level = 0.0f;
    
    // Oscillator parameters
    int oscType = 1;        // 0=Sine, 1=Saw, 2=Square, 3=Triangle
    int osc2Type = 1;
    float oscMix = 0.5f;
    float detune = 0.0f;
    
    // Unison
    int unisonVoiceCount = 1;
    float unisonSpread = 0.2f;
    
    // FM
    float fmAmount = 0.0f;
    float fmRatio = 1.0f;
    double fmPhase = 0.0;
    
    // Ring mod
    float ringModAmount = 0.0f;
    double ringModPhase = 0.0;
    
    // Wavefold
    float wavefoldAmount = 0.0f;
    
    // Filter
    MoogLadderFilter moogFilter;
    float filterCutoff = 2000.0f;
    float filterResonance = 0.5f;
    float filterEnvAmount = 0.5f;
    float filterEnvValue = 0.0f;
    
    // Pitch envelope (for 808 kicks)
    float pitchEnvAmount = 0.0f;    // Semitones to drop
    float pitchEnvValue = 0.0f;     // Current envelope value (0-1)
    float pitchEnvDecay = 0.05f;    // Decay time in seconds
    float pitchEnvPhase = 0.0f;     // Internal envelope phase
    
    // Distortion
    float drive = 0.0f;
    float bitcrush = 16.0f;
    float sampleRateReduction = 1.0f;
    int saturationType = 0;
    
    // Sample rate reduction state
    float lastCrushedSample = 0.0f;
    int sampleRateCounter = 0;
    
    // LFO
    float lfoRate = 5.0f;
    float lfoDepth = 0.0f;
    int lfoTarget = 1;  // 0=Pitch, 1=Filter, 2=Volume, 3=FM, 4=Wavefold
    double lfoPhase = 0.0;
    
    // Analog character (chaos is used, others reserved for future use)
    float randomPitch = 0.0f;   // TODO: Implement random pitch variation
    float analogDrift = 0.0f;   // TODO: Implement slow pitch drift
    float chaosAmount = 0.0f;
    double chaosPhase = 0.0;
    
    // JP-8000 detune values
    static constexpr float jp8000Detune[7] = {
        -0.11002313f, -0.06288439f, -0.01952356f, 0.0f,
         0.01991221f,  0.06216538f,  0.10745242f
    };
    
    static constexpr float jp8000Pan[7] = {
        -1.0f, -0.66f, -0.33f, 0.0f, 0.33f, 0.66f, 1.0f
    };
    
    // Per-voice phase tracking for proper unison
    double unisonPhases[7] = {0.0};
    
    // Internal methods
    float getOscillatorSample(int type, double phase);
    float applyUnison(double basePhase);
    void applyUnisonStereo(double basePhase, float& leftOut, float& rightOut);
    float applyFM(float sample);
    float applyRingMod(float sample);
    float applyWavefold(float sample);
    float applyDistortion(float sample);
    float applyBitcrush(float sample);
    float applySampleRateReduction(float sample);
    float applySaturation(float sample);
    float getLfoValue();
};

