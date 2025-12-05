/*
  ==============================================================================
    SubtractiveSynthEngine.cpp
    
    Classic subtractive synthesis engine implementation.
    JP-8000 style supersaw with proper per-voice phase tracking.
  ==============================================================================
*/

#include "SubtractiveSynthEngine.h"

SubtractiveSynthEngine::SubtractiveSynthEngine()
{
    random.setSeedRandomly();
    for (int i = 0; i < 7; ++i)
        unisonPhases[i] = 0.0;
}

void SubtractiveSynthEngine::prepareToPlay(double newSampleRate, int)
{
    sampleRate = newSampleRate;
    moogFilter.setSampleRate(static_cast<float>(sampleRate));
    moogFilter.reset();
}

void SubtractiveSynthEngine::reset()
{
    for (int i = 0; i < 7; ++i)
        unisonPhases[i] = 0.0;
    fmPhase = 0.0;
    ringModPhase = 0.0;
    lfoPhase = 0.0;
    chaosPhase = 0.0;
    moogFilter.reset();
    lastCrushedSample = 0.0f;
    sampleRateCounter = 0;
}

void SubtractiveSynthEngine::noteOn(int midiNote, float velocity)
{
    frequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);
    float detuneAmount = 1.0f + (detune * 0.02f);
    frequency *= detuneAmount;
    angleDelta = (frequency / sampleRate) * juce::MathConstants<double>::twoPi;
    level = velocity;
    
    for (int i = 0; i < 7; ++i)
        unisonPhases[i] = random.nextFloat() * 0.1;
    lfoPhase = 0.0;
    chaosPhase = 0.0;
    fmPhase = 0.0;
    
    // Reset pitch envelope for 808-style kicks
    pitchEnvPhase = 1.0f;  // Start at max
}


void SubtractiveSynthEngine::noteOff(int /*midiNote*/) {}

void SubtractiveSynthEngine::updateParameters(juce::AudioProcessorValueTreeState& apvts)
{
    oscType = static_cast<int>(apvts.getRawParameterValue("OSC_TYPE")->load());
    osc2Type = static_cast<int>(apvts.getRawParameterValue("OSC2_TYPE")->load());
    oscMix = apvts.getRawParameterValue("OSC_MIX")->load();
    detune = apvts.getRawParameterValue("OSC_DETUNE")->load();
    unisonVoiceCount = static_cast<int>(apvts.getRawParameterValue("UNISON_VOICES")->load());
    unisonSpread = apvts.getRawParameterValue("UNISON_SPREAD")->load();
    fmAmount = apvts.getRawParameterValue("FM_AMOUNT")->load();
    fmRatio = apvts.getRawParameterValue("FM_RATIO")->load();
    ringModAmount = apvts.getRawParameterValue("RING_MOD_AMOUNT")->load();
    wavefoldAmount = apvts.getRawParameterValue("WAVEFOLD_AMOUNT")->load();
    filterCutoff = apvts.getRawParameterValue("FILTER_CUTOFF")->load();
    filterResonance = apvts.getRawParameterValue("FILTER_RESONANCE")->load();
    filterEnvAmount = apvts.getRawParameterValue("FILTER_ENV_AMOUNT")->load();
    drive = apvts.getRawParameterValue("DRIVE")->load();
    bitcrush = apvts.getRawParameterValue("BITCRUSH")->load();
    sampleRateReduction = apvts.getRawParameterValue("SAMPLE_RATE_REDUCTION")->load();
    saturationType = static_cast<int>(apvts.getRawParameterValue("SATURATION_TYPE")->load());
    lfoRate = apvts.getRawParameterValue("LFO_RATE")->load();
    lfoDepth = apvts.getRawParameterValue("LFO_DEPTH")->load();
    lfoTarget = static_cast<int>(apvts.getRawParameterValue("LFO_TARGET")->load());
    chaosAmount = apvts.getRawParameterValue("CHAOS_AMOUNT")->load();
    
    // Pitch envelope parameters (for 808 kicks)
    auto* pitchEnvAmtParam = apvts.getRawParameterValue("PITCH_ENV_AMOUNT");
    auto* pitchEnvDecayParam = apvts.getRawParameterValue("PITCH_ENV_DECAY");
    pitchEnvAmount = pitchEnvAmtParam ? pitchEnvAmtParam->load() : 0.0f;
    pitchEnvDecay = pitchEnvDecayParam ? pitchEnvDecayParam->load() : 0.05f;
}

float SubtractiveSynthEngine::getOscillatorSample(int type, double phase)
{
    while (phase >= juce::MathConstants<double>::twoPi)
        phase -= juce::MathConstants<double>::twoPi;
    while (phase < 0.0)
        phase += juce::MathConstants<double>::twoPi;
    
    switch (type)
    {
        case 0: return static_cast<float>(std::sin(phase));
        case 1: // Saw with polyBLEP
        {
            double t = phase / juce::MathConstants<double>::twoPi;
            float saw = static_cast<float>(2.0 * t - 1.0);
            double dt = angleDelta / juce::MathConstants<double>::twoPi;
            if (t < dt) {
                double x = t / dt;
                saw -= static_cast<float>(x + x - x * x - 1.0);
            } else if (t > 1.0 - dt) {
                double x = (t - 1.0) / dt;
                saw -= static_cast<float>(x * x + x + x + 1.0);
            }
            return saw;
        }
        case 2: return phase < juce::MathConstants<double>::pi ? 1.0f : -1.0f;
        case 3: {
            double t = phase / juce::MathConstants<double>::twoPi;
            return static_cast<float>(4.0 * std::abs(t - 0.5) - 1.0);
        }
        case 4: return random.nextFloat() * 2.0f - 1.0f;
        default: return static_cast<float>(std::sin(phase));
    }
}


float SubtractiveSynthEngine::applyFM(float sample)
{
    if (fmAmount <= 0.001f) return sample;
    float mod = std::sin(static_cast<float>(fmPhase)) * fmAmount * 5.0f;
    fmPhase += angleDelta * fmRatio;
    if (fmPhase >= juce::MathConstants<double>::twoPi)
        fmPhase -= juce::MathConstants<double>::twoPi;
    return sample * (1.0f + mod);
}

float SubtractiveSynthEngine::applyRingMod(float sample)
{
    if (ringModAmount <= 0.001f) return sample;
    float mod = std::sin(static_cast<float>(ringModPhase));
    ringModPhase += angleDelta * 1.618;
    if (ringModPhase >= juce::MathConstants<double>::twoPi)
        ringModPhase -= juce::MathConstants<double>::twoPi;
    return sample * (1.0f - ringModAmount) + (sample * mod) * ringModAmount;
}

float SubtractiveSynthEngine::applyWavefold(float sample)
{
    if (wavefoldAmount <= 0.001f) return sample;
    float folded = sample * (1.0f + wavefoldAmount * 10.0f);
    while (folded > 1.0f || folded < -1.0f) {
        if (folded > 1.0f) folded = 2.0f - folded;
        if (folded < -1.0f) folded = -2.0f - folded;
    }
    return folded;
}

float SubtractiveSynthEngine::applyDistortion(float sample)
{
    if (drive <= 0.001f) return sample;
    return std::tanh(sample * (1.0f + drive * 5.0f));
}

float SubtractiveSynthEngine::applyBitcrush(float sample)
{
    if (bitcrush >= 16.0f) return sample;
    float levels = std::pow(2.0f, bitcrush);
    return std::floor(sample * levels) / levels;
}

float SubtractiveSynthEngine::applySampleRateReduction(float sample)
{
    if (sampleRateReduction <= 1.0f) return sample;
    sampleRateCounter++;
    if (sampleRateCounter >= static_cast<int>(sampleRateReduction)) {
        lastCrushedSample = sample;
        sampleRateCounter = 0;
    }
    return lastCrushedSample;
}

float SubtractiveSynthEngine::applySaturation(float sample)
{
    switch (saturationType) {
        case 1: return std::tanh(sample * 1.5f);
        case 2: return juce::jlimit(-1.0f, 1.0f, sample * 3.0f);
        case 3: return sample / (1.0f + std::abs(sample));
        case 4: return std::sin(sample * juce::MathConstants<float>::pi);
        default: return sample;
    }
}

float SubtractiveSynthEngine::getLfoValue()
{
    double inc = (lfoRate / sampleRate) * juce::MathConstants<double>::twoPi;
    lfoPhase += inc;
    if (lfoPhase >= juce::MathConstants<double>::twoPi)
        lfoPhase -= juce::MathConstants<double>::twoPi;
    float val = std::sin(static_cast<float>(lfoPhase)) * lfoDepth;
    if (chaosAmount > 0.001f) {
        chaosPhase += inc * 3.7;
        if (chaosPhase >= juce::MathConstants<double>::twoPi)
            chaosPhase -= juce::MathConstants<double>::twoPi;
        val += std::sin(static_cast<float>(chaosPhase)) * 
               std::cos(static_cast<float>(chaosPhase * 2.3)) * chaosAmount;
    }
    return val;
}


float SubtractiveSynthEngine::processSample(double, double, float)
{
    float sample = getOscillatorSample(oscType, unisonPhases[0]);
    unisonPhases[0] += angleDelta;
    if (unisonPhases[0] >= juce::MathConstants<double>::twoPi)
        unisonPhases[0] -= juce::MathConstants<double>::twoPi;
    return sample * level;
}

void SubtractiveSynthEngine::processSampleStereo(double, double, float,
                                                  float& leftOut, float& rightOut)
{
    // Apply pitch envelope (for 808 kicks)
    double pitchedAngleDelta = angleDelta;
    if (pitchEnvAmount > 0.01f && pitchEnvPhase > 0.001f)
    {
        // Pitch envelope: starts high, decays to base frequency
        float pitchMod = pitchEnvPhase * pitchEnvAmount;  // Semitones
        float pitchRatio = std::pow(2.0f, pitchMod / 12.0f);
        pitchedAngleDelta = angleDelta * pitchRatio;
        
        // Decay the pitch envelope
        float decayRate = 1.0f / (pitchEnvDecay * static_cast<float>(sampleRate));
        pitchEnvPhase -= decayRate;
        if (pitchEnvPhase < 0.0f) pitchEnvPhase = 0.0f;
    }
    
    float leftSum = 0.0f, rightSum = 0.0f;
    int numVoices = juce::jlimit(1, 7, unisonVoiceCount);
    
    if (numVoices <= 1 || unisonSpread <= 0.001f)
    {
        // Single voice mono
        float sample = getOscillatorSample(oscType, unisonPhases[0]);
        unisonPhases[0] += pitchedAngleDelta;
        if (unisonPhases[0] >= juce::MathConstants<double>::twoPi)
            unisonPhases[0] -= juce::MathConstants<double>::twoPi;
        leftSum = rightSum = sample;
    }
    else
    {
        // JP-8000 style supersaw unison
        for (int i = 0; i < numVoices; ++i)
        {
            float voiceSample = getOscillatorSample(oscType, unisonPhases[i]);
            
            // Detune ratio for this voice
            float detuneVal = jp8000Detune[i] * unisonSpread;
            float detuneRatio = std::pow(2.0f, detuneVal / 12.0f);
            
            // Advance phase at detuned rate
            unisonPhases[i] += angleDelta * detuneRatio;
            if (unisonPhases[i] >= juce::MathConstants<double>::twoPi)
                unisonPhases[i] -= juce::MathConstants<double>::twoPi;
            
            // Voice level (center louder)
            float voiceLevel = (i == 3) ? 1.15f : ((i == 0 || i == 6) ? 0.95f : 1.0f);
            voiceSample *= voiceLevel;
            
            // Stereo pan
            float pan = jp8000Pan[i];
            float panAngle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
            leftSum += voiceSample * std::cos(panAngle);
            rightSum += voiceSample * std::sin(panAngle);
        }
        
        // Normalize
        float norm = 1.0f / std::sqrt(static_cast<float>(numVoices));
        leftSum *= norm;
        rightSum *= norm;
    }
    
    // Apply level
    leftSum *= level;
    rightSum *= level;
    
    // Effects chain
    if (fmAmount > 0.001f) {
        float fmMod = std::sin(static_cast<float>(fmPhase)) * fmAmount * 2.0f;
        leftSum *= (1.0f + fmMod);
        rightSum *= (1.0f + fmMod);
        fmPhase += angleDelta * fmRatio;
        if (fmPhase >= juce::MathConstants<double>::twoPi)
            fmPhase -= juce::MathConstants<double>::twoPi;
    }
    
    if (wavefoldAmount > 0.001f) {
        leftSum = applyWavefold(leftSum);
        rightSum = applyWavefold(rightSum);
    }
    
    if (drive > 0.001f) {
        leftSum = applyDistortion(leftSum);
        rightSum = applyDistortion(rightSum);
    }
    
    leftSum = applySaturation(leftSum);
    rightSum = applySaturation(rightSum);
    
    // Filter with envelope
    float lfoVal = getLfoValue();
    float cutoff = filterCutoff + (filterEnvValue * filterEnvAmount * 10000.0f);
    if (lfoTarget == 1) cutoff += lfoVal * 3000.0f;
    cutoff = juce::jlimit(20.0f, 20000.0f, cutoff);
    
    moogFilter.setParameters(cutoff, filterResonance);
    leftSum = moogFilter.process(leftSum);
    rightSum = moogFilter.process(rightSum);
    
    leftOut = juce::jlimit(-1.0f, 1.0f, leftSum);
    rightOut = juce::jlimit(-1.0f, 1.0f, rightSum);
}

float SubtractiveSynthEngine::applyUnison(double phase)
{
    return getOscillatorSample(oscType, phase);
}

void SubtractiveSynthEngine::applyUnisonStereo(double phase, float& l, float& r)
{
    l = r = getOscillatorSample(oscType, phase);
}
