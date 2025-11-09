#include "SynthVoice.h"
#include "SynthSound.h"

SynthVoice::SynthVoice(juce::AudioProcessorValueTreeState& apvts)
    : apvts(apvts)
{
    random.setSeedRandomly();
    delayBuffer.resize(88200, 0.0f); // 2 seconds at 44.1kHz
    shimmerBuffer.resize(44100, 0.0f); // 1 second
}

void SynthVoice::prepareToPlay(double newSampleRate, int samplesPerBlock, int numChannels)
{
    sampleRate = newSampleRate;
    ampAdsr.setSampleRate(newSampleRate);
    filterAdsr.setSampleRate(newSampleRate);
    moogFilter.setSampleRate(static_cast<float>(newSampleRate));
    moogFilter.reset();

    // Prepare EQ filters (will set coefficients when note starts)
    auto& f1 = pitchEQChain.get<0>();
    auto& f2 = pitchEQChain.get<1>();
    auto& f3 = pitchEQChain.get<2>();
    f1.reset(); f2.reset(); f3.reset();
}

bool SynthVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*>(sound) != nullptr;
}

// New: Configure peak filters around fundamental and selectable chord tones
void SynthVoice::updatePitchEQ(double baseFreq)
{
    // We boost fundamental and two upper partials / chord tones.
    // For now: fundamental, major third, perfect fifth. Could be parameterized later.
    double third = baseFreq * std::pow(2.0, 4.0/12.0); // +4 semitones (major third)
    double fifth = baseFreq * std::pow(2.0, 7.0/12.0); // +7 semitones (perfect fifth)

    float gainDB = 30.0f; // Strong emphasis to carve pitch from noise
    float q = 8.0f;       // Tight peaks

    auto coeff1 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, baseFreq, q, juce::Decibels::decibelsToGain(gainDB));
    auto coeff2 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, third,   q, juce::Decibels::decibelsToGain(gainDB - 2.0f));
    auto coeff3 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, fifth,   q, juce::Decibels::decibelsToGain(gainDB - 4.0f));

    pitchEQChain.get<0>().coefficients = coeff1;
    pitchEQChain.get<1>().coefficients = coeff2;
    pitchEQChain.get<2>().coefficients = coeff3;
}

void SynthVoice::startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int)
{
    frequency = juce::MidiMessage::getMidiNoteInHertz(midiNoteNumber);
    currentAngle = 0.0;
    level = velocity * 0.8f; // LOUDER BASE LEVEL
    
    // Get ghost intensity for emotion-based sound
    float ghostIntensity = apvts.getRawParameterValue("GHOST_INTENSITY")->load();
    
    // Reset modulation phases
    lfoPhase = 0.0;
    lfoPhase2 = random.nextFloat() * juce::MathConstants<double>::twoPi;
    chaosPhase = 0.0;
    
    // Apply detune
    float detune = apvts.getRawParameterValue("OSC_DETUNE")->load();
    float detuneAmount = 1.0f + (detune * 0.02f);
    frequency *= detuneAmount;
    
    auto cyclesPerSample = frequency / sampleRate;
    angleDelta = cyclesPerSample * 2.0 * juce::MathConstants<double>::pi;

    // Update pitch EQ peaks for noise synthesis
    updatePitchEQ(frequency);

    // Base ADSR values
    float baseAttack = apvts.getRawParameterValue("ATTACK")->load();
    float baseDecay = apvts.getRawParameterValue("DECAY")->load();
    float baseSustain = apvts.getRawParameterValue("SUSTAIN")->load();
    float baseRelease = apvts.getRawParameterValue("RELEASE")->load();
    
    // EXTREME emotion-based modifications
    if (ghostIntensity < 0.25f) // SAD - Drowning in reverb, pitch-shifted down
    {
        ampAdsrParams.attack = baseAttack * 5.0f; // VERY slow swell
        ampAdsrParams.decay = baseDecay * 3.0f;
        ampAdsrParams.sustain = baseSustain * 0.4f;
        ampAdsrParams.release = baseRelease * 6.0f; // Infinite tail
        level *= 1.2f; // Actually louder with all the reverb
        frequency *= 0.5f; // Pitch down an octave for sadness
        updatePitchEQ(frequency); // Reconfigure EQ for shifted pitch
    }
    else if (ghostIntensity < 0.75f) // HAPPY - Classic UFO ghost sine with INSANE modulation
    {
        ampAdsrParams.attack = baseAttack * 0.1f; // Instant
        ampAdsrParams.decay = baseDecay * 0.5f;
        ampAdsrParams.sustain = baseSustain * 1.5f;
        ampAdsrParams.release = baseRelease * 4.0f; // Long ethereal tail
        level *= 1.5f; // LOUD
    }
    else // ANGRY - Absolute chaos, bit crushing, screaming
    {
        ampAdsrParams.attack = 0.001f; // INSTANT ATTACK
        ampAdsrParams.decay = baseDecay * 0.2f;
        ampAdsrParams.sustain = baseSustain * 2.0f;
        ampAdsrParams.release = baseRelease * 0.3f;
        level *= 2.5f; // SCREAM
        frequency *= 1.5f; // Pitch up for aggression
        updatePitchEQ(frequency); // Reconfigure EQ for shifted pitch
    }

    ampAdsr.setParameters(ampAdsrParams);
    ampAdsr.noteOn();
    
    // Base filter ADSR
    float baseFilterAttack = apvts.getRawParameterValue("FILTER_ATTACK")->load();
    float baseFilterDecay = apvts.getRawParameterValue("FILTER_DECAY")->load();
    float baseFilterSustain = apvts.getRawParameterValue("FILTER_SUSTAIN")->load();
    float baseFilterRelease = apvts.getRawParameterValue("FILTER_RELEASE")->load();
    
    if (ghostIntensity < 0.25f)
    {
        filterAdsrParams.attack = baseFilterAttack * 8.0f;
        filterAdsrParams.decay = baseFilterDecay * 4.0f;
        filterAdsrParams.sustain = baseFilterSustain * 0.3f;
        filterAdsrParams.release = baseFilterRelease * 6.0f;
    }
    else if (ghostIntensity < 0.75f)
    {
        filterAdsrParams.attack = baseFilterAttack * 0.5f;
        filterAdsrParams.decay = baseFilterDecay;
        filterAdsrParams.sustain = baseFilterSustain * 1.2f;
        filterAdsrParams.release = baseFilterRelease * 3.0f;
    }
    else
    {
        filterAdsrParams.attack = 0.001f;
        filterAdsrParams.decay = baseFilterDecay * 0.1f;
        filterAdsrParams.sustain = baseFilterSustain * 2.0f;
        filterAdsrParams.release = baseFilterRelease * 0.2f;
    }
    
    filterAdsr.setParameters(filterAdsrParams);
    filterAdsr.noteOn();
}

void SynthVoice::stopNote(float velocity, bool allowTailOff)
{
    ampAdsr.noteOff();
    filterAdsr.noteOff();
    
    if (!allowTailOff || !ampAdsr.isActive())
        clearCurrentNote();
}

void SynthVoice::pitchWheelMoved(int newPitchWheelValue)
{
}

void SynthVoice::controllerMoved(int controllerNumber, int newControllerValue)
{
}

float SynthVoice::getNoiseSample()
{
    // White noise in [-1,1]
    return (random.nextFloat() * 0.25f - 0.125f);
}

float SynthVoice::getOscillatorSample()
{
    int oscType = static_cast<int>(apvts.getRawParameterValue("OSC_TYPE")->load());
    float sample = 0.0f;
    
    switch (oscType)
    {
        case 0: // Sine
            sample = std::sin(currentAngle);
            break;
        case 1: // Saw
            sample = (1.0f - (currentAngle / juce::MathConstants<float>::pi));
            break;
        case 2: // Square
            sample = currentAngle < juce::MathConstants<float>::pi ? 1.0f : -1.0f;
            break;
        case 3: // Triangle
        {
            float phase = currentAngle / (2.0f * juce::MathConstants<float>::pi);
            sample = 4.0f * std::abs(phase - 0.5f) - 1.0f;
            break;
        }
        default:
            sample = std::sin(currentAngle);
            break;
    }
    
    return sample;
}

float SynthVoice::getGhostlyModulation(float ghostIntensity)
{
    // Multiple LFOs at different rates for complex modulation
    float lfo1 = std::sin(lfoPhase);
    float lfo2 = std::sin(lfoPhase2 * 1.618f); // Golden ratio for non-repeating patterns
    float chaos = std::sin(chaosPhase * 7.3f) * std::cos(chaosPhase * 3.7f);
    
    if (ghostIntensity < 0.25f) // SAD - slow, drifting
    {
        return lfo1 * 0.3f + lfo2 * 0.1f;
    }
    else if (ghostIntensity < 0.75f) // HAPPY - UFO warble
    {
        return lfo1 * 0.8f + lfo2 * 0.5f + chaos * 0.3f;
    }
    else // ANGRY - chaotic screaming
    {
        return lfo1 * 1.5f + lfo2 * 1.2f + chaos * 2.0f;
    }
}

float SynthVoice::applySpectralEffects(float sample, float ghostIntensity)
{
    float output = sample;
    
    if (ghostIntensity < 0.25f) // SAD - Shimmer reverb, pitch shift down
    {
        // Write to shimmer buffer
        shimmerBuffer[shimmerWritePos] = output;
        
        // Read with pitch shift (slower = lower pitch)
        shimmerReadPos += 0.7f; // Pitch down
        if (shimmerReadPos >= shimmerBuffer.size())
            shimmerReadPos -= shimmerBuffer.size();
        
        int readIdx = static_cast<int>(shimmerReadPos);
        float shimmer = shimmerBuffer[readIdx] * 0.6f;
        
        // Add octave down for depth
        int octaveDownIdx = (readIdx + shimmerBuffer.size() / 2) % shimmerBuffer.size();
        shimmer += shimmerBuffer[octaveDownIdx] * 0.3f;
        
        output = output * 0.4f + shimmer * 0.6f; // Wet/dry
        
        shimmerWritePos = (shimmerWritePos + 1) % shimmerBuffer.size();
    }
    else if (ghostIntensity < 0.75f) // HAPPY - Classic UFO vibrato + delay
    {
        // Vibrato (pitch modulation)
        float vibrato = std::sin(lfoPhase * 6.0) * 0.02f;
        
        // Delay with feedback
        int delayTime = 22050; // 0.5 seconds
        int readPos = (delayWritePos - delayTime + delayBuffer.size()) % delayBuffer.size();
        float delayed = delayBuffer[readPos];
        
        delayBuffer[delayWritePos] = output + delayed * 0.7f; // High feedback
        output = output * 0.6f + delayed * 0.8f; // Wet
        
        delayWritePos = (delayWritePos + 1) % delayBuffer.size();
    }
    else // ANGRY - Bit crushing, sample & hold chaos
    {
        // Bit crushing
        float bits = 4.0f; // Reduce to 4-bit
        float crushed = std::floor(output * std::pow(2.0f, bits)) / std::pow(2.0f, bits);
        
        // Sample and hold for glitchy stutters
        sampleHoldCounter++;
        if (sampleHoldCounter > 100) // Hold every 100 samples
        {
            sampleHoldValue = crushed;
            sampleHoldCounter = 0;
        }
        
        // Ring modulation for metallic screaming
        float ringMod = std::sin(chaosPhase * 47.0f) * crushed;
        
        output = crushed * 0.5f + sampleHoldValue * 0.3f + ringMod * 0.4f;
    }
    
    return output;
}

void SynthVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (!ampAdsr.isActive())
    {
        clearCurrentNote();
        return;
    }

    // Quick bypass: render a simple oscillator+noise path without heavy processing
    if (bypassEffects)
    {
        while (--numSamples >= 0)
        {
            // Simple signal: noise-only (oscillator removed for bypass)
            float noise = getNoiseSample() * 0.6f; // emphasize noise for the bypass path
            float currentSample = noise * (float)level;


            // Apply chord-pulling EQ so even the bypassed path keeps pitch emphasis
            float eqSample = currentSample;
            eqSample = pitchEQChain.get<0>().processSample(eqSample);
            eqSample = pitchEQChain.get<1>().processSample(eqSample);
            eqSample = pitchEQChain.get<2>().processSample(eqSample);
            currentSample = eqSample * 1.05f; // slight boost after EQ

            // Apply amp envelope gating
            currentSample *= ampAdsr.getNextSample();

            // Mono -> stereo copy
            float leftSample = currentSample;
            float rightSample = currentSample;

            if (outputBuffer.getNumChannels() >= 1)
                outputBuffer.addSample(0, startSample, leftSample);
            if (outputBuffer.getNumChannels() >= 2)
                outputBuffer.addSample(1, startSample, rightSample);


            ++startSample;
        }

        return;
    }

    // Get filter parameters
    float baseCutoff = apvts.getRawParameterValue("FILTER_CUTOFF")->load();
    float resonance = apvts.getRawParameterValue("FILTER_RESONANCE")->load();
    float envAmount = apvts.getRawParameterValue("FILTER_ENV_AMOUNT")->load();

    // Get ghost intensity for emotion-based modulation
    float ghostIntensity = apvts.getRawParameterValue("GHOST_INTENSITY")->load();

    // EXTREME emotion-based filter characteristics
    float cutoffMod = 1.0f;
    float resMod = 1.0f;

    if (ghostIntensity < 0.25f) // SAD - underwater, drowning
    {
        cutoffMod = 0.15f; // VERY dark
        resMod = 0.3f; // Minimal resonance
    }
    else if (ghostIntensity < 0.75f) // HAPPY - UFO ghost, wide open
    {
        cutoffMod = 2.5f; // Super bright
        resMod = 1.8f; // Sweet spot resonance
    }
    else // ANGRY - screaming, tearing
    {
        cutoffMod = 3.0f; // Piercing
        resMod = 3.8f; // Self-oscillating territory
    }

    // LFO speeds based on emotion
    double lfoSpeed = (ghostIntensity < 0.25f) ? 0.3 : (ghostIntensity < 0.75f) ? 5.0 : 13.0;
    double lfoIncrement = (lfoSpeed / sampleRate) * juce::MathConstants<double>::twoPi;

    while (--numSamples >= 0)
    {
        // Get modulation
        float modulation = getGhostlyModulation(ghostIntensity);

        // Start with white noise
        float currentSample = getNoiseSample();

        // Optionally mix in pitched oscillator for clarity (less in SAD, more in HAPPY/ANGRY)
        float oscBlend = (ghostIntensity < 0.25f) ? 0.15f : (ghostIntensity < 0.75f ? 0.35f : 0.5f);
        float oscSample = getOscillatorSample();
        currentSample = currentSample * (1.0f - oscBlend) + oscSample * oscBlend;

        // Apply pitch EQ to sculpt noise into tonal content
        float eqSample = currentSample;
        // ProcessorChain doesn't expose a single-sample processSample method directly,
        // so process the sample through each filter in the chain explicitly.
        eqSample = pitchEQChain.get<0>().processSample(eqSample);
        eqSample = pitchEQChain.get<1>().processSample(eqSample);
        currentSample = eqSample * 1.2f; // Slight boost after EQ

        // Add sub oscillator for thickness (still pitched)
        float subOsc = std::sin(currentAngle * 0.5) * 0.3f * level;
        currentSample += subOsc;
        
        // HAPPY mode: Force sine layering for classic UFO sound
        if (ghostIntensity >= 0.25f && ghostIntensity < 0.75f)
        {
            float sineBase = std::sin(currentAngle) * level * 0.6f;
            sineBase += std::sin(currentAngle * 2.0) * 0.2f * level;
            sineBase += std::sin(currentAngle * 3.0) * 0.1f * level;
            currentSample = currentSample * 0.5f + sineBase * 0.5f;
        }
        
        // Apply pitch modulation from LFO to oscillator phase only
        double pitchMod = 1.0 + (modulation * 0.05); // Vibrato
        double modAngleDelta = angleDelta * pitchMod;
        
        // Apply filter with INSANE envelope modulation
        float filterEnv = filterAdsr.getNextSample();
        float modulatedCutoff = (baseCutoff * cutoffMod) + (filterEnv * envAmount * 15000.0f);
        modulatedCutoff += modulation * 2000.0f; // LFO modulates filter too
        modulatedCutoff = juce::jlimit(20.0f, 20000.0f, modulatedCutoff);
        
        moogFilter.setParameters(modulatedCutoff, resonance * resMod);
        currentSample = moogFilter.process(currentSample);
        
        // Apply spectral effects (delay, shimmer, bit crushing etc.)
        currentSample = applySpectralEffects(currentSample, ghostIntensity);
        
        // ANGRY mode: Hard clipping distortion + extra noise
        if (ghostIntensity >= 0.75f)
        {
            currentSample = std::tanh(currentSample * 4.0f) * 1.5f;
            currentSample += (random.nextFloat() * 2.0f - 1.0f) * 0.15f;
        }
        
        // Apply amp envelope
        currentSample *= ampAdsr.getNextSample();
        
        // Stereo widening
        float leftSample = currentSample;
        float rightSample = currentSample;
        
        if (outputBuffer.getNumChannels() >= 2)
        {
            float stereoMod = std::sin(lfoPhase2) * 0.3f;
            leftSample *= (1.0f + stereoMod);
            rightSample *= (1.0f - stereoMod);
        }
        
        if (outputBuffer.getNumChannels() >= 1)
            outputBuffer.addSample(0, startSample, leftSample);
        if (outputBuffer.getNumChannels() >= 2)
            outputBuffer.addSample(1, startSample, rightSample);
        
        // Advance oscillator phase
        currentAngle += modAngleDelta;
        if (currentAngle >= 2.0 * juce::MathConstants<double>::pi)
            currentAngle -= 2.0 * juce::MathConstants<double>::pi;
        
        // Advance LFO phases
        lfoPhase += lfoIncrement;
        if (lfoPhase >= juce::MathConstants<double>::twoPi)
            lfoPhase -= juce::MathConstants<double>::twoPi;
        
        lfoPhase2 += lfoIncrement * 0.73; // Different rate
        if (lfoPhase2 >= juce::MathConstants<double>::twoPi)
            lfoPhase2 -= juce::MathConstants<double>::twoPi;
        
        chaosPhase += lfoIncrement * 2.3;
        if (chaosPhase >= juce::MathConstants<double>::twoPi)
            chaosPhase -= juce::MathConstants<double>::twoPi;
        
        ++startSample;
    }
}
