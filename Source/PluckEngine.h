/*
  ==============================================================================
    PluckEngine.h
    Enhanced plucked string synthesis with multiple excitation modes,
    body resonance, pickup position, and pluck position.
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthEngines.h"
#include <array>
#include <vector>

class PluckEngine : public ISynthEngine
{
public:
    static constexpr int MAX_VOICES = 8;
    static constexpr int MAX_STRINGS = 6;
    
    // Excitation modes - dramatically different attack characters
    enum class ExcitationMode {
        Noise = 0,      // Classic KS noise burst (guitar-like)
        Impulse,        // Sharp impulse (harpsichord-like)
        Sawtooth,       // Sawtooth wave (bowed string init)
        Triangle,       // Softer triangle (harp-like)
        Hammer          // Shaped hammer strike (piano-like)
    };
    
    PluckEngine();
    ~PluckEngine() override = default;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void reset() override;
    
    float processSample(double phase, double frequency, float velocity) override;
    void processSampleStereo(double phase, double frequency, float velocity,
                             float& leftOut, float& rightOut) override;
    
    void noteOn(int midiNote, float velocity) override;
    void noteOff(int midiNote) override;
    
    void updateParameters(juce::AudioProcessorValueTreeState& apvts) override;
    
    bool hasActiveVoices() const {
        for (const auto& v : voices)
            if (v.active) return true;
        return false;
    }

private:
    struct PluckString {
        std::vector<float> delayLine;
        int writePos = 0;
        int length = 100;
        float feedback = 0.998f;
        float prevOut = 0.0f;
        float lpState = 0.0f;       // Tunable lowpass state
        float lpCoeff = 0.5f;       // Lowpass coefficient
        float allpassState = 0.0f;
        float allpassCoeff = 0.0f;
        float pickupMix = 0.0f;
        int pickupOffset = 0;
        float dcBlockState = 0.0f;  // DC blocker
        bool active = false;
        
        void init(int maxLen) {
            delayLine.resize(maxLen, 0.0f);
            writePos = 0;
            prevOut = 0.0f;
            lpState = 0.0f;
            allpassState = 0.0f;
            dcBlockState = 0.0f;
            active = false;
        }
        
        void excite(int len, float amplitude, ExcitationMode mode, 
                    float brightness, float pluckPos, float fb, 
                    float stiffness, float pickupPos, juce::Random& rng);
        
        float tick();
    };
    
    struct Voice {
        bool active = false;
        bool releasing = false;
        int midiNote = 60;
        float velocity = 0.0f;
        std::array<PluckString, MAX_STRINGS> strings;
        int numStrings = 3;
        int attackSamples = 0;
        float attackNoiseLevel = 0.0f;
        juce::ADSR adsr;
    };
    
    std::array<Voice, MAX_VOICES> voices;
    
    // Body resonance filter (2-pole bandpass)
    struct BodyResonator {
        float freq = 200.0f;
        float q = 2.0f;
        float gain = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
        float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f;
        float a1 = 0.0f, a2 = 0.0f;
        
        void setParams(float f, float qVal, float g, double sr);
        float process(float in);
        void reset() { z1 = z2 = 0.0f; }
    };
    
    // Multiple body resonances for realistic guitar
    BodyResonator bodyFilter1, bodyFilter2, bodyFilter3, bodyFilter4;
    
    double sampleRate = 44100.0;
    float masterLevel = 0.8f;
    
    // Parameters
    float paramBrightness = 0.6f;
    float paramDamping = 0.996f;
    float paramDetune = 0.1f;
    float paramAttackNoise = 0.3f;
    float paramStereoWidth = 0.5f;
    float paramStiffness = 0.0f;
    
    // New parameters
    ExcitationMode paramExciteMode = ExcitationMode::Noise;
    float paramPluckPosition = 0.5f;    // 0=bridge, 1=middle
    float paramPickupPosition = 0.25f;  // Where we "listen"
    int paramStringCount = 3;
    float paramBodyResonance = 0.0f;    // Body filter amount
    float paramBodyFreq = 200.0f;       // Body resonance frequency
    
    juce::ADSR::Parameters adsrParams;
    juce::Random random;
    
    int findFreeVoice();
    int findVoiceForNote(int note);
};
