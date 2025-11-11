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
    
    // Also implement the double version to avoid it being hidden
    using juce::SynthesiserVoice::renderNextBlock;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock, int numChannels);

    // Quick toggle to bypass heavy effects for debugging/temporary builds
    void setBypassEffects(bool shouldBypass) 
    { 
        bypassEffects = shouldBypass; 
    }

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
    juce::dsp::ProcessorChain<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Filter<float>> pitchEQChain;
    
    // ===== NEW SYNTHESIS FEATURES =====
    // Unison voices
    struct UnisonVoice {
        double phase = 0.0;
        double detune = 0.0;
        double panPosition = 0.0;
    };
    std::vector<UnisonVoice> unisonVoices;
    
    // FM synthesis
    double fmPhase = 0.0;
    double fmAngleDelta = 0.0;
    
    // Ring modulation
    double ringModPhase = 0.0;
    
    // Wavetable
    std::vector<float> wavetable;
    void initializeWavetable();
    
    // Bitcrusher state
    float lastCrushedSample = 0.0f;
    int sampleRateCounter = 0;
    
    // Reverb
    juce::dsp::Reverb reverb;
    juce::dsp::Reverb::Parameters reverbParams;
    
    // Chorus
    juce::dsp::Chorus<float> chorus;
    
    // Granular buffer
    std::vector<float> granularBuffer;
    int granularWritePos = 0;
    int granularGrainPos = 0;
    int granularGrainLength = 0;
    
    // Reverse buffer
    std::vector<float> reverseBuffer;
    int reverseWritePos = 0;
    
    // Hammond B3 organ - Complete implementation
    float keyClickEnvelope = 0.0f;
    int keyClickCounter = 0;
    std::vector<float> leakagePhases;
    std::vector<float> drawbarPhases; // Individual phases for each drawbar
    std::vector<float> drawbarDetunes; // Subtle random detune per harmonic
    
    // Chorus/Vibrato Scanner
    struct ScannerTap {
        float phase = 0.0f;
        float phaseOffset = 0.0f;
    };
    std::vector<ScannerTap> scannerTaps;
    float scannerPhase = 0.0f;
    
    // Rotary Speaker (Leslie)
    struct RotarySpeaker {
        float hornPhase = 0.0f;
        float drumPhase = 0.0f;
        float hornSpeed = 0.0f; // Current speed (for acceleration)
        float drumSpeed = 0.0f;
        float targetHornSpeed = 0.0f;
        float targetDrumSpeed = 0.0f;
        std::vector<float> hornDelayBuffer;
        std::vector<float> drumDelayBuffer;
        int hornWritePos = 0;
        int drumWritePos = 0;
    };
    RotarySpeaker rotary;
    
    // Preamp/Amp character
    float dcBlockerX1 = 0.0f;
    float dcBlockerY1 = 0.0f;
    float highShelfX1 = 0.0f;
    float highShelfY1 = 0.0f;

    float getOscillatorSample();
    float getGhostlyModulation(float ghostIntensity);
    float applySpectralEffects(float sample, float ghostIntensity);

    // New helpers
    float getNoiseSample(); // White noise source
    void updatePitchEQ(double baseFreq); // Configure peak filters at fundamental + harmonics
    
    // ===== NEW SYNTHESIS HELPERS =====
    float getOscillator2Sample(int oscType);
    float applyUnison(float basePhase, int unisonVoices, float spread);
    void applyUnisonStereo(float basePhase, int unisonVoices, float spread, float& leftOut, float& rightOut);
    float applyFM(float carrierSample, float fmAmount, float fmRatio);
    float applyRingMod(float sample, float amount);
    float applyWavefold(float sample, float amount);
    float getWavetableSample(float position);
    float applyDistortion(float sample, float drive);
    float applyBitcrush(float sample, float bits);
    float applySampleRateReduction(float sample, float reduction);
    float applySaturation(float sample, int type);
    void applyReverb(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void applyDelay(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    void applyChorus(juce::AudioBuffer<float>& buffer, int startSample, int numSamples);
    float applyShimmer(float sample);
    float applySpectralBlur(float sample, float amount);
    float applyGranular(float sample, float amount);
    float applyFormantShift(float sample, float shift);
    float applyReverse(float sample, float mix);
    
    // Hammond B3 Complete Implementation
    float generateHammondDrawbars();
    void initializeHammondB3();
    float applyChorusVibrato(float sample, int mode);
    void processRotarySpeaker(float& leftSample, float& rightSample, bool isFast);
    float applyPreampSaturation(float sample, float drive);
    float applyHighCut(float sample);
    float applyLowCut(float sample);

};
