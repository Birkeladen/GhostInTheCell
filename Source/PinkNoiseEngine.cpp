/*
  ==============================================================================
    PinkNoiseEngine.cpp
    
    GOD-TIER PINK NOISE - Proper DSP Implementation
    
    FIXES:
    1. Fractional delay for perfectly tuned resonators
    2. Modulated delay line for REAL tape pitch wobble
    3. Stereo ping-pong grains for wide shimmer
    4. All-pass diffusion for smooth, professional sound
    
  ==============================================================================
*/

#include "PinkNoiseEngine.h"

//==============================================================================
// PARAMETERS
//==============================================================================

void PinkNoiseEngine::addParameters(std::vector<std::unique_ptr<juce::RangedAudioParameter>>& params)
{
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_BLEND", "Magic Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_DENSITY", "Ghost Chord",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_COLOR", "Sparkle",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_WIDTH", "Nostalgia",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.2f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_CHAR", "Char", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_MOTION_RATE", "Rate", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_MOTION_DEPTH", "Depth", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PINK_STEREO_WIDTH", "Width", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
}

//==============================================================================
// VOSS PINK NOISE
//==============================================================================

void PinkNoiseEngine::VossGenerator::reset()
{
    rows.fill(0.0f);
    total = 0.0f;
}

void PinkNoiseEngine::VossGenerator::setSeed(int seed)
{
    rng.setSeed(seed);
}

float PinkNoiseEngine::VossGenerator::next()
{
    int r = rng.nextInt();
    for (int i = 0; i < numRows; ++i)
    {
        if ((r & (1 << i)) == 0)
        {
            total -= rows[i];
            rows[i] = rng.nextFloat() * 2.0f - 1.0f;
            total += rows[i];
            break;
        }
    }
    // FIX #6: Normalize based on row count for consistent output
    // Max possible sum is numRows, so divide by sqrt(numRows) for RMS normalization
    return total * (1.0f / std::sqrt(static_cast<float>(numRows)));
}

//==============================================================================
// COMB RESONATOR - FRACTIONAL DELAY (Perfectly Tuned!)
//==============================================================================

void PinkNoiseEngine::CombResonator::prepare(int maxDelay, double sr)
{
    buffer.resize(maxDelay, 0.0f);
    writePos = 0;
    currentSampleRate = sr;
    lastSample = 0.0f;
}

void PinkNoiseEngine::CombResonator::reset()
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
    lastSample = 0.0f;
}

void PinkNoiseEngine::CombResonator::setFrequency(float freq)
{
    // FIX #3: Clamp frequency to safe range (20Hz - 12kHz) to prevent aliasing
    frequency = juce::jlimit(20.0f, 12000.0f, freq);
}

float PinkNoiseEngine::CombResonator::process(float input)
{
    if (!active || buffer.empty()) return 0.0f;
    
    // FRACTIONAL DELAY - The magic for perfect tuning!
    float exactDelay = static_cast<float>(currentSampleRate) / frequency;
    // FIX #3: Clamp delay to safe range
    exactDelay = juce::jlimit(2.0f, static_cast<float>(buffer.size() - 2), exactDelay);
    
    float readIdx = static_cast<float>(writePos) - exactDelay;
    
    // Wrap around buffer
    while (readIdx < 0.0f) readIdx += static_cast<float>(buffer.size());
    while (readIdx >= static_cast<float>(buffer.size())) readIdx -= static_cast<float>(buffer.size());
    
    // LINEAR INTERPOLATION for sub-sample accuracy
    int i1 = static_cast<int>(readIdx);
    int i2 = (i1 + 1) % static_cast<int>(buffer.size());
    float frac = readIdx - static_cast<float>(i1);
    float delayedSample = buffer[i1] * (1.0f - frac) + buffer[i2] * frac;
    
    // Damping filter (like a real string)
    float damped = delayedSample * 0.5f + lastSample * 0.5f;
    lastSample = damped;
    
    // Feedback with denorm protection (FIX #9)
    float output = input + damped * feedback;
    if (std::abs(output) < 1e-15f) output = 0.0f;
    
    buffer[writePos] = output;
    writePos = (writePos + 1) % static_cast<int>(buffer.size());
    
    return damped * feedback;
}


//==============================================================================
// STEREO GRAIN CLOUD - Ping-Pong for Wide Shimmer
//==============================================================================

void PinkNoiseEngine::StereoGrainCloud::prepare(int maxSize, double sr)
{
    bufferSize = maxSize;
    bufferL.resize(maxSize, 0.0f);
    bufferR.resize(maxSize, 0.0f);
    writePos = 0;
    grainInterval = static_cast<int>(sr * 0.025);
    
    for (auto& g : grains)
    {
        g.grainSize = static_cast<int>(sr * 0.01);
        g.samplesRemaining = 0;
    }
}

void PinkNoiseEngine::StereoGrainCloud::reset()
{
    std::fill(bufferL.begin(), bufferL.end(), 0.0f);
    std::fill(bufferR.begin(), bufferR.end(), 0.0f);
    writePos = 0;
    for (auto& g : grains)
        g.samplesRemaining = 0;
}

void PinkNoiseEngine::StereoGrainCloud::write(float sampleL, float sampleR)
{
    if (bufferL.empty()) return;
    bufferL[writePos] = sampleL;
    bufferR[writePos] = sampleR;
    writePos = (writePos + 1) % bufferSize;
}

void PinkNoiseEngine::StereoGrainCloud::triggerGrain(double sr)
{
    auto& g = grains[nextGrain];
    
    int lookback = rng.nextInt(static_cast<int>(sr * 0.04));
    g.readPos = static_cast<float>((writePos - lookback + bufferSize) % bufferSize);
    
    // Pitch UP for shimmer
    float pitchChoices[] = { 1.5f, 2.0f, 2.0f, 2.5f, 3.0f };
    g.pitch = pitchChoices[rng.nextInt(5)];
    
    // PING-PONG: Alternate source channel and pan opposite
    g.sourceIsLeft = (nextGrain % 2 == 0);
    // If source is Left, pan to Right (and vice versa) for width
    g.pan = g.sourceIsLeft ? (0.3f + rng.nextFloat() * 0.7f) : (-0.3f - rng.nextFloat() * 0.7f);
    
    g.amplitude = 0.15f + rng.nextFloat() * 0.2f;
    g.grainSize = static_cast<int>(sr * (0.008 + rng.nextFloat() * 0.012));
    g.samplesRemaining = g.grainSize;
    
    nextGrain = (nextGrain + 1) % NUM_GRAINS;
}

void PinkNoiseEngine::StereoGrainCloud::process(float& outL, float& outR)
{
    outL = 0.0f;
    outR = 0.0f;
    
    if (bufferL.empty()) return;
    
    for (auto& g : grains)
    {
        if (g.samplesRemaining <= 0) continue;
        
        int idx1 = static_cast<int>(g.readPos) % bufferSize;
        int idx2 = (idx1 + 1) % bufferSize;
        float frac = g.readPos - std::floor(g.readPos);
        
        // FIX #1: Read BOTH channels at same position for phase coherence, then mix
        float sampleL = bufferL[idx1] * (1.0f - frac) + bufferL[idx2] * frac;
        float sampleR = bufferR[idx1] * (1.0f - frac) + bufferR[idx2] * frac;
        float sample = (sampleL + sampleR) * 0.5f;  // Mono source for coherence
        
        // Hann window envelope
        float phase = 1.0f - static_cast<float>(g.samplesRemaining) / g.grainSize;
        float env = 0.5f * (1.0f - std::cos(phase * 6.283185f));
        sample *= env * g.amplitude;
        
        // Equal power pan (apply stereo spread AFTER reading)
        float angle = (g.pan + 1.0f) * 0.25f * 3.14159f;
        outL += sample * std::cos(angle);
        outR += sample * std::sin(angle);
        
        g.readPos += g.pitch;
        while (g.readPos >= bufferSize) g.readPos -= bufferSize;
        
        g.samplesRemaining--;
    }
}

//==============================================================================
// TAPE DELAY - Modulated for REAL Pitch Wobble
//==============================================================================

void PinkNoiseEngine::TapeDelay::prepare(int maxSize)
{
    bufferSize = maxSize;
    buffer.resize(maxSize, 0.0f);
    writePos = 0;
    baseDelay = 200.0f;  // ~4.5ms at 44.1kHz
}

void PinkNoiseEngine::TapeDelay::reset()
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
}

void PinkNoiseEngine::TapeDelay::write(float sample)
{
    if (buffer.empty()) return;
    buffer[writePos] = sample;
    writePos = (writePos + 1) % bufferSize;
}

float PinkNoiseEngine::TapeDelay::readWithModulation(float modAmount)
{
    if (buffer.empty()) return 0.0f;
    
    // FIX #2: Clamp modulation to safe range first
    float clampedMod = juce::jlimit(-1.0f, 1.0f, modAmount);
    float modulatedDelay = baseDelay + clampedMod * 50.0f;  // +/- 50 samples wobble
    // Ensure delay stays in safe range
    modulatedDelay = juce::jlimit(2.0f, static_cast<float>(bufferSize - 3), modulatedDelay);
    
    float readIdx = static_cast<float>(writePos) - modulatedDelay;
    while (readIdx < 0.0f) readIdx += static_cast<float>(bufferSize);
    
    // Linear interpolation
    int i1 = static_cast<int>(readIdx);
    int i2 = (i1 + 1) % bufferSize;
    float frac = readIdx - static_cast<float>(i1);
    
    return buffer[i1] * (1.0f - frac) + buffer[i2] * frac;
}

//==============================================================================
// ALL-PASS FILTER - Diffusion for Smooth Sound
//==============================================================================

void PinkNoiseEngine::AllPassFilter::prepare(int delay)
{
    delaySamples = delay;
    buffer.resize(delay + 1, 0.0f);
    writePos = 0;
}

void PinkNoiseEngine::AllPassFilter::reset()
{
    std::fill(buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
}

float PinkNoiseEngine::AllPassFilter::process(float input)
{
    if (buffer.empty()) return input;
    
    int readPos = (writePos - delaySamples + static_cast<int>(buffer.size())) % static_cast<int>(buffer.size());
    float delayed = buffer[readPos];
    
    float output = -input * feedback + delayed;
    buffer[writePos] = input + delayed * feedback;
    writePos = (writePos + 1) % static_cast<int>(buffer.size());
    
    return output;
}


//==============================================================================
// CONSTRUCTOR & PREPARE
//==============================================================================

PinkNoiseEngine::PinkNoiseEngine()
{
    vossL.setSeed(12345);
    vossR.setSeed(67890);
    
    limiter.setThreshold(-3.0f);
    limiter.setRelease(100.0f);
}

void PinkNoiseEngine::prepareToPlay(double sr, int samplesPerBlock)
{
    sampleRate = sr;
    maxBlockSize = samplesPerBlock;
    
    // FIX #5: Correct envelope follower coefficients
    envAttack = 1.0f - std::exp(-1.0f / static_cast<float>(sr * 0.01));
    envRelease = 1.0f - std::exp(-1.0f / static_cast<float>(sr * 0.3));
    
    // Prepare resonators with fractional delay support
    int maxDelay = static_cast<int>(sr / 20.0) + 10;  // Down to ~20Hz
    for (int i = 0; i < MAX_RESONATORS; ++i)
    {
        resonatorsL[i].prepare(maxDelay, sr);
        resonatorsR[i].prepare(maxDelay, sr);
        resonatorsL[i].feedback = 0.85f;
        resonatorsR[i].feedback = 0.85f;
    }
    
    // Prepare stereo grain cloud
    sparkleCloud.prepare(static_cast<int>(sr * 0.2), sr);
    
    // Prepare tape delay lines
    tapeDelayL.prepare(static_cast<int>(sr * 0.05));  // 50ms max
    tapeDelayR.prepare(static_cast<int>(sr * 0.05));
    
    // Prepare diffusion all-pass filters (prime number delays for best diffusion)
    int diffusionDelays[] = { 113, 199, 421, 577 };
    for (int i = 0; i < 4; ++i)
    {
        diffusionL[i].prepare(diffusionDelays[i]);
        diffusionR[i].prepare(diffusionDelays[i]);
        diffusionL[i].feedback = 0.5f;
        diffusionR[i].feedback = 0.5f;
    }
    
    juce::dsp::ProcessSpec spec{ sr, static_cast<juce::uint32>(samplesPerBlock), 2 };
    limiter.prepare(spec);
    
    workBuffer.setSize(2, samplesPerBlock);
    
    smoothBlend.reset(sr, 0.05);
    smoothGhost.reset(sr, 0.05);
    smoothSparkle.reset(sr, 0.05);
    smoothNostalgia.reset(sr, 0.05);
    
    reset();
}

void PinkNoiseEngine::reset()
{
    vossL.reset();
    vossR.reset();
    
    for (int i = 0; i < MAX_RESONATORS; ++i)
    {
        resonatorsL[i].reset();
        resonatorsR[i].reset();
    }
    
    sparkleCloud.reset();
    tapeDelayL.reset();
    tapeDelayR.reset();
    
    for (int i = 0; i < 4; ++i)
    {
        diffusionL[i].reset();
        diffusionR[i].reset();
    }
    
    angryFilterL.reset();
    angryFilterR.reset();
    
    limiter.reset();
    inputEnvelope = 0.0f;
    wowPhase = 0.0;
    flutterPhase = 0.0;
}

//==============================================================================
// NOTE ON/OFF
//==============================================================================

void PinkNoiseEngine::noteOn(int midiNote, float velocity)
{
    currentVelocity = velocity;
    
    float freq = 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
    
    // First check if this note is already playing (retrigger)
    for (int i = 0; i < MAX_RESONATORS; ++i)
    {
        if (resonatorsL[i].active && std::abs(resonatorsL[i].frequency - freq) < 2.0f)
        {
            return;  // Already playing
        }
    }
    
    // GRAND MODE: Activate multiple resonators per note for richness
    // Frequencies: fundamental, octave up, fifth up, octave down (if room)
    float frequencies[] = { 
        freq,                    // Fundamental
        freq * 2.0f,             // Octave up
        freq * 1.5f,             // Fifth up
        freq * 0.5f              // Octave down
    };
    float gains[] = { 1.0f, 0.5f, 0.3f, 0.4f };  // Relative loudness
    
    int activated = 0;
    for (int f = 0; f < 4 && activated < 3; ++f)  // Try to activate up to 3 resonators per note
    {
        float targetFreq = frequencies[f];
        
        // Skip if frequency is out of range
        if (targetFreq < 30.0f || targetFreq > 8000.0f) continue;
        
        // Find a free slot
        for (int i = 0; i < MAX_RESONATORS; ++i)
        {
            if (!resonatorsL[i].active)
            {
                resonatorsL[i].setFrequency(targetFreq);
                resonatorsR[i].setFrequency(targetFreq * 1.003f);  // Slight detune for width
                resonatorsL[i].feedback = 0.85f * gains[f];
                resonatorsR[i].feedback = 0.85f * gains[f];
                resonatorsL[i].active = true;
                resonatorsR[i].active = true;
                activeResonators++;
                activated++;
                break;
            }
        }
    }
}

void PinkNoiseEngine::noteOff(int midiNote)
{
    float freq = 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
    
    // Deactivate all resonators related to this note (fundamental + harmonics)
    float frequencies[] = { freq, freq * 2.0f, freq * 1.5f, freq * 0.5f };
    
    for (int f = 0; f < 4; ++f)
    {
        float targetFreq = frequencies[f];
        for (int i = 0; i < MAX_RESONATORS; ++i)
        {
            if (resonatorsL[i].active && std::abs(resonatorsL[i].frequency - targetFreq) < 5.0f)
            {
                resonatorsL[i].active = false;
                resonatorsR[i].active = false;
                activeResonators = juce::jmax(0, activeResonators - 1);
                break;
            }
        }
    }
}

//==============================================================================
// UPDATE PARAMETERS
//==============================================================================

void PinkNoiseEngine::updateParameters(juce::AudioProcessorValueTreeState& apvts)
{
    float ghostIntensity = apvts.getRawParameterValue("GHOST_INTENSITY")->load();
    
    if (ghostIntensity < 0.33f)
    {
        currentIntensity = IntensityState::Sad;
        smoothBlend.setTargetValue(0.0f);
        return;
    }
    
    currentIntensity = (ghostIntensity < 0.66f) ? IntensityState::Happy : IntensityState::Angry;
    
    auto get = [&](const char* id, float def) {
        auto* p = apvts.getRawParameterValue(id);
        return p ? p->load() : def;
    };
    
    float blend = get("PINK_BLEND", 0.5f);
    float ghost = get("PINK_DENSITY", 0.5f);
    float sparkle = get("PINK_COLOR", 0.3f);
    float nostalgia = get("PINK_WIDTH", 0.2f);
    
    switch (currentIntensity)
    {
        case IntensityState::Happy:
            // LUSH - Obvious ghost chord and sparkle
            smoothBlend.setTargetValue(0.6f + blend * 0.4f);
            smoothGhost.setTargetValue(0.6f + ghost * 0.4f);
            smoothSparkle.setTargetValue(0.5f + sparkle * 0.5f);
            smoothNostalgia.setTargetValue(nostalgia * 0.4f);
            wowDepth = 0.2f;
            flutterDepth = 0.1f;
            bitcrushAmount = 0.0f;
            break;
            
        case IntensityState::Angry:
            // SAME AS HAPPY but with distortion/effects added at the end
            smoothBlend.setTargetValue(0.6f + blend * 0.4f);
            smoothGhost.setTargetValue(0.6f + ghost * 0.4f);
            smoothSparkle.setTargetValue(0.5f + sparkle * 0.5f);
            smoothNostalgia.setTargetValue(nostalgia * 0.4f);
            wowDepth = 0.2f;
            flutterDepth = 0.1f;
            // Distortion amount for angry mode (controlled by nostalgia param)
            bitcrushAmount = 0.3f + nostalgia * 0.5f;
            break;
            
        default:
            break;
    }
}


//==============================================================================
// PROCESS BLOCK - REAL MAGIC THAT YOU CAN HEAR
//==============================================================================

void PinkNoiseEngine::processBlock(juce::AudioBuffer<float>& buffer)
{
    // FIX #9: Disable denormalized floats for this block
    juce::ScopedNoDenormals noDenormals;
    
    if (currentIntensity == IntensityState::Sad)
    {
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            smoothBlend.getNextValue();
        return;
    }
    
    const int numSamples = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();
    
    // LFO rates
    double wowInc = 0.35 / sampleRate;
    double flutterInc = 5.5 / sampleRate;
    
    for (int i = 0; i < numSamples; ++i)
    {
        float blend = smoothBlend.getNextValue();
        float ghostAmt = smoothGhost.getNextValue();
        float sparkleAmt = smoothSparkle.getNextValue();
        float nostalgiaAmt = smoothNostalgia.getNextValue();
        
        // Get input signal
        float inL = buffer.getSample(0, i);
        float inR = (numChannels > 1) ? buffer.getSample(1, i) : inL;
        
        // FIX #5: Corrected envelope follower
        float inputAbs = juce::jmax(std::abs(inL), std::abs(inR));
        if (inputAbs > inputEnvelope)
            inputEnvelope += envAttack * (inputAbs - inputEnvelope);
        else
            inputEnvelope += envRelease * (inputAbs - inputEnvelope);
        
        // Gate - no spill without signal
        const float gateThreshold = 0.01f;
        bool gated = (inputEnvelope < gateThreshold);
        
        // When gated, just output dry signal
        if (gated)
        {
            // Still need to advance LFOs to avoid discontinuities
            wowPhase += wowInc;
            if (wowPhase >= 1.0) wowPhase -= 1.0;
            flutterPhase += flutterInc;
            if (flutterPhase >= 1.0) flutterPhase -= 1.0;
            continue;
        }
        
        // Envelope gain for controlled noise
        float envGain = (inputEnvelope - gateThreshold) / (0.5f - gateThreshold);
        envGain = juce::jlimit(0.0f, 1.0f, envGain);
        
        // Generate pink noise scaled by envelope
        float noiseL = vossL.next() * envGain * 0.3f;
        float noiseR = vossR.next() * envGain * 0.3f;
        
        //==================================================================
        // LAYER 1: GHOST CHORD - Resonators tuned to playing notes
        //==================================================================
        float ghostL = 0.0f;
        float ghostR = 0.0f;
        
        if (activeResonators > 0 && ghostAmt > 0.01f)
        {
            for (int r = 0; r < MAX_RESONATORS; ++r)
            {
                if (resonatorsL[r].active)
                {
                    float exciteL = inL * 0.5f + noiseL;
                    float exciteR = inR * 0.5f + noiseR;
                    ghostL += resonatorsL[r].process(exciteL);
                    ghostR += resonatorsR[r].process(exciteR);
                }
            }
            float scale = ghostAmt * 0.8f / juce::jmax(1, activeResonators);
            ghostL *= scale;
            ghostR *= scale;
        }
        
        //==================================================================
        // LAYER 2: SPARKLE - Granular shimmer
        //==================================================================
        float sparkleL = 0.0f;
        float sparkleR = 0.0f;
        
        sparkleCloud.write(inL, inR);
        
        if (sparkleAmt > 0.01f)
        {
            sparkleCloud.samplesSinceLastGrain++;
            
            // FIX #10: Hysteresis for grain interval to avoid rapid jumping
            int interval = sparkleCloud.grainInterval;
            static float smoothedEnvelope = 0.0f;
            smoothedEnvelope = smoothedEnvelope * 0.99f + inputEnvelope * 0.01f;
            if (smoothedEnvelope > 0.18f)  // Higher threshold with hysteresis
                interval = static_cast<int>(interval * 0.5f);
            else if (smoothedEnvelope < 0.12f)  // Lower threshold
                interval = sparkleCloud.grainInterval;
            
            if (sparkleCloud.samplesSinceLastGrain >= interval)
            {
                sparkleCloud.triggerGrain(sampleRate);
                sparkleCloud.samplesSinceLastGrain = 0;
            }
            
            sparkleCloud.process(sparkleL, sparkleR);
            sparkleL *= sparkleAmt * 0.7f;
            sparkleR *= sparkleAmt * 0.7f;
        }
        
        //==================================================================
        // LAYER 3: NOSTALGIA - Tape wobble
        //==================================================================
        float nostalgiaL = 0.0f;
        float nostalgiaR = 0.0f;
        
        if (nostalgiaAmt > 0.01f)
        {
            tapeDelayL.write(inL * 0.3f + noiseL);
            tapeDelayR.write(inR * 0.3f + noiseR);
            
            float wow = static_cast<float>(std::sin(wowPhase * 6.283185)) * wowDepth;
            wowPhase += wowInc;
            if (wowPhase >= 1.0) wowPhase -= 1.0;
            
            float flutter = static_cast<float>(std::sin(flutterPhase * 6.283185)) * flutterDepth;
            flutterPhase += flutterInc;
            if (flutterPhase >= 1.0) flutterPhase -= 1.0;
            
            float modulation = wow + flutter;
            
            nostalgiaL = tapeDelayL.readWithModulation(modulation);
            nostalgiaR = tapeDelayR.readWithModulation(modulation * 1.15f);
            
            nostalgiaL *= nostalgiaAmt * 0.6f;
            nostalgiaR *= nostalgiaAmt * 0.6f;
        }
        
        //==================================================================
        // COMBINE
        //==================================================================
        float magicL = ghostL + sparkleL + nostalgiaL;
        float magicR = ghostR + sparkleR + nostalgiaR;
        
        //==================================================================
        // ANGRY MODE - Warm saturation with soft high-cut (FIX #7)
        //==================================================================
        if (currentIntensity == IntensityState::Angry && bitcrushAmount > 0.01f)
        {
            float drive = 1.5f + bitcrushAmount * 2.5f;
            magicL = std::tanh(magicL * drive) * 0.8f;
            magicR = std::tanh(magicR * drive) * 0.8f;
            
            // Soft high-cut to tame harsh sparkle resonance
            angryFilterL.setCutoff(0.15f);  // ~6-7kHz at 44.1kHz
            angryFilterR.setCutoff(0.15f);
            magicL = angryFilterL.processLowPass(magicL);
            magicR = angryFilterR.processLowPass(magicR);
        }
        
        //==================================================================
        // DIFFUSION
        //==================================================================
        for (int d = 0; d < 4; ++d)
        {
            magicL = diffusionL[d].process(magicL);
            magicR = diffusionR[d].process(magicR);
        }
        
        //==================================================================
        // OUTPUT
        //==================================================================
        float outL = inL + magicL * blend;
        float outR = inR + magicR * blend;
        
        buffer.setSample(0, i, outL);
        if (numChannels > 1)
            buffer.setSample(1, i, outR);
    }
}
