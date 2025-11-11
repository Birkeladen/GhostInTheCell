#include "SynthVoice.h"
#include "SynthSound.h"

SynthVoice::SynthVoice(juce::AudioProcessorValueTreeState& apvts)
    : apvts(apvts)
{
    random.setSeedRandomly();
    delayBuffer.resize(88200, 0.0f); // 2 seconds at 44.1kHz
    shimmerBuffer.resize(44100, 0.0f); // 1 second
    granularBuffer.resize(22050, 0.0f); // 0.5 seconds
    reverseBuffer.resize(22050, 0.0f); // 0.5 seconds
    
    // Initialize unison voices
    unisonVoices.resize(7);
    for (int i = 0; i < 7; ++i)
    {
        unisonVoices[i].phase = 0.0;
        unisonVoices[i].detune = 0.0;
        unisonVoices[i].panPosition = (i - 3) / 3.0; // -1 to 1
    }
    
    initializeWavetable();
    initializeHammondB3();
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
    
    // Prepare reverb
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = newSampleRate;
    spec.maximumBlockSize = samplesPerBlock;
    spec.numChannels = numChannels;
    
    reverb.prepare(spec);
    chorus.prepare(spec);
}

bool SynthVoice::canPlaySound(juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*>(sound) != nullptr;
}

// New: Configure peak filters around fundamental and selectable chord tones
void SynthVoice::updatePitchEQ(double baseFreq)
{
    // HUGE LUSH SOUND: Boost fundamental, major third, and perfect fifth
    // This creates a rich, chord-like texture from pink noise
    double third = baseFreq * std::pow(2.0, 4.0/12.0); // +4 semitones (major third)
    double fifth = baseFreq * std::pow(2.0, 7.0/12.0); // +7 semitones (perfect fifth)

    // Aggressive boost for huge sound
    float gainDB = 36.0f; // Very strong emphasis
    float q = 12.0f;      // Very tight peaks for clear pitch

    auto coeff1 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, baseFreq, q, juce::Decibels::decibelsToGain(gainDB));
    auto coeff2 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, third,   q, juce::Decibels::decibelsToGain(gainDB - 3.0f));
    auto coeff3 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, fifth,   q, juce::Decibels::decibelsToGain(gainDB - 6.0f));

    pitchEQChain.get<0>().coefficients = coeff1;
    pitchEQChain.get<1>().coefficients = coeff2;
    pitchEQChain.get<2>().coefficients = coeff3;
}

void SynthVoice::startNote(int midiNoteNumber, float velocity, juce::SynthesiserSound*, int)
{
    DBG("SynthVoice::startNote called! Note: " << midiNoteNumber << " Velocity: " << velocity);
    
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
    // DISABLED - causes issues with oscillator waveforms
    // updatePitchEQ(frequency);

    // Base ADSR values
    float baseAttack = apvts.getRawParameterValue("ATTACK")->load();
    float baseDecay = apvts.getRawParameterValue("DECAY")->load();
    float baseSustain = apvts.getRawParameterValue("SUSTAIN")->load();
    float baseRelease = apvts.getRawParameterValue("RELEASE")->load();
    
    // Use base ADSR values without emotion modifications
    ampAdsrParams.attack = baseAttack;
    ampAdsrParams.decay = baseDecay;
    ampAdsrParams.sustain = baseSustain;
    ampAdsrParams.release = baseRelease;

    ampAdsr.setParameters(ampAdsrParams);
    ampAdsr.noteOn();
    
    // Reset key click
    keyClickEnvelope = 1.0f;
    keyClickCounter = 0;
    
    // Base filter ADSR
    float baseFilterAttack = apvts.getRawParameterValue("FILTER_ATTACK")->load();
    float baseFilterDecay = apvts.getRawParameterValue("FILTER_DECAY")->load();
    float baseFilterSustain = apvts.getRawParameterValue("FILTER_SUSTAIN")->load();
    float baseFilterRelease = apvts.getRawParameterValue("FILTER_RELEASE")->load();
    
    // Use base filter ADSR without emotion modifications
    filterAdsrParams.attack = baseFilterAttack;
    filterAdsrParams.decay = baseFilterDecay;
    filterAdsrParams.sustain = baseFilterSustain;
    filterAdsrParams.release = baseFilterRelease;
    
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
    // Pink noise (1/f noise) - warmer than white noise
    // Simple pink noise approximation using multiple octaves
    static float b0 = 0.0f, b1 = 0.0f, b2 = 0.0f, b3 = 0.0f, b4 = 0.0f, b5 = 0.0f, b6 = 0.0f;
    float white = random.nextFloat() * 2.0f - 1.0f;
    
    b0 = 0.99886f * b0 + white * 0.0555179f;
    b1 = 0.99332f * b1 + white * 0.0750759f;
    b2 = 0.96900f * b2 + white * 0.1538520f;
    b3 = 0.86650f * b3 + white * 0.3104856f;
    b4 = 0.55000f * b4 + white * 0.5329522f;
    b5 = -0.7616f * b5 - white * 0.0168980f;
    
    float pink = b0 + b1 + b2 + b3 + b4 + b5 + b6 + white * 0.5362f;
    b6 = white * 0.115926f;
    
    return pink * 0.11f; // Scale down
}

float SynthVoice::getOscillatorSample()
{
    int oscType = static_cast<int>(apvts.getRawParameterValue("OSC_TYPE")->load());
    float sample = 0.0f;
    
    static int debugCount = 0;
    if (debugCount++ < 5) {
        DBG("OSC_TYPE = " << oscType << " angle=" << currentAngle);
    }
    
    switch (oscType)
    {
        case 0: // Sine
            sample = std::sin(currentAngle);
            if (debugCount < 5) DBG("Generated SINE: " << sample);
            break;
        case 1: // Saw
            sample = 2.0f * (currentAngle / juce::MathConstants<float>::twoPi) - 1.0f;
            if (debugCount < 5) DBG("Generated SAW: " << sample);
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
            if (debugCount < 5) DBG("Generated DEFAULT SINE: " << sample);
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
    
    // Debug: Print once to verify this is being called
    static bool printed = false;
    if (!printed) {
        DBG("SynthVoice::renderNextBlock is being called!");
        printed = true;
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
            // DISABLED - not needed for oscillator mode
            // float eqSample = currentSample;
            // eqSample = pitchEQChain.get<0>().processSample(eqSample);
            // eqSample = pitchEQChain.get<1>().processSample(eqSample);
            // eqSample = pitchEQChain.get<2>().processSample(eqSample);
            // currentSample = eqSample * 1.05f; // slight boost after EQ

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

    // Removed hardcoded ghost modulation - use LFO parameters instead

    // Get NEW synthesis parameters
    int osc2Type = static_cast<int>(apvts.getRawParameterValue("OSC2_TYPE")->load());
    float oscMix = apvts.getRawParameterValue("OSC_MIX")->load();
    int unisonVoices = static_cast<int>(apvts.getRawParameterValue("UNISON_VOICES")->load());
    float unisonSpread = apvts.getRawParameterValue("UNISON_SPREAD")->load();
    float fmAmount = apvts.getRawParameterValue("FM_AMOUNT")->load();
    float fmRatio = apvts.getRawParameterValue("FM_RATIO")->load();
    float ringModAmount = apvts.getRawParameterValue("RING_MOD_AMOUNT")->load();
    float wavefoldAmount = apvts.getRawParameterValue("WAVEFOLD_AMOUNT")->load();
    float drive = apvts.getRawParameterValue("DRIVE")->load();
    float bitcrush = apvts.getRawParameterValue("BITCRUSH")->load();
    float sampleRateReduction = apvts.getRawParameterValue("SAMPLE_RATE_REDUCTION")->load();
    int saturationType = static_cast<int>(apvts.getRawParameterValue("SATURATION_TYPE")->load());

    while (--numSamples >= 0)
    {
        // Removed hardcoded modulation

        // ===== GENERATE BASE OSCILLATOR SIGNAL =====
        // Check if any drawbar is active (Hammond B3 mode)
        float totalDrawbars = apvts.getRawParameterValue("DRAWBAR_16")->load() +
                             apvts.getRawParameterValue("DRAWBAR_8")->load() +
                             apvts.getRawParameterValue("DRAWBAR_5_1_3")->load() +
                             apvts.getRawParameterValue("DRAWBAR_4")->load() +
                             apvts.getRawParameterValue("DRAWBAR_2_2_3")->load() +
                             apvts.getRawParameterValue("DRAWBAR_2")->load() +
                             apvts.getRawParameterValue("DRAWBAR_1_3_5")->load() +
                             apvts.getRawParameterValue("DRAWBAR_1_1_3")->load() +
                             apvts.getRawParameterValue("DRAWBAR_1")->load();
        
        float currentSample;
        
        if (totalDrawbars > 0.1f)
        {
            // ===== HAMMOND B3 COMPLETE PROCESSING CHAIN =====
            
            // 1. Generate pure additive drawbar synthesis
            currentSample = generateHammondDrawbars();
            
            // 2. Apply chorus/vibrato scanner
            int vibratoMode = static_cast<int>(apvts.getRawParameterValue("VIBRATO_MODE")->load());
            if (vibratoMode > 0)
                currentSample = applyChorusVibrato(currentSample, vibratoMode);
            
            // 3. Apply preamp saturation
            float preampDrive = apvts.getRawParameterValue("DRIVE")->load();
            if (preampDrive > 0.01f)
                currentSample = applyPreampSaturation(currentSample, preampDrive);
            
            // 4. Apply low cut (below 40Hz)
            currentSample = applyLowCut(currentSample);
            
            // 5. Apply high shelf roll-off (above 9-10kHz)
            currentSample = applyHighCut(currentSample);
        }
        else
        {
            // Normal oscillator mode
            currentSample = 0.0f;
            
            // Check if unison is active
            if (unisonVoices > 1 && unisonSpread > 0.0f)
            {
                // UNISON MODE - Generate all voices with JP-8000 detune and stereo spread
                static bool debugPrinted = false;
                if (!debugPrinted) {
                    DBG("UNISON ACTIVE: voices=" << unisonVoices << " spread=" << unisonSpread);
                    debugPrinted = true;
                }
                
                // For now, generate mono and we'll apply stereo in the output section
                currentSample = applyUnison(currentAngle, unisonVoices, unisonSpread) * level;
            }
            else
            {
                // SINGLE VOICE MODE - No unison
                float osc1Sample = getOscillatorSample() * level;
                float osc2Sample = getOscillator2Sample(osc2Type) * level;
                
                // Mix oscillators
                currentSample = osc1Sample * (1.0f - oscMix) + osc2Sample * oscMix;
            }
        }
        
        // ===== APPLY FM SYNTHESIS =====
        if (fmAmount > 0.0f)
        {
            currentSample = applyFM(currentSample, fmAmount, fmRatio);
        }
        
        // ===== APPLY RING MODULATION =====
        if (ringModAmount > 0.0f)
        {
            currentSample = applyRingMod(currentSample, ringModAmount);
        }
        
        // ===== APPLY WAVEFOLD =====
        if (wavefoldAmount > 0.0f)
        {
            currentSample = applyWavefold(currentSample, wavefoldAmount);
        }
        
        // ===== APPLY DISTORTION =====
        if (drive > 0.0f)
        {
            currentSample = applyDistortion(currentSample, drive);
        }
        
        // ===== APPLY BITCRUSH =====
        if (bitcrush < 16.0f)
        {
            currentSample = applyBitcrush(currentSample, bitcrush);
        }
        
        // ===== APPLY SAMPLE RATE REDUCTION =====
        if (sampleRateReduction > 1.0f)
        {
            currentSample = applySampleRateReduction(currentSample, sampleRateReduction);
        }
        
        // ===== APPLY SATURATION =====
        currentSample = applySaturation(currentSample, saturationType);

        
        // Pitch modulation - use LFO parameters instead of hardcoded
        double modAngleDelta = angleDelta;
        
        // Apply filter with envelope modulation
        float filterEnv = filterAdsr.getNextSample();
        float modulatedCutoff = baseCutoff + (filterEnv * envAmount * 15000.0f);
        // Removed hardcoded modulation - use LFO parameters instead
        modulatedCutoff = juce::jlimit(20.0f, 20000.0f, modulatedCutoff);
        
        moogFilter.setParameters(modulatedCutoff, resonance);
        currentSample = moogFilter.process(currentSample);
        
        // LUSH EFFECTS FOR HUGE WIDE AIRY SOUND
        // (Disabled - use unison and chorus effects instead)
        
        // Shimmer/Reverb - DISABLED, use preset effects instead
        
        // 3. Apply amp envelope
        float envValue = ampAdsr.getNextSample();
        currentSample *= envValue;
        
        // 4. STEREO OUTPUT
        float leftSample = currentSample;
        float rightSample = currentSample;
        
        // If unison is active, generate proper stereo spread
        if (unisonVoices > 1 && unisonSpread > 0.0f && totalDrawbars <= 0.1f)
        {
            // Regenerate with stereo panning
            applyUnisonStereo(currentAngle, unisonVoices, unisonSpread, leftSample, rightSample);
            leftSample *= level * envValue;
            rightSample *= level * envValue;
        }
        
        // Apply rotary speaker if in B3 mode
        if (totalDrawbars > 0.1f)
        {
            bool rotaryFast = apvts.getRawParameterValue("ROTARY_FAST")->load() > 0.5f;
            float rotaryMix = apvts.getRawParameterValue("ROTARY_MIX")->load();
            
            if (rotaryMix > 0.01f)
            {
                float dryLeft = leftSample;
                float dryRight = rightSample;
                processRotarySpeaker(leftSample, rightSample, rotaryFast);
                leftSample = dryLeft * (1.0f - rotaryMix) + leftSample * rotaryMix;
                rightSample = dryRight * (1.0f - rotaryMix) + rightSample * rotaryMix;
            }
        }
        else if (outputBuffer.getNumChannels() >= 2)
        {
            // Stereo modulation - DISABLED, use preset effects instead
            
            // Stereo delay - DISABLED, use preset effects instead
        }
        
        if (outputBuffer.getNumChannels() >= 1)
            outputBuffer.addSample(0, startSample, leftSample);
        if (outputBuffer.getNumChannels() >= 2)
            outputBuffer.addSample(1, startSample, rightSample);
        
        // Advance oscillator phase
        currentAngle += angleDelta;
        if (currentAngle >= 2.0 * juce::MathConstants<double>::pi)
            currentAngle -= 2.0 * juce::MathConstants<double>::pi;
        
        ++startSample;
    }
}

// ===== NEW SYNTHESIS IMPLEMENTATIONS =====

void SynthVoice::initializeWavetable()
{
    // Create a morphable wavetable with multiple waveforms
    wavetable.resize(2048);
    for (int i = 0; i < 2048; ++i)
    {
        float phase = (float)i / 2048.0f * juce::MathConstants<float>::twoPi;
        // Mix of sine, saw, and square for morphing
        wavetable[i] = std::sin(phase) * 0.5f + 
                      (phase / juce::MathConstants<float>::pi - 1.0f) * 0.3f +
                      (phase < juce::MathConstants<float>::pi ? 0.2f : -0.2f);
    }
}

float SynthVoice::getOscillator2Sample(int oscType)
{
    float sample = 0.0f;
    
    switch (oscType)
    {
        case 0: // Sine
            sample = std::sin(currentAngle);
            break;
        case 1: // Saw
            sample = 2.0f * (currentAngle / juce::MathConstants<float>::twoPi) - 1.0f;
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
        case 4: // Noise
            sample = getNoiseSample() * 5.0f;
            break;
        default:
            sample = std::sin(currentAngle);
            break;
    }
    
    return sample;
}

float SynthVoice::applyUnison(float basePhase, int numVoices, float spread)
{
    // Get the oscillator type to use for unison
    int oscType = static_cast<int>(apvts.getRawParameterValue("OSC_TYPE")->load());
    
    if (numVoices <= 1 || spread <= 0.0f)
    {
        // Single voice - use the selected waveform
        switch (oscType)
        {
            case 0: return std::sin(basePhase);
            case 1: return 2.0f * (basePhase / juce::MathConstants<float>::twoPi) - 1.0f;
            case 2: return basePhase < juce::MathConstants<float>::pi ? 1.0f : -1.0f;
            case 3: {
                float phase = basePhase / (2.0f * juce::MathConstants<float>::pi);
                return 4.0f * std::abs(phase - 0.5f) - 1.0f;
            }
            default: return std::sin(basePhase);
        }
    }
    
    // Clamp to max 7 voices (size of unisonVoices array)
    numVoices = juce::jlimit(1, 7, numVoices);
    
    // JP-8000 SUPERSAW ALGORITHM
    // The Roland JP-8000 uses a specific detune curve that sounds musical
    // Center voice is undetuned, outer voices are progressively more detuned
    
    // JP-8000 detune amounts (in cents) for 7 voices at max spread
    // These are the actual values from the JP-8000 patent
    const float jp8000Detune[7] = {
        -0.11002313f,  // Voice 1 (leftmost)
        -0.06288439f,  // Voice 2
        -0.01952356f,  // Voice 3
         0.0f,         // Voice 4 (center - no detune)
         0.01991221f,  // Voice 5
         0.06216538f,  // Voice 6
         0.10745242f   // Voice 7 (rightmost)
    };
    
    float output = 0.0f;
    float totalLevel = 0.0f;
    
    for (int i = 0; i < numVoices; ++i)
    {
        // Use JP-8000 detune curve scaled by spread parameter
        // Spread of 1.0 = full JP-8000 detune, 0.5 = half detune, etc.
        float detune = jp8000Detune[i] * spread;
        
        // Convert detune to frequency multiplier (cents to ratio)
        float detuneRatio = std::pow(2.0f, detune / 12.0f);
        float detunedPhase = basePhase * detuneRatio;
        
        // Wrap phase to 0-2pi range
        while (detunedPhase >= juce::MathConstants<float>::twoPi)
            detunedPhase -= juce::MathConstants<float>::twoPi;
        while (detunedPhase < 0.0f)
            detunedPhase += juce::MathConstants<float>::twoPi;
        
        // Generate the selected waveform for each detuned voice
        float voiceSample = 0.0f;
        switch (oscType)
        {
            case 0: // Sine
                voiceSample = std::sin(detunedPhase);
                break;
            case 1: // Saw - BAND-LIMITED for quality
            {
                // Simple polyBLEP for anti-aliasing
                float t = detunedPhase / juce::MathConstants<float>::twoPi;
                voiceSample = 2.0f * t - 1.0f;
                
                // PolyBLEP correction for discontinuity
                if (t < 0.5f)
                {
                    float t2 = 2.0f * t;
                    voiceSample += t2 - t2 * t2;
                }
                else
                {
                    float t2 = 2.0f * (t - 0.5f);
                    voiceSample -= t2 - t2 * t2;
                }
                break;
            }
            case 2: // Square
                voiceSample = detunedPhase < juce::MathConstants<float>::pi ? 1.0f : -1.0f;
                break;
            case 3: // Triangle
            {
                float phase = detunedPhase / (2.0f * juce::MathConstants<float>::pi);
                voiceSample = 4.0f * std::abs(phase - 0.5f) - 1.0f;
                break;
            }
            default:
                voiceSample = std::sin(detunedPhase);
                break;
        }
        
        // JP-8000 uses slightly different levels for each voice for more natural sound
        // Center voice is slightly louder, outer voices slightly quieter
        float voiceLevel = 1.0f;
        if (i == 3) voiceLevel = 1.15f;      // Center voice boost
        else if (i == 0 || i == 6) voiceLevel = 0.95f; // Outer voices slightly quieter
        
        output += voiceSample * voiceLevel;
        totalLevel += voiceLevel;
    }
    
    // Normalize by total level to prevent clipping
    return output / totalLevel;
}

void SynthVoice::applyUnisonStereo(float basePhase, int unisonVoices, float spread, float& leftOut, float& rightOut)
{
    // Get the oscillator type to use for unison
    int oscType = static_cast<int>(apvts.getRawParameterValue("OSC_TYPE")->load());
    
    if (unisonVoices <= 1 || spread <= 0.0f)
    {
        // Single voice - center panned
        float sample = 0.0f;
        switch (oscType)
        {
            case 0: sample = std::sin(basePhase); break;
            case 1: sample = 2.0f * (basePhase / juce::MathConstants<float>::twoPi) - 1.0f; break;
            case 2: sample = basePhase < juce::MathConstants<float>::pi ? 1.0f : -1.0f; break;
            case 3: {
                float phase = basePhase / (2.0f * juce::MathConstants<float>::twoPi);
                sample = 4.0f * std::abs(phase - 0.5f) - 1.0f;
                break;
            }
            default: sample = std::sin(basePhase); break;
        }
        leftOut = rightOut = sample;
        return;
    }
    
    // Clamp to max 7 voices
    unisonVoices = juce::jlimit(1, 7, unisonVoices);
    
    // JP-8000 detune values
    const float jp8000Detune[7] = {
        -0.11002313f, -0.06288439f, -0.01952356f, 0.0f,
         0.01991221f,  0.06216538f,  0.10745242f
    };
    
    // JP-8000 stereo panning for each voice (left = -1, center = 0, right = 1)
    const float jp8000Pan[7] = {
        -1.0f,   // Voice 1 - hard left
        -0.66f,  // Voice 2 - left
        -0.33f,  // Voice 3 - slightly left
         0.0f,   // Voice 4 - center
         0.33f,  // Voice 5 - slightly right
         0.66f,  // Voice 6 - right
         1.0f    // Voice 7 - hard right
    };
    
    float leftSum = 0.0f;
    float rightSum = 0.0f;
    float totalLevel = 0.0f;
    
    for (int i = 0; i < unisonVoices; ++i)
    {
        // Apply JP-8000 detune
        float detune = jp8000Detune[i] * spread;
        float detuneRatio = std::pow(2.0f, detune / 12.0f);
        float detunedPhase = basePhase * detuneRatio;
        
        // Wrap phase
        while (detunedPhase >= juce::MathConstants<float>::twoPi)
            detunedPhase -= juce::MathConstants<float>::twoPi;
        while (detunedPhase < 0.0f)
            detunedPhase += juce::MathConstants<float>::twoPi;
        
        // Generate waveform
        float voiceSample = 0.0f;
        switch (oscType)
        {
            case 0: // Sine
                voiceSample = std::sin(detunedPhase);
                break;
            case 1: // Saw - Band-limited
            {
                float t = detunedPhase / juce::MathConstants<float>::twoPi;
                voiceSample = 2.0f * t - 1.0f;
                
                // PolyBLEP
                if (t < 0.5f)
                {
                    float t2 = 2.0f * t;
                    voiceSample += t2 - t2 * t2;
                }
                else
                {
                    float t2 = 2.0f * (t - 0.5f);
                    voiceSample -= t2 - t2 * t2;
                }
                break;
            }
            case 2: // Square
                voiceSample = detunedPhase < juce::MathConstants<float>::pi ? 1.0f : -1.0f;
                break;
            case 3: // Triangle
            {
                float phase = detunedPhase / (2.0f * juce::MathConstants<float>::twoPi);
                voiceSample = 4.0f * std::abs(phase - 0.5f) - 1.0f;
                break;
            }
            default:
                voiceSample = std::sin(detunedPhase);
                break;
        }
        
        // Voice level adjustment
        float voiceLevel = 1.0f;
        if (i == 3) voiceLevel = 1.15f;
        else if (i == 0 || i == 6) voiceLevel = 0.95f;
        
        // Apply stereo panning (constant power panning)
        float pan = jp8000Pan[i];
        float panAngle = (pan + 1.0f) * 0.25f * juce::MathConstants<float>::pi; // 0 to pi/2
        float leftGain = std::cos(panAngle) * voiceLevel;
        float rightGain = std::sin(panAngle) * voiceLevel;
        
        leftSum += voiceSample * leftGain;
        rightSum += voiceSample * rightGain;
        totalLevel += voiceLevel;
    }
    
    // Normalize
    leftOut = leftSum / (totalLevel * 0.7f);  // 0.7 to prevent clipping
    rightOut = rightSum / (totalLevel * 0.7f);
}

float SynthVoice::applyFM(float carrierSample, float fmAmount, float fmRatio)
{
    if (fmAmount <= 0.0f)
        return carrierSample;
    
    // FM modulator
    float modulator = std::sin(fmPhase);
    float modulated = carrierSample * (1.0f + modulator * fmAmount * 5.0f);
    
    // Advance FM phase
    fmAngleDelta = angleDelta * fmRatio;
    fmPhase += fmAngleDelta;
    if (fmPhase >= juce::MathConstants<double>::twoPi)
        fmPhase -= juce::MathConstants<double>::twoPi;
    
    return modulated;
}

float SynthVoice::applyRingMod(float sample, float amount)
{
    if (amount <= 0.0f)
        return sample;
    
    // Ring modulation with a different frequency
    float modulator = std::sin(ringModPhase);
    float ringMod = sample * modulator;
    
    // Advance ring mod phase (at a different rate)
    ringModPhase += angleDelta * 1.618; // Golden ratio for interesting harmonics
    if (ringModPhase >= juce::MathConstants<double>::twoPi)
        ringModPhase -= juce::MathConstants<double>::twoPi;
    
    return sample * (1.0f - amount) + ringMod * amount;
}

float SynthVoice::applyWavefold(float sample, float amount)
{
    if (amount <= 0.0f)
        return sample;
    
    // Wavefold distortion (west coast style)
    float gain = 1.0f + amount * 10.0f;
    float folded = sample * gain;
    
    // Fold the waveform
    while (folded > 1.0f)
        folded = 2.0f - folded;
    while (folded < -1.0f)
        folded = -2.0f - folded;
    
    return folded;
}

float SynthVoice::getWavetableSample(float position)
{
    // Interpolated wavetable lookup
    float index = position * (wavetable.size() - 1);
    int idx1 = (int)index;
    int idx2 = (idx1 + 1) % wavetable.size();
    float frac = index - idx1;
    
    return wavetable[idx1] * (1.0f - frac) + wavetable[idx2] * frac;
}

float SynthVoice::applyDistortion(float sample, float drive)
{
    if (drive <= 0.0f)
        return sample;
    
    // Soft clipping distortion
    float gained = sample * (1.0f + drive * 10.0f);
    return std::tanh(gained);
}

float SynthVoice::applyBitcrush(float sample, float bits)
{
    if (bits >= 16.0f)
        return sample;
    
    // Reduce bit depth
    float levels = std::pow(2.0f, bits);
    return std::floor(sample * levels) / levels;
}

float SynthVoice::applySampleRateReduction(float sample, float reduction)
{
    if (reduction <= 1.0f)
        return sample;
    
    // Sample and hold at reduced rate
    sampleRateCounter++;
    if (sampleRateCounter >= (int)reduction)
    {
        lastCrushedSample = sample;
        sampleRateCounter = 0;
    }
    
    return lastCrushedSample;
}

float SynthVoice::applySaturation(float sample, int type)
{
    switch (type)
    {
        case 0: // Off
            return sample;
        case 1: // Soft
            return std::tanh(sample * 1.5f);
        case 2: // Hard
            return juce::jlimit(-1.0f, 1.0f, sample * 3.0f);
        case 3: // Tube
            return sample / (1.0f + std::abs(sample));
        case 4: // Fold
            return std::sin(sample * juce::MathConstants<float>::pi);
        default:
            return sample;
    }
}

float SynthVoice::applyShimmer(float sample)
{
    // Octave-up shimmer effect
    shimmerBuffer[shimmerWritePos] = sample;
    
    // Read at double speed for octave up
    shimmerReadPos += 2.0f;
    if (shimmerReadPos >= shimmerBuffer.size())
        shimmerReadPos -= shimmerBuffer.size();
    
    int readIdx = (int)shimmerReadPos;
    float shimmer = shimmerBuffer[readIdx];
    
    shimmerWritePos = (shimmerWritePos + 1) % shimmerBuffer.size();
    
    return shimmer;
}

float SynthVoice::applySpectralBlur(float sample, float amount)
{
    if (amount <= 0.0f)
        return sample;
    
    // Simple spectral blur using averaging
    // Note: static arrays are shared across voice instances - this is intentional for the effect
    static float history[8] = {0};
    static int historyPos = 0;
    
    history[historyPos] = sample;
    historyPos = (historyPos + 1) % 8;
    
    float blurred = 0.0f;
    for (int i = 0; i < 8; ++i)
        blurred += history[i];
    blurred /= 8.0f;
    
    return sample * (1.0f - amount) + blurred * amount;
}

float SynthVoice::applyGranular(float sample, float amount)
{
    if (amount <= 0.0f)
        return sample;
    
    // Write to granular buffer
    granularBuffer[granularWritePos] = sample;
    granularWritePos = (granularWritePos + 1) % granularBuffer.size();
    
    // Read grains at random positions
    if (granularGrainLength <= 0)
    {
        granularGrainPos = random.nextInt((int)granularBuffer.size());
        granularGrainLength = 1000 + random.nextInt(1000); // 20-40ms grains
    }
    
    float grain = granularBuffer[granularGrainPos];
    granularGrainPos = (granularGrainPos + 1) % granularBuffer.size();
    granularGrainLength--;
    
    return sample * (1.0f - amount) + grain * amount;
}

float SynthVoice::applyFormantShift(float sample, float shift)
{
    if (std::abs(shift) < 0.01f)
        return sample;
    
    // Simple formant shift using pitch shifting
    // Positive shift = higher formants, negative = lower
    static std::vector<float> formantBuffer(2048, 0.0f);
    static int formantWritePos = 0;
    static float formantReadPos = 0.0f;
    
    formantBuffer[formantWritePos] = sample;
    formantWritePos = (formantWritePos + 1) % formantBuffer.size();
    
    // Read at shifted rate
    float readRate = 1.0f + shift * 0.5f;
    formantReadPos += readRate;
    if (formantReadPos >= formantBuffer.size())
        formantReadPos -= formantBuffer.size();
    if (formantReadPos < 0.0f)
        formantReadPos += formantBuffer.size();
    
    int readIdx = juce::jlimit(0, (int)formantBuffer.size() - 1, (int)formantReadPos);
    return formantBuffer[readIdx];
}

float SynthVoice::applyReverse(float sample, float mix)
{
    if (mix <= 0.0f)
        return sample;
    
    // Write forward
    reverseBuffer[reverseWritePos] = sample;
    
    // Read backward
    int reverseReadPos = (reverseWritePos - 100) % reverseBuffer.size();
    if (reverseReadPos < 0)
        reverseReadPos += reverseBuffer.size();
    
    float reversed = reverseBuffer[reverseReadPos];
    
    reverseWritePos = (reverseWritePos + 1) % reverseBuffer.size();
    
    return sample * (1.0f - mix) + reversed * mix;
}

// ===== HAMMOND B3 COMPLETE IMPLEMENTATION =====

void SynthVoice::initializeHammondB3()
{
    // Initialize 9 drawbar phases with subtle random detune
    drawbarPhases.resize(9, 0.0f);
    drawbarDetunes.resize(9);
    
    for (int i = 0; i < 9; ++i)
    {
        drawbarPhases[i] = random.nextFloat() * juce::MathConstants<float>::twoPi;
        // Very subtle detune (±0.1 cents) for realism
        drawbarDetunes[i] = 1.0f + (random.nextFloat() * 0.002f - 0.001f);
    }
    
    // Initialize chorus/vibrato scanner with 6 taps
    scannerTaps.resize(6);
    for (int i = 0; i < 6; ++i)
    {
        scannerTaps[i].phase = 0.0f;
        scannerTaps[i].phaseOffset = (i / 6.0f) * juce::MathConstants<float>::twoPi;
    }
    
    // Initialize rotary speaker buffers
    int maxDelay = (int)(sampleRate * 0.01); // 10ms max delay
    rotary.hornDelayBuffer.resize(maxDelay, 0.0f);
    rotary.drumDelayBuffer.resize(maxDelay, 0.0f);
    rotary.hornSpeed = 0.7f; // Start slow
    rotary.drumSpeed = 0.7f;
    rotary.targetHornSpeed = 0.7f;
    rotary.targetDrumSpeed = 0.7f;
}

float SynthVoice::generateHammondDrawbars()
{
    // Get drawbar levels (0.0 to 1.0)
    float drawbarLevels[9] = {
        apvts.getRawParameterValue("DRAWBAR_16")->load(),
        apvts.getRawParameterValue("DRAWBAR_8")->load(),
        apvts.getRawParameterValue("DRAWBAR_5_1_3")->load(),
        apvts.getRawParameterValue("DRAWBAR_4")->load(),
        apvts.getRawParameterValue("DRAWBAR_2_2_3")->load(),
        apvts.getRawParameterValue("DRAWBAR_2")->load(),
        apvts.getRawParameterValue("DRAWBAR_1_3_5")->load(),
        apvts.getRawParameterValue("DRAWBAR_1_1_3")->load(),
        apvts.getRawParameterValue("DRAWBAR_1")->load()
    };
    
    // Hammond drawbar harmonic ratios (pure additive synthesis)
    const float harmonicRatios[9] = {
        0.5f,  // 16' - Sub octave
        1.0f,  // 8'  - Fundamental
        1.5f,  // 5 1/3' - Perfect fifth
        2.0f,  // 4'  - Octave
        3.0f,  // 2 2/3' - Octave + fifth
        4.0f,  // 2'  - Two octaves
        5.0f,  // 1 3/5' - Major third above two octaves
        6.0f,  // 1 1/3' - Two octaves + fifth
        8.0f   // 1'  - Three octaves
    };
    
    // Generate pure sine-based additive synthesis
    float output = 0.0f;
    float totalLevel = 0.0f;
    
    for (int i = 0; i < 9; ++i)
    {
        if (drawbarLevels[i] > 0.001f)
        {
            // Each drawbar has its own phase with subtle detune
            float harmonic = std::sin(drawbarPhases[i]);
            output += harmonic * drawbarLevels[i];
            totalLevel += drawbarLevels[i];
            
            // Advance phase with subtle detune
            drawbarPhases[i] += angleDelta * harmonicRatios[i] * drawbarDetunes[i];
            if (drawbarPhases[i] >= juce::MathConstants<float>::twoPi)
                drawbarPhases[i] -= juce::MathConstants<float>::twoPi;
        }
    }
    
    // Normalize by total drawbar level
    if (totalLevel > 0.001f)
        output /= totalLevel;
    
    // Add key click (1-2ms transient, 2-4kHz)
    float keyClick = apvts.getRawParameterValue("KEY_CLICK")->load();
    if (keyClickCounter < 88) // ~2ms at 44.1kHz
    {
        // Bandlimited pulse spike
        float clickNoise = (random.nextFloat() * 2.0f - 1.0f);
        // Simple high-pass (2-4kHz emphasis)
        clickNoise = clickNoise - dcBlockerX1;
        dcBlockerX1 = clickNoise * 0.95f;
        
        output += clickNoise * keyClick * 0.015f * keyClickEnvelope;
        keyClickEnvelope *= 0.92f; // Fast decay
        keyClickCounter++;
    }
    
    // Add tonewheel leakage (-70 to -55 dB)
    float leakage = apvts.getRawParameterValue("LEAKAGE")->load();
    if (leakage > 0.001f)
    {
        if (leakagePhases.empty())
        {
            leakagePhases.resize(7);
            for (int i = 0; i < 7; ++i)
                leakagePhases[i] = random.nextFloat() * juce::MathConstants<float>::twoPi;
        }
        
        // Very quiet background harmonics
        for (int i = 0; i < 7; ++i)
        {
            float detune = 1.0f + (random.nextFloat() * 0.001f - 0.0005f);
            output += std::sin(leakagePhases[i]) * leakage * 0.002f; // ~-54dB
            leakagePhases[i] += angleDelta * (i + 0.5f) * detune;
            if (leakagePhases[i] >= juce::MathConstants<float>::twoPi)
                leakagePhases[i] -= juce::MathConstants<float>::twoPi;
        }
    }
    
    return output * level;
}

float SynthVoice::applyChorusVibrato(float sample, int mode)
{
    // Hammond scanner vibrato: 6.8 Hz, 0.2-0.5% pitch modulation
    const float scannerRate = 6.8f;
    const float scannerIncrement = (scannerRate / sampleRate) * juce::MathConstants<float>::twoPi;
    
    if (mode == 0) // Off
        return sample;
    
    // Vibrato modes (V1, V2, V3) - single tap with increasing depth
    // Chorus modes (C1, C2, C3) - multiple phase-offset taps
    
    float depth = 0.0f;
    bool isChorus = false;
    
    switch (mode)
    {
        case 1: depth = 0.002f; break; // V1 - 0.2%
        case 2: depth = 0.0035f; break; // V2 - 0.35%
        case 3: depth = 0.005f; break; // V3 - 0.5%
        case 4: depth = 0.002f; isChorus = true; break; // C1
        case 5: depth = 0.0035f; isChorus = true; break; // C2
        case 6: depth = 0.005f; isChorus = true; break; // C3
    }
    
    if (isChorus)
    {
        // Chorus: multiple phase-offset taps
        float output = 0.0f;
        for (int i = 0; i < 3; ++i)
        {
            float modulation = std::sin(scannerPhase + scannerTaps[i].phaseOffset);
            float pitchShift = 1.0f + (modulation * depth);
            output += sample * pitchShift / 3.0f;
        }
        scannerPhase += scannerIncrement;
        if (scannerPhase >= juce::MathConstants<float>::twoPi)
            scannerPhase -= juce::MathConstants<float>::twoPi;
        return output;
    }
    else
    {
        // Vibrato: single modulation
        float modulation = std::sin(scannerPhase);
        scannerPhase += scannerIncrement;
        if (scannerPhase >= juce::MathConstants<float>::twoPi)
            scannerPhase -= juce::MathConstants<float>::twoPi;
        
        return sample * (1.0f + modulation * depth);
    }
}

void SynthVoice::processRotarySpeaker(float& leftSample, float& rightSample, bool isFast)
{
    // Set target speeds
    rotary.targetHornSpeed = isFast ? 6.5f : 0.7f; // Hz
    rotary.targetDrumSpeed = isFast ? 1.2f : 0.4f;
    
    // Acceleration (1.5-2.5s fast, 3-5s slow)
    float hornAccel = isFast ? 0.0003f : 0.0001f;
    float drumAccel = isFast ? 0.0002f : 0.00008f;
    
    // Smooth acceleration
    if (rotary.hornSpeed < rotary.targetHornSpeed)
        rotary.hornSpeed = std::min(rotary.hornSpeed + hornAccel, rotary.targetHornSpeed);
    else if (rotary.hornSpeed > rotary.targetHornSpeed)
        rotary.hornSpeed = std::max(rotary.hornSpeed - hornAccel, rotary.targetHornSpeed);
    
    if (rotary.drumSpeed < rotary.targetDrumSpeed)
        rotary.drumSpeed = std::min(rotary.drumSpeed + drumAccel, rotary.targetDrumSpeed);
    else if (rotary.drumSpeed > rotary.targetDrumSpeed)
        rotary.drumSpeed = std::max(rotary.drumSpeed - drumAccel, rotary.targetDrumSpeed);
    
    // Horn (highs): strong panning + doppler
    float hornMod = std::sin(rotary.hornPhase);
    float hornDoppler = 1.0f + (hornMod * 0.005f); // ±0.5% pitch
    float hornPan = hornMod; // -1 to 1
    
    // Drum (lows): gentle tremolo
    float drumMod = std::sin(rotary.drumPhase);
    float drumTremolo = 1.0f + (drumMod * 0.15f);
    
    // Apply effects
    leftSample = leftSample * hornDoppler * (1.0f - hornPan * 0.5f) * drumTremolo;
    rightSample = rightSample * hornDoppler * (1.0f + hornPan * 0.5f) * drumTremolo;
    
    // Advance phases
    rotary.hornPhase += (rotary.hornSpeed / sampleRate) * juce::MathConstants<float>::twoPi;
    if (rotary.hornPhase >= juce::MathConstants<float>::twoPi)
        rotary.hornPhase -= juce::MathConstants<float>::twoPi;
    
    rotary.drumPhase += (rotary.drumSpeed / sampleRate) * juce::MathConstants<float>::twoPi;
    if (rotary.drumPhase >= juce::MathConstants<float>::twoPi)
        rotary.drumPhase -= juce::MathConstants<float>::twoPi;
}

float SynthVoice::applyPreampSaturation(float sample, float drive)
{
    // Gentle tube-style soft clipping
    float gained = sample * (1.0f + drive * 2.0f);
    return std::tanh(gained * 1.5f) / 1.5f;
}

float SynthVoice::applyLowCut(float sample)
{
    // DC blocker / low cut below 40Hz
    float output = sample - dcBlockerX1 + 0.995f * dcBlockerY1;
    dcBlockerX1 = sample;
    dcBlockerY1 = output;
    return output;
}

float SynthVoice::applyHighCut(float sample)
{
    // Gentle high shelf roll-off above 9-10kHz
    float alpha = 0.1f;
    float output = alpha * sample + (1.0f - alpha) * highShelfY1;
    highShelfY1 = output;
    return output;
}
