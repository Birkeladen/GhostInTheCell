/*
  ==============================================================================
    HammondB3Engine.h
    
    Authentic Hammond B3 organ synthesis engine.
    Features:
    - 9 drawbar additive synthesis
    - Tonewheel simulation with key click and leakage
    - Chorus/Vibrato scanner (V1-V3, C1-C3)
    - Leslie rotary speaker simulation
    - Percussion (2nd/3rd harmonic)
  ==============================================================================
*/

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthEngines.h"

class HammondB3Engine : public ISynthEngine
{
public:
    // Hammond B3 constants
    static constexpr int NUM_DRAWBARS = 9;
    static constexpr int NUM_LEAKAGE_PHASES = 7;
    static constexpr int NUM_SCANNER_TAPS = 6;
    static constexpr float SCANNER_RATE_VIBRATO_HZ = 6.83f;  // V modes slightly slower
    static constexpr float SCANNER_RATE_CHORUS_HZ = 7.25f;   // C modes slightly faster
    static constexpr int KEY_CLICK_SAMPLES = 88;             // ~2ms at 44.1kHz
    
    HammondB3Engine();
    ~HammondB3Engine() override = default;
    
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void reset() override;
    
    float processSample(double phase, double frequency, float velocity) override;
    void processSampleStereo(double phase, double frequency, float velocity,
                             float& leftOut, float& rightOut) override;
    
    void noteOn(int midiNote, float velocity) override;
    void noteOff(int midiNote) override;
    
    void updateParameters(juce::AudioProcessorValueTreeState& apvts) override;

private:
    double sampleRate = 44100.0;
    juce::Random random;
    
    // Current note state
    double frequency = 440.0;
    double angleDelta = 0.0;
    float level = 0.0f;
    
    // Drawbar levels (0.0 to 1.0)
    float drawbarLevels[9] = { 0.0f };
    
    // Drawbar phases (one per harmonic)
    std::vector<float> drawbarPhases;
    std::vector<float> drawbarDetunes;
    
    // Harmonic ratios for each drawbar (matches drawbarLevels order)
    // Index 0 = DRAWBAR_16, Index 1 = DRAWBAR_5_1_3, Index 2 = DRAWBAR_8, etc.
    static constexpr float harmonicRatios[9] = {
        0.5f,    // 16' - Sub-octave (index 0)
        1.5f,    // 5⅓' - Fifth (index 1)
        1.0f,    // 8' - Fundamental (index 2)
        2.0f,    // 4' - Octave (index 3)
        3.0f,    // 2⅔' - Twelfth (index 4)
        4.0f,    // 2' - Two octaves (index 5)
        5.0f,    // 1⅗' - Seventeenth (index 6)
        6.0f,    // 1⅓' - Nineteenth (index 7)
        8.0f     // 1' - Three octaves (index 8)
    };
    
    // Key click
    float keyClickLevel = 0.0f;
    float keyClickEnvelope = 0.0f;
    int keyClickCounter = 0;
    
    // Tonewheel leakage
    float leakageLevel = 0.0f;
    std::vector<float> leakagePhases;
    
    // Percussion
    bool percussionEnabled = false;
    int percussionHarmonic = 0;  // 0 = 2nd, 1 = 3rd
    float percussionVolume = 1.0f;
    float percussionDecayRate = 0.998f;
    float percussionEnvelope = 0.0f;
    bool percussionActive = false;
    bool lastNoteReleased = true;
    
    // Chorus/Vibrato scanner - authentic 6-tap delay line
    int vibratoMode = 0;  // 0=Off, 1-3=V1-V3, 4-6=C1-C3
    float scannerPhase = 0.0f;
    std::vector<float> scannerDelayLine;  // Delay buffer (~20ms worth)
    int scannerWritePos = 0;
    
    // Scanner tap configuration
    static constexpr int NUM_TAPS = 6;
    struct ScannerTap {
        float phaseOffset = 0.0f;    // Phase offset (60° apart)
        float level = 1.0f;          // Tap level (uneven for mechanical feel)
    };
    ScannerTap scannerTaps[NUM_TAPS];
    
    // Mode-specific parameters
    float scannerRateHz = 6.83f;     // Variable scanner speed per mode
    float scannerWetMix = 0.5f;      // Wet/dry mix (chorus modes)
    float smoothedWetMix = 0.0f;     // Smoothed wet/dry to prevent clicks
    bool isChorusMode = false;       // true = chorus, false = vibrato
    
    // Key click resonance filter (2-pole bandpass state)
    float keyClickBPF1 = 0.0f;
    float keyClickBPF2 = 0.0f;
    float keyClickResonance = 0.0f;  // Resonant energy storage
    
    // Note-dependent leakage
    int currentMidiNote = 60;
    float leakageRandomOffsets[NUM_LEAKAGE_PHASES] = { 0.0f };
    
    // Helper for linear interpolation
    float readDelayLine(float delaySamples);
    
    // Rotary speaker (Leslie)
    bool rotaryEnabled = false;
    bool rotaryFast = false;
    float rotaryMix = 0.8f;
    
    struct RotarySpeaker {
        float hornPhase = 0.0f;
        float drumPhase = 0.0f;
        float hornSpeed = 0.8f;
        float drumSpeed = 0.67f;
        float targetHornSpeed = 0.8f;
        float targetDrumSpeed = 0.67f;
        std::vector<float> hornDelayBuffer;
        std::vector<float> drumDelayBuffer;
        int hornWritePos = 0;
        int drumWritePos = 0;
        float hornCrosstalk = 0.0f;   // Inter-channel crosstalk
        float drumCrosstalk = 0.0f;
        float prevHornLeft = 0.0f;    // For smoothing
        float prevHornRight = 0.0f;
        float crossoverLow = 0.0f;    // State for 800Hz crossover filter
    };
    RotarySpeaker rotary;
    
    // Preamp
    float preampDrive = 0.0f;
    
    // Key click filter state
    float keyClickFilterX1 = 0.0f;
    
    // DC blocker state (for low cut)
    float dcBlockerX1 = 0.0f;
    float dcBlockerY1 = 0.0f;
    
    // High shelf filter state
    float highShelfY1 = 0.0f;
    
    // Internal methods
    float generateDrawbars();
    float applyChorusVibrato(float sample);
    void processRotarySpeaker(float& left, float& right);
    float applyPreampSaturation(float sample);
    float applyLowCut(float sample);
    float applyHighCut(float sample);
};

