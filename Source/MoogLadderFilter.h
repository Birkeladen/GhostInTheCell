/*
  ==============================================================================
    Moog Ladder Filter Implementation
    
    Classic 4-pole (24dB/octave) resonant low-pass filter
    Based on the Moog ladder filter design
  ==============================================================================
*/

#pragma once

#include <juce_core/juce_core.h>

class MoogLadderFilter
{
public:
    MoogLadderFilter() = default;
    
    void reset()
    {
        stage[0] = stage[1] = stage[2] = stage[3] = 0.0f;
        stageZ1[0] = stageZ1[1] = stageZ1[2] = stageZ1[3] = 0.0f;
    }
    
    void setSampleRate(float newSampleRate)
    {
        sampleRate = newSampleRate;
    }
    
    void setParameters(float cutoffFreq, float resonance)
    {
        // Clamp values
        cutoffFreq = juce::jlimit(20.0f, sampleRate * 0.45f, cutoffFreq);
        resonance = juce::jlimit(0.0f, 4.0f, resonance);
        
        // Calculate filter coefficients
        float fc = cutoffFreq / sampleRate;
        float f = fc * 0.5f;
        float fb = resonance * (1.0f - 0.15f * f * f);
        
        cutoff = f;
        feedback = fb;
    }
    
    float process(float input)
    {
        // Moog ladder filter algorithm
        input -= feedback * stage[3];
        
        // Four cascaded one-pole filters (24dB/octave)
        for (int i = 0; i < 4; ++i)
        {
            stage[i] = input * cutoff + stageZ1[i] * (1.0f - cutoff);
            stageZ1[i] = stage[i];
            input = stage[i];
        }
        
        return stage[3];
    }

private:
    float stage[4] = { 0.0f };
    float stageZ1[4] = { 0.0f };
    float cutoff = 0.5f;
    float feedback = 0.0f;
    float sampleRate = 44100.0f;
};
