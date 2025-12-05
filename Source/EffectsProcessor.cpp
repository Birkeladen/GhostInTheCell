/*
  ==============================================================================
    EffectsProcessor.cpp
    Professional Grade Effects Chain Implementation
  ==============================================================================
*/

#include "EffectsProcessor.h"

EffectsProcessor::EffectsProcessor()
{
    // Initialize main filters to LowPass
    filterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    filterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    
    // Initialize delay feedback filters
    delayHPFilterL.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    delayHPFilterR.setType(juce::dsp::StateVariableTPTFilterType::highpass);
    delayLPFilterL.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
    delayLPFilterR.setType(juce::dsp::StateVariableTPTFilterType::lowpass);
}

void EffectsProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    sampleRate = sr;

    // Prepare main filters
    juce::dsp::ProcessSpec spec{ sr, static_cast<juce::uint32>(samplesPerBlock), 1 };
    filterL.prepare(spec);
    filterR.prepare(spec);
    filterL.setResonance(0.707f);
    filterR.setResonance(0.707f);
    
    // Prepare delay feedback filters
    delayHPFilterL.prepare(spec);
    delayHPFilterR.prepare(spec);
    delayLPFilterL.prepare(spec);
    delayLPFilterR.prepare(spec);
    
    // Set delay filter frequencies
    delayHPFilterL.setCutoffFrequency(80.0f);   // Remove sub bass from feedback
    delayHPFilterR.setCutoffFrequency(80.0f);
    delayLPFilterL.setCutoffFrequency(8000.0f); // Warm analog rolloff
    delayLPFilterR.setCutoffFrequency(8000.0f);

    // Prepare reverb (stereo)
    spec.numChannels = 2;
    reverb.prepare(spec);

    // Resize buffers with safety margin (3 seconds max delay)
    int maxDelaySamples = static_cast<int>(sr * 3.0) + 100;
    delayBufferL.resize(maxDelaySamples, 0.0f);
    delayBufferR.resize(maxDelaySamples, 0.0f);

    // Chorus buffers (50ms max)
    int maxChorusSamples = static_cast<int>(sr * 0.05) + 100;
    chorusBufferL.resize(maxChorusSamples, 0.0f);
    chorusBufferR.resize(maxChorusSamples, 0.0f);

    // Initialize smoothed values with ramp time
    float rampTime = 0.02f; // 20ms ramp
    filterCutoff.reset(sr, rampTime);
    lfoRate.reset(sr, rampTime);
    lfoDepth.reset(sr, rampTime);
    chorusDepth.reset(sr, rampTime);
    chorusRate.reset(sr, rampTime);
    smoothDelayTime.reset(sr, 0.15f); // Longer ramp for tape-style pitch bend
    delayMix.reset(sr, rampTime);
    delayFeedback.reset(sr, rampTime);
    reverbMix.reset(sr, rampTime);
}

void EffectsProcessor::reset()
{
    filterL.reset();
    filterR.reset();
    delayHPFilterL.reset();
    delayHPFilterR.reset();
    delayLPFilterL.reset();
    delayLPFilterR.reset();
    reverb.reset();

    std::fill(delayBufferL.begin(), delayBufferL.end(), 0.0f);
    std::fill(delayBufferR.begin(), delayBufferR.end(), 0.0f);
    std::fill(chorusBufferL.begin(), chorusBufferL.end(), 0.0f);
    std::fill(chorusBufferR.begin(), chorusBufferR.end(), 0.0f);

    lfoPhase = 0.0;
    chorusPhase = 0.0;
    delayModPhase = 0.0;
    delayWritePos = 0;
    chorusWritePos = 0;
    lastDelayOutL = 0.0f;
    lastDelayOutR = 0.0f;
}

void EffectsProcessor::updateParameters(juce::AudioProcessorValueTreeState& apvts)
{
    // Effect toggles
    auto* filterEnabledParam = apvts.getRawParameterValue("FILTER_ENABLED");
    auto* lfoEnabledParam = apvts.getRawParameterValue("LFO_ENABLED");
    auto* chorusEnabledParam = apvts.getRawParameterValue("CHORUS_ENABLED");
    auto* delayEnabledParam = apvts.getRawParameterValue("DELAY_ENABLED");
    auto* reverbEnabledParam = apvts.getRawParameterValue("REVERB_ENABLED");
    
    filterEnabled = filterEnabledParam ? filterEnabledParam->load() > 0.5f : true;
    lfoEnabled = lfoEnabledParam ? lfoEnabledParam->load() > 0.5f : true;
    chorusEnabled = chorusEnabledParam ? chorusEnabledParam->load() > 0.5f : true;
    delayEnabled = delayEnabledParam ? delayEnabledParam->load() > 0.5f : true;
    reverbEnabled = reverbEnabledParam ? reverbEnabledParam->load() > 0.5f : true;

    // Filter
    filterCutoff.setTargetValue(apvts.getRawParameterValue("FILTER_CUTOFF")->load());

    // LFO
    lfoRate.setTargetValue(apvts.getRawParameterValue("LFO_RATE")->load());
    lfoDepth.setTargetValue(apvts.getRawParameterValue("LFO_DEPTH")->load());

    // Chorus
    chorusDepth.setTargetValue(apvts.getRawParameterValue("CHORUS_DEPTH")->load());
    chorusRate.setTargetValue(apvts.getRawParameterValue("CHORUS_RATE")->load());

    // Delay
    smoothDelayTime.setTargetValue(apvts.getRawParameterValue("DELAY_TIME")->load());
    delayMix.setTargetValue(apvts.getRawParameterValue("DELAY_MIX")->load());
    delayFeedback.setTargetValue(apvts.getRawParameterValue("DELAY_FEEDBACK")->load());
    
    // Ping-pong mode
    auto* pingPongParam = apvts.getRawParameterValue("DELAY_PINGPONG");
    pingPongEnabled = pingPongParam ? pingPongParam->load() > 0.5f : false;

    // Reverb
    reverbMix.setTargetValue(apvts.getRawParameterValue("REVERB_MIX")->load());
    reverbParams.roomSize = apvts.getRawParameterValue("REVERB_SIZE")->load();
    reverbParams.damping = apvts.getRawParameterValue("REVERB_DAMPING")->load();
    reverbParams.width = apvts.getRawParameterValue("REVERB_WIDTH")->load();
    float currentReverbMix = reverbMix.getCurrentValue();
    reverbParams.wetLevel = currentReverbMix;
    reverbParams.dryLevel = 1.0f - currentReverbMix * 0.5f;
    reverb.setParameters(reverbParams);
}

// Soft saturation for analog warmth in delay feedback
float EffectsProcessor::softClip(float x)
{
    // Attempt to emulate tape saturation
    if (x > 1.0f) return 1.0f - std::exp(1.0f - x);
    if (x < -1.0f) return -1.0f + std::exp(1.0f + x);
    return x - (x * x * x) / 3.0f;
}

// Linear interpolation for smooth reads
float EffectsProcessor::getInterpolatedSample(const std::vector<float>& buffer, float readPos)
{
    int bufferSize = static_cast<int>(buffer.size());
    
    while (readPos < 0.0f) readPos += static_cast<float>(bufferSize);
    while (readPos >= static_cast<float>(bufferSize)) readPos -= static_cast<float>(bufferSize);

    int index1 = static_cast<int>(readPos);
    int index2 = (index1 + 1) % bufferSize;
    float frac = readPos - static_cast<float>(index1);

    return buffer[index1] + frac * (buffer[index2] - buffer[index1]);
}


void EffectsProcessor::processSample(float& left, float& right)
{
    // Step smoothed parameters
    float currentFilterCutoff = filterCutoff.getNextValue();
    float currentLfoDepth = lfoDepth.getNextValue();
    float currentLfoRate = lfoRate.getNextValue();
    float currentChorusDepth = chorusDepth.getNextValue();
    float currentChorusRate = chorusRate.getNextValue();
    float currentDelayMix = delayMix.getNextValue();
    float currentDelayTime = smoothDelayTime.getNextValue();
    float currentDelayFeedback = delayFeedback.getNextValue();

    // ===== FILTER (12dB/oct StateVariableTPT) =====
    if (filterEnabled)
    {
        filterL.setCutoffFrequency(currentFilterCutoff);
        filterR.setCutoffFrequency(currentFilterCutoff);
        left = filterL.processSample(0, left);
        right = filterR.processSample(0, right);
    }

    // ===== LFO TREMOLO =====
    if (lfoEnabled && currentLfoDepth > 0.001f)
    {
        float mod = 1.0f - (static_cast<float>(std::sin(lfoPhase)) * 0.5f + 0.5f) * currentLfoDepth;
        left *= mod;
        right *= mod;
        lfoPhase += (2.0 * juce::MathConstants<double>::pi * currentLfoRate) / sampleRate;
        if (lfoPhase >= juce::MathConstants<double>::twoPi)
            lfoPhase -= juce::MathConstants<double>::twoPi;
    }

    // ===== STEREO CHORUS (With Interpolation + 90° phase offset) =====
    if (chorusEnabled && currentChorusDepth > 0.001f && !chorusBufferL.empty())
    {
        chorusBufferL[chorusWritePos] = left;
        chorusBufferR[chorusWritePos] = right;

        float modDepthSamples = currentChorusDepth * 0.003f * static_cast<float>(sampleRate);

        float lfoL = (static_cast<float>(std::sin(chorusPhase)) * 0.5f + 0.5f) * modDepthSamples;
        float readPosL = static_cast<float>(chorusWritePos) - (10.0f + lfoL);

        float lfoR = (static_cast<float>(std::sin(chorusPhase + juce::MathConstants<double>::halfPi)) * 0.5f + 0.5f) * modDepthSamples;
        float readPosR = static_cast<float>(chorusWritePos) - (10.0f + lfoR);

        float chorusL = getInterpolatedSample(chorusBufferL, readPosL);
        float chorusR = getInterpolatedSample(chorusBufferR, readPosR);

        left = left * 0.6f + chorusL * 0.4f;
        right = right * 0.6f + chorusR * 0.4f;

        chorusWritePos = (chorusWritePos + 1) % static_cast<int>(chorusBufferL.size());
        chorusPhase += (2.0 * juce::MathConstants<double>::pi * currentChorusRate) / sampleRate;
        if (chorusPhase >= juce::MathConstants<double>::twoPi)
            chorusPhase -= juce::MathConstants<double>::twoPi;
    }

    // ===== PRO DELAY =====
    if (delayEnabled && currentDelayMix > 0.001f && !delayBufferL.empty())
    {
        // Calculate delay time with tape-style modulation
        float modulation = static_cast<float>(std::sin(delayModPhase)) * delayModDepth * static_cast<float>(sampleRate);
        
        // Ensure minimum delay time of 20ms to avoid comb filtering
        float minDelayTime = 0.02f;
        float safeDelayTime = juce::jmax(minDelayTime, currentDelayTime);
        float baseDelaySamples = safeDelayTime * static_cast<float>(sampleRate);
        
        float delaySamplesL = baseDelaySamples + modulation;
        float delaySamplesR = baseDelaySamples - modulation; // Opposite phase for stereo width
        
        // Clamp to valid range
        float maxDelay = static_cast<float>(delayBufferL.size() - 1);
        float minDelaySamples = minDelayTime * static_cast<float>(sampleRate);
        delaySamplesL = juce::jlimit(minDelaySamples, maxDelay, delaySamplesL);
        delaySamplesR = juce::jlimit(minDelaySamples, maxDelay, delaySamplesR);
        
        // Calculate read positions
        float readPosL = static_cast<float>(delayWritePos) - delaySamplesL;
        float readPosR = static_cast<float>(delayWritePos) - delaySamplesR;

        // Read delayed samples with interpolation
        float delayedL = getInterpolatedSample(delayBufferL, readPosL);
        float delayedR = getInterpolatedSample(delayBufferR, readPosR);
        
        // Apply feedback filtering (HP removes mud, LP adds warmth)
        float filteredL = delayHPFilterL.processSample(0, delayedL);
        float filteredR = delayHPFilterR.processSample(0, delayedR);
        filteredL = delayLPFilterL.processSample(0, filteredL);
        filteredR = delayLPFilterR.processSample(0, filteredR);
        
        // No saturation - clean delay repeats
        // (removed softClip that was causing distortion)
        
        // Save dry signal before mixing
        float dryL = left;
        float dryR = right;
        
        // Limit feedback signal to prevent runaway
        filteredL = juce::jlimit(-1.0f, 1.0f, filteredL);
        filteredR = juce::jlimit(-1.0f, 1.0f, filteredR);
        
        // Write to delay buffer (input + feedback)
        if (pingPongEnabled)
        {
            // Ping-pong: L input goes to R delay, R input goes to L delay
            delayBufferL[delayWritePos] = dryR + filteredR * currentDelayFeedback;
            delayBufferR[delayWritePos] = dryL + filteredL * currentDelayFeedback;
        }
        else
        {
            // Standard stereo delay
            delayBufferL[delayWritePos] = dryL + filteredL * currentDelayFeedback;
            delayBufferR[delayWritePos] = dryR + filteredR * currentDelayFeedback;
        }

        // Mix dry/wet - dry signal is always preserved based on mix amount
        left = dryL * (1.0f - currentDelayMix * 0.5f) + delayedL * currentDelayMix;
        right = dryR * (1.0f - currentDelayMix * 0.5f) + delayedR * currentDelayMix;
        
        // Store for potential ducking
        lastDelayOutL = delayedL;
        lastDelayOutR = delayedR;

        // Advance write position
        delayWritePos = (delayWritePos + 1) % static_cast<int>(delayBufferL.size());
        
        // Advance modulation phase
        delayModPhase += (2.0 * juce::MathConstants<double>::pi * delayModRate) / sampleRate;
        if (delayModPhase >= juce::MathConstants<double>::twoPi)
            delayModPhase -= juce::MathConstants<double>::twoPi;
    }
}

void EffectsProcessor::processBlock(juce::AudioBuffer<float>& buffer)
{
    auto* leftCh = buffer.getWritePointer(0);
    auto* rightCh = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    int numSamples = buffer.getNumSamples();

    for (int i = 0; i < numSamples; ++i)
    {
        float inL = leftCh[i];
        float inR = rightCh ? rightCh[i] : inL;

        processSample(inL, inR);

        leftCh[i] = inL;
        if (rightCh) rightCh[i] = inR;
    }

    // ===== REVERB (Block-based for efficiency) =====
    if (reverbEnabled && reverbMix.getCurrentValue() > 0.001f)
    {
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        reverb.process(context);
    }
}
