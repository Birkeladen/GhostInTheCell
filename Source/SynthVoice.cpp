/*
  ==============================================================================
    SynthVoice.cpp
    
    Main synthesizer voice that routes to different synthesis engines.
    NOTE: Delay/Chorus/Reverb are now GLOBAL in PluginProcessor.
    Only per-voice filter is applied here.
  ==============================================================================
*/

#include "SynthVoice.h"
#include "SynthSound.h"
#include "PluginProcessor.h"

SynthVoice::SynthVoice(juce::AudioProcessorValueTreeState& apvts)
    : apvts(apvts), processorRef(nullptr)
{
    random.setSeedRandomly();
    
    // Initialize per-voice filters
    voiceFilterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    voiceFilterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
}

void SynthVoice::prepareToPlay(double newSampleRate, int samplesPerBlock, int numChannels)
{
    sampleRate = newSampleRate;
    ampAdsr.setSampleRate(newSampleRate);
    filterAdsr.setSampleRate(newSampleRate);
    
    // Prepare per-voice filter
    juce::dsp::ProcessSpec spec{ newSampleRate, static_cast<juce::uint32>(samplesPerBlock), 1 };
    voiceFilterL.prepare(spec);
    voiceFilterR.prepare(spec);
    voiceFilterL.setResonance(0.707f);
    voiceFilterR.setResonance(0.707f);
    
    // Prepare synthesis engines
    hammondEngine.prepareToPlay(newSampleRate, samplesPerBlock);
    subtractiveEngine.prepareToPlay(newSampleRate, samplesPerBlock);
    pluckEngine.prepareToPlay(newSampleRate, samplesPerBlock);
}

bool SynthVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*>(sound) != nullptr;
}

void SynthVoice::startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int)
{
    frequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
    level = velocity;
    
    auto cyclesPerSample = frequency / sampleRate;
    angleDelta = cyclesPerSample * 2.0 * juce::MathConstants<double>::pi;
    currentAngle = 0.0;

    // Setup amp envelope
    float attack = apvts.getRawParameterValue("ATTACK")->load();
    float decay = apvts.getRawParameterValue("DECAY")->load();
    float sustain = apvts.getRawParameterValue("SUSTAIN")->load();
    float release = apvts.getRawParameterValue("RELEASE")->load();
    
    ampAdsrParams.attack = attack;
    ampAdsrParams.decay = decay;
    ampAdsrParams.sustain = sustain;
    ampAdsrParams.release = release;
    ampAdsr.setParameters(ampAdsrParams);
    ampAdsr.noteOn();
    
    // Setup filter envelope
    float filterAttack = apvts.getRawParameterValue("FILTER_ATTACK")->load();
    float filterDecay = apvts.getRawParameterValue("FILTER_DECAY")->load();
    float filterSustain = apvts.getRawParameterValue("FILTER_SUSTAIN")->load();
    float filterRelease = apvts.getRawParameterValue("FILTER_RELEASE")->load();
    
    filterAdsrParams.attack = filterAttack;
    filterAdsrParams.decay = filterDecay;
    filterAdsrParams.sustain = filterSustain;
    filterAdsrParams.release = filterRelease;
    filterAdsr.setParameters(filterAdsrParams);
    filterAdsr.noteOn();
    
    // Get current engine mode
    auto* engineModeParam = apvts.getRawParameterValue("ENGINE_MODE");
    int engineMode = ENGINE_HAMMOND_B3;
    if (engineModeParam)
    {
        float rawValue = engineModeParam->load();
        engineMode = juce::jlimit(0, 3, static_cast<int>(std::round(rawValue)));
    }
    
    // Check if engine changed since last note - reset if needed
    if (engineMode != currentEngineType)
    {
        currentEngineType = engineMode;
        hammondEngine.reset();
        subtractiveEngine.reset();
        pluckEngine.reset();
    }
    
    // Only trigger the active engine
    switch (engineMode)
    {
        case ENGINE_SUBTRACTIVE:
            subtractiveEngine.noteOn(midiNoteNumber, velocity);
            break;
        case ENGINE_GRAND_PIANO:
            pluckEngine.noteOn(midiNoteNumber, velocity);
            break;
        case ENGINE_HYBRID:
            hammondEngine.noteOn(midiNoteNumber, velocity);
            subtractiveEngine.noteOn(midiNoteNumber, velocity);
            break;
        default:
            hammondEngine.noteOn(midiNoteNumber, velocity);
            break;
    }
    
    // Forward note to PinkNoiseEngine for Ghost Chord tuning
    if (processorRef != nullptr)
        processorRef->getPinkNoiseEngine().noteOn(midiNoteNumber, velocity);
}

void SynthVoice::stopNote(float velocity, bool allowTailOff)
{
    ampAdsr.noteOff();
    filterAdsr.noteOff();
    
    int midiNote = getCurrentlyPlayingNote();
    
    switch (currentEngineType)
    {
        case ENGINE_SUBTRACTIVE:
            subtractiveEngine.noteOff(midiNote);
            break;
        case ENGINE_GRAND_PIANO:
            pluckEngine.noteOff(midiNote);
            break;
        case ENGINE_HYBRID:
            hammondEngine.noteOff(midiNote);
            subtractiveEngine.noteOff(midiNote);
            break;
        default:
            hammondEngine.noteOff(midiNote);
            break;
    }
    
    // Forward note-off to PinkNoiseEngine
    if (processorRef != nullptr)
        processorRef->getPinkNoiseEngine().noteOff(midiNote);
    
    if (!allowTailOff || !ampAdsr.isActive())
        clearCurrentNote();
}

void SynthVoice::pitchWheelMoved(int) {}
void SynthVoice::controllerMoved(int, int) {}

void SynthVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    // Get engine mode
    auto* engineModeParam = apvts.getRawParameterValue("ENGINE_MODE");
    int engineMode = ENGINE_HAMMOND_B3;
    if (engineModeParam)
    {
        float rawValue = engineModeParam->load();
        engineMode = juce::jlimit(0, 3, static_cast<int>(std::round(rawValue)));
    }
    
    if (engineMode != currentEngineType)
        currentEngineType = engineMode;
    
    // Update engine parameters
    switch (engineMode)
    {
        case ENGINE_SUBTRACTIVE: subtractiveEngine.updateParameters(apvts); break;
        case ENGINE_GRAND_PIANO: pluckEngine.updateParameters(apvts); break;
        case ENGINE_HYBRID:
            hammondEngine.updateParameters(apvts);
            subtractiveEngine.updateParameters(apvts);
            break;
        default: hammondEngine.updateParameters(apvts); break;
    }
    
    // Get filter cutoff for per-voice filter
    filterCutoff = apvts.getRawParameterValue("FILTER_CUTOFF")->load();
    
    // Process samples
    while (--numSamples >= 0)
    {
        float leftSample = 0.0f;
        float rightSample = 0.0f;
        
        switch (engineMode)
        {
            case ENGINE_SUBTRACTIVE:
            {
                float envValue = ampAdsr.getNextSample();
                float filterEnvValue = filterAdsr.getNextSample();
                subtractiveEngine.setFilterEnvelopeValue(filterEnvValue);
                subtractiveEngine.processSampleStereo(currentAngle, frequency, level, leftSample, rightSample);
                leftSample *= envValue;
                rightSample *= envValue;
                if (!ampAdsr.isActive()) {
                    clearCurrentNote();
                    return;
                }
                break;
            }
                
            case ENGINE_GRAND_PIANO:
                pluckEngine.processSampleStereo(currentAngle, frequency, level, leftSample, rightSample);
                if (!pluckEngine.hasActiveVoices()) {
                    clearCurrentNote();
                    return;
                }
                break;
                
            case ENGINE_HYBRID:
            {
                float envValue = ampAdsr.getNextSample();
                float filterEnvValue = filterAdsr.getNextSample();
                float hL = 0.0f, hR = 0.0f, sL = 0.0f, sR = 0.0f;
                hammondEngine.processSampleStereo(currentAngle, frequency, level, hL, hR);
                subtractiveEngine.setFilterEnvelopeValue(filterEnvValue);
                subtractiveEngine.processSampleStereo(currentAngle, frequency, level, sL, sR);
                leftSample = (hL + sL) * 0.5f * envValue;
                rightSample = (hR + sR) * 0.5f * envValue;
                if (!ampAdsr.isActive()) {
                    clearCurrentNote();
                    return;
                }
                break;
            }
                
            default: // ENGINE_HAMMOND_B3
            {
                float envValue = ampAdsr.getNextSample();
                hammondEngine.processSampleStereo(currentAngle, frequency, level, leftSample, rightSample);
                leftSample *= envValue;
                rightSample *= envValue;
                if (!ampAdsr.isActive()) {
                    clearCurrentNote();
                    return;
                }
                break;
            }
        }
        
        // Apply per-voice filter (cutoff only - no delay/reverb here!)
        voiceFilterL.setCutoffFrequency(filterCutoff);
        voiceFilterR.setCutoffFrequency(filterCutoff);
        leftSample = voiceFilterL.processSample(0, leftSample);
        rightSample = voiceFilterR.processSample(0, rightSample);

        outputBuffer.addSample(0, startSample, leftSample);
        if (outputBuffer.getNumChannels() >= 2)
            outputBuffer.addSample(1, startSample, rightSample);
        
        currentAngle += angleDelta;
        if (currentAngle >= juce::MathConstants<double>::twoPi)
            currentAngle -= juce::MathConstants<double>::twoPi;
        
        ++startSample;
    }
}
