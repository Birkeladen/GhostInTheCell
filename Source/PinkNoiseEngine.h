/*
  ==============================================================================
    PinkNoiseEngine.h
    
    GOD-TIER PINK NOISE ENGINE - Psychoacoustic Texture Generator
    
    Three "Secret Sauce" Layers with PROPER DSP:
    
    1. GHOST CHORD - Fractional delay tuned resonators (perfectly in tune!)
    2. SPARKLE - Stereo ping-pong granular shimmer  
    3. NOSTALGIA - Modulated delay line for REAL tape pitch wobble
    4. DIFFUSION - All-pass filters for smooth, professional sound
       
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>

class PinkNoiseEngine
{
public:
    enum class IntensityState { Sad, Happy, Angry };
    
    PinkNoiseEngine();
    ~PinkNoiseEngine() = default;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void reset();
    void updateParameters(juce::AudioProcessorValueTreeState& apvts);
    void processBlock(juce::AudioBuffer<float>& buffer);
    
    void noteOn(int midiNote, float velocity);
    void noteOff(int midiNote);
    
    bool isActive() const { return currentIntensity != IntensityState::Sad; }
    
    static void addParameters(std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params);

private:
    double sampleRate = 44100.0;
    int maxBlockSize = 512;
    IntensityState currentIntensity = IntensityState::Sad;
    
    //==========================================================================
    // VOSS-McCARTNEY PINK NOISE GENERATOR
    //==========================================================================
    struct VossGenerator
    {
        static constexpr int numRows = 16;
        std::array<float, numRows> rows{};
        float total = 0.0f;
        juce::Random rng;
        
        void reset();
        void setSeed(int seed);
        float next();
    };
    
    VossGenerator vossL, vossR;
    
    //==========================================================================
    // LAYER 1: GHOST CHORD - FRACTIONAL DELAY Tuned Resonators
    //==========================================================================
    static constexpr int MAX_RESONATORS = 12;
    
    struct CombResonator
    {
        std::vector<float> buffer;
        int writePos = 0;
        float frequency = 440.0f;
        float feedback = 0.85f;
        float lastSample = 0.0f;     // For damping
        double currentSampleRate = 44100.0;
        bool active = false;
        
        void prepare(int maxDelay, double sr);
        void reset();
        void setFrequency(float freq);
        float process(float input);  // Uses FRACTIONAL delay!
    };
    
    std::array<CombResonator, MAX_RESONATORS> resonatorsL;
    std::array<CombResonator, MAX_RESONATORS> resonatorsR;
    int activeResonators = 0;
    
    //==========================================================================
    // LAYER 2: SPARKLE - STEREO Granular Shimmer (Ping-Pong)
    //==========================================================================
    struct StereoGrainCloud
    {
        std::vector<float> bufferL;  // Separate L/R buffers!
        std::vector<float> bufferR;
        int writePos = 0;
        int bufferSize = 0;
        
        static constexpr int NUM_GRAINS = 16;  // More grains for grander shimmer
        struct Grain {
            float readPos = 0.0f;
            float pitch = 2.0f;
            float pan = 0.0f;
            float amplitude = 0.0f;
            int samplesRemaining = 0;
            int grainSize = 256;
            bool sourceIsLeft = true;  // Ping-pong: which channel to read
        };
        std::array<Grain, NUM_GRAINS> grains;
        int nextGrain = 0;
        int samplesSinceLastGrain = 0;
        int grainInterval = 512;
        
        juce::Random rng;
        
        void prepare(int maxSize, double sr);
        void reset();
        void write(float sampleL, float sampleR);  // Stereo write!
        void triggerGrain(double sr);
        void process(float& outL, float& outR);
    };
    
    StereoGrainCloud sparkleCloud;
    
    //==========================================================================
    // LAYER 3: NOSTALGIA - MODULATED DELAY LINE (Real Tape Wobble!)
    //==========================================================================
    struct TapeDelay
    {
        std::vector<float> buffer;
        int writePos = 0;
        int bufferSize = 0;
        float baseDelay = 100.0f;    // Base delay in samples
        
        void prepare(int maxSize);
        void reset();
        void write(float sample);
        float readWithModulation(float modAmount);  // Fractional read with LFO
    };
    
    TapeDelay tapeDelayL, tapeDelayR;
    double wowPhase = 0.0;
    double flutterPhase = 0.0;
    float wowDepth = 0.002f;
    float flutterDepth = 0.001f;
    float currentVelocity = 0.0f;
    float bitcrushAmount = 0.0f;
    int sampleHoldCounter = 0;
    float lastCrushedSample = 0.0f;
    
    //==========================================================================
    // DIFFUSION - All-Pass Filters for Smooth Sound
    //==========================================================================
    struct AllPassFilter
    {
        std::vector<float> buffer;
        int writePos = 0;
        int delaySamples = 113;
        float feedback = 0.5f;
        
        void prepare(int delay);
        void reset();
        float process(float input);
    };
    
    // 4 all-pass filters per channel for diffusion
    std::array<AllPassFilter, 4> diffusionL;
    std::array<AllPassFilter, 4> diffusionR;
    
    //==========================================================================
    // ANGRY MODE FILTER - Tames the harshness
    //==========================================================================
    struct OnePoleFilter
    {
        float z1 = 0.0f;
        float coeff = 0.5f;
        
        void reset() { z1 = 0.0f; }
        void setCutoff(float normalizedFreq)  // 0-1 range, 1 = Nyquist
        {
            coeff = std::exp(-2.0f * 3.14159f * normalizedFreq);
        }
        float processLowPass(float input)
        {
            z1 = input * (1.0f - coeff) + z1 * coeff;
            return z1;
        }
    };
    
    OnePoleFilter angryFilterL, angryFilterR;
    float angryFilterCutoff = 1.0f;  // 1.0 = wide open, lower = darker
    
    //==========================================================================
    // ENVELOPE & DYNAMICS
    //==========================================================================
    float inputEnvelope = 0.0f;
    float envAttack = 0.0f;
    float envRelease = 0.0f;
    
    //==========================================================================
    // PARAMETERS
    //==========================================================================
    juce::LinearSmoothedValue<float> smoothBlend{0.0f};
    juce::LinearSmoothedValue<float> smoothGhost{0.5f};
    juce::LinearSmoothedValue<float> smoothSparkle{0.3f};
    juce::LinearSmoothedValue<float> smoothNostalgia{0.2f};
    
    //==========================================================================
    // OUTPUT
    //==========================================================================
    juce::dsp::Limiter<float> limiter;
    juce::AudioBuffer<float> workBuffer;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PinkNoiseEngine)
};
