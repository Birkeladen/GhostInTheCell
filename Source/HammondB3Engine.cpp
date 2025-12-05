/*
  ==============================================================================
    HammondB3Engine.cpp
    
    Authentic Hammond B3 organ synthesis engine implementation.
  ==============================================================================
*/

#include "HammondB3Engine.h"

HammondB3Engine::HammondB3Engine()
{
    random.setSeedRandomly();
    
    // Initialize drawbar phases
    drawbarPhases.resize(9, 0.0f);
    drawbarDetunes.resize(9);
    
    // Minimal tonewheel imperfections - barely perceptible, no audible beating
    static const float detuneRanges[9] = {
        0.00012f,  // 16' - sub-octave
        0.00010f,  // 5-1/3' - fifth
        0.00005f,  // 8' - fundamental, tightest tolerance
        0.00008f,  // 4' - octave
        0.00008f,  // 2-2/3' - twelfth
        0.00008f,  // 2' - two octaves
        0.00010f,  // 1-3/5' - seventeenth
        0.00012f,  // 1-1/3' - nineteenth
        0.00015f   // 1' - three octaves
    };
    
    for (int i = 0; i < 9; ++i)
    {
        drawbarPhases[i] = 0.0f;
        drawbarDetunes[i] = 1.0f + (random.nextFloat() * 2.0f - 1.0f) * detuneRanges[i];
    }
    
    // Initialize leakage phases (random start for each fixed tonewheel)
    leakagePhases.resize(NUM_LEAKAGE_PHASES);
    for (int i = 0; i < NUM_LEAKAGE_PHASES; ++i)
    {
        leakagePhases[i] = random.nextFloat() * juce::MathConstants<float>::twoPi;
    }
    
    // Initialize scanner delay line (will be resized in prepareToPlay)
    scannerDelayLine.resize(882, 0.0f);
    scannerWritePos = 0;
    scannerPhase = 0.0f;
    
    // Initialize scanner taps - 6 taps at 60° intervals with mechanical irregularities
    // Real B3 scanner disc has slight manufacturing variations
    static const float tapLevelVariations[NUM_TAPS] = { 
        1.02f, 0.97f, 1.01f, 0.98f, 1.03f, 0.99f  // Uneven tap levels
    };
    float totalLevel = 0.0f;
    for (int i = 0; i < NUM_TAPS; ++i)
        totalLevel += tapLevelVariations[i];
    
    for (int i = 0; i < NUM_TAPS; ++i)
    {
        scannerTaps[i].phaseOffset = juce::MathConstants<float>::twoPi * (i / 6.0f);
        scannerTaps[i].level = tapLevelVariations[i] / totalLevel;  // Normalize but keep variation
    }
    
    smoothedWetMix = 0.0f;
}

void HammondB3Engine::prepareToPlay(double newSampleRate, int /*samplesPerBlock*/)
{
    sampleRate = newSampleRate;
    
    // Scanner delay line: 20ms buffer for vibrato/chorus
    int scannerBufferSize = static_cast<int>(sampleRate * 0.020);
    scannerDelayLine.resize(scannerBufferSize, 0.0f);
    scannerWritePos = 0;
    
    // Leslie rotary delay buffers: separate for horn and drum
    int hornBufferSize = static_cast<int>(sampleRate * 0.015);  // 15ms for horn doppler
    int drumBufferSize = static_cast<int>(sampleRate * 0.008);  // 8ms for drum (less doppler)
    rotary.hornDelayBuffer.resize(hornBufferSize, 0.0f);
    rotary.drumDelayBuffer.resize(drumBufferSize, 0.0f);
    rotary.hornWritePos = 0;
    rotary.drumWritePos = 0;
}

void HammondB3Engine::reset()
{
    // Reset all phases
    for (int i = 0; i < 9; ++i)
        drawbarPhases[i] = 0.0f;
    
    for (int i = 0; i < 7; ++i)
        leakagePhases[i] = random.nextFloat() * juce::MathConstants<float>::twoPi;
    
    // Reset scanner delay line
    std::fill(scannerDelayLine.begin(), scannerDelayLine.end(), 0.0f);
    scannerWritePos = 0;
    scannerPhase = 0.0f;
    
    // Reset rotary buffers (both horn and drum)
    std::fill(rotary.hornDelayBuffer.begin(), rotary.hornDelayBuffer.end(), 0.0f);
    std::fill(rotary.drumDelayBuffer.begin(), rotary.drumDelayBuffer.end(), 0.0f);
    rotary.hornWritePos = 0;
    rotary.drumWritePos = 0;
    rotary.prevHornLeft = 0.0f;
    rotary.prevHornRight = 0.0f;
    rotary.hornPhase = 0.0f;
    rotary.drumPhase = 0.0f;
    
    // Reset filter states
    keyClickFilterX1 = 0.0f;
    dcBlockerX1 = dcBlockerY1 = highShelfY1 = 0.0f;
}

void HammondB3Engine::noteOn(int midiNote, float velocity)
{
    frequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);
    angleDelta = (frequency / sampleRate) * juce::MathConstants<double>::twoPi;
    level = velocity;
    currentMidiNote = midiNote;
    
    // Simulate engaging spinning tonewheels at random points in their rotation
    // Real B3 tonewheels never stop - pressing a key closes a circuit to an already-spinning wheel
    // Randomizing phase prevents the "machine gun" effect from constructive interference
    for (int i = 0; i < 9; ++i)
        drawbarPhases[i] = random.nextFloat() * juce::MathConstants<float>::twoPi;
    
    // Key click - prevent hard retrigger spikes on fast repeats
    if (keyClickCounter < KEY_CLICK_SAMPLES)
    {
        // Previous click still running - just gently boost envelope
        keyClickEnvelope = std::max(keyClickEnvelope, 0.5f);
    }
    else
    {
        keyClickEnvelope = 0.75f;
        keyClickCounter = 0;
    }
    
    // Percussion (only triggers if key was fully released)
    if (percussionEnabled && lastNoteReleased)
    {
        percussionEnvelope = 1.0f;
        percussionActive = true;
    }
    lastNoteReleased = false;
}

void HammondB3Engine::noteOff(int /*midiNote*/)
{
    lastNoteReleased = true;
}

void HammondB3Engine::updateParameters(juce::AudioProcessorValueTreeState& apvts)
{
    // Drawbar levels
    drawbarLevels[0] = apvts.getRawParameterValue("DRAWBAR_16")->load();
    drawbarLevels[1] = apvts.getRawParameterValue("DRAWBAR_5_1_3")->load();
    drawbarLevels[2] = apvts.getRawParameterValue("DRAWBAR_8")->load();
    drawbarLevels[3] = apvts.getRawParameterValue("DRAWBAR_4")->load();
    drawbarLevels[4] = apvts.getRawParameterValue("DRAWBAR_2_2_3")->load();
    drawbarLevels[5] = apvts.getRawParameterValue("DRAWBAR_2")->load();
    drawbarLevels[6] = apvts.getRawParameterValue("DRAWBAR_1_3_5")->load();
    drawbarLevels[7] = apvts.getRawParameterValue("DRAWBAR_1_1_3")->load();
    drawbarLevels[8] = apvts.getRawParameterValue("DRAWBAR_1")->load();
    
    // Key click and leakage
    keyClickLevel = apvts.getRawParameterValue("KEY_CLICK")->load();
    leakageLevel = apvts.getRawParameterValue("LEAKAGE")->load();
    
    // Vibrato/Chorus mode
    vibratoMode = static_cast<int>(apvts.getRawParameterValue("VIBRATO_MODE")->load());
    
    // Rotary speaker
    rotaryFast = apvts.getRawParameterValue("ROTARY_FAST")->load() > 0.5f;
    rotaryMix = apvts.getRawParameterValue("ROTARY_MIX")->load();
    rotaryEnabled = rotaryMix > 0.01f;
    
    // Preamp drive
    preampDrive = apvts.getRawParameterValue("DRIVE")->load();
    
    // Percussion (check if parameters exist)
    auto* percOnParam = apvts.getRawParameterValue("PERCUSSION_ON");
    auto* percHarmParam = apvts.getRawParameterValue("PERCUSSION_HARMONIC");
    auto* percVolParam = apvts.getRawParameterValue("PERCUSSION_VOLUME");
    auto* percDecayParam = apvts.getRawParameterValue("PERCUSSION_DECAY");
    
    percussionEnabled = (percOnParam != nullptr) && (percOnParam->load() > 0.5f);
    percussionHarmonic = (percHarmParam != nullptr) ? static_cast<int>(percHarmParam->load()) : 0;
    // Percussion volume: 0 = soft (0.5), 1 = normal (1.0), or use actual value if continuous
    if (percVolParam != nullptr)
    {
        float volVal = percVolParam->load();
        percussionVolume = (volVal < 0.5f) ? 0.5f : 1.0f;  // Binary soft/normal like real B3
    }
    else
    {
        percussionVolume = 1.0f;
    }
    
    // Fixed percussion decay: 0 = fast (~200ms), 1 = slow (~500ms)
    // Authentic B3 fast decay is punchy, slow is more sustained
    if (percDecayParam != nullptr)
    {
        float decayVal = percDecayParam->load();
        // Sample-rate independent decay calculation
        // Fast: ~200ms, Slow: ~500ms to reach -60dB
        float decayTimeMs = (decayVal < 0.5f) ? 200.0f : 500.0f;
        float decaySamples = (decayTimeMs / 1000.0f) * static_cast<float>(sampleRate);
        // -60dB = 0.001, so we need exp(-6.9/samples) per sample
        percussionDecayRate = std::exp(-6.9f / decaySamples);
    }
    else
    {
        percussionDecayRate = 0.9985f;  // Default ~250ms
    }
}

float HammondB3Engine::processSample(double /*phase*/, double /*frequency*/, float /*velocity*/)
{
    // Generate drawbar synthesis
    float sample = generateDrawbars();
    
    // Apply chorus/vibrato
    if (vibratoMode > 0)
        sample = applyChorusVibrato(sample);
    
    // Apply preamp saturation
    if (preampDrive > 0.01f)
        sample = applyPreampSaturation(sample);
    
    // Apply filters
    sample = applyLowCut(sample);
    sample = applyHighCut(sample);
    
    // Scale for polyphony while keeping audible level
    return sample * 1.0f;  // Full level - let master volume control overall
}

void HammondB3Engine::processSampleStereo(double phase, double freq, float vel,
                                          float& leftOut, float& rightOut)
{
    float mono = processSample(phase, freq, vel);
    leftOut = mono;
    rightOut = mono;
    
    // Apply rotary speaker for stereo
    if (rotaryEnabled)
    {
        float dryLeft = leftOut;
        float dryRight = rightOut;
        processRotarySpeaker(leftOut, rightOut);
        leftOut = dryLeft * (1.0f - rotaryMix) + leftOut * rotaryMix;
        rightOut = dryRight * (1.0f - rotaryMix) + rightOut * rotaryMix;
    }
    
    // Final hard limiter to catch any remaining spikes
    leftOut = juce::jlimit(-1.0f, 1.0f, leftOut);
    rightOut = juce::jlimit(-1.0f, 1.0f, rightOut);
}

float HammondB3Engine::generateDrawbars()
{
    float output = 0.0f;
    
    // Real B3 tonewheel cap is roughly note #91 (~5919Hz)
    // Higher harmonics "fold back" to the octave below
    const float maxFreq = 5920.0f;
    
    // Sum tonewheels - no normalization, real B3 sums into passive bus
    for (int i = 0; i < 9; ++i)
    {
        float dbLevel = drawbarLevels[i];
        
        // Real B3: 8' drawbar (index 2) is ALWAYS disabled when percussion is ON
        if (percussionEnabled && i == 2)
            dbLevel = 0.0f;
        
        // Calculate effective harmonic ratio with foldback
        float harmonicRatio = harmonicRatios[i];
        float targetFreq = static_cast<float>(frequency) * harmonicRatio;
        
        // Foldback: if harmonic exceeds tonewheel limit, drop it down an octave
        while (targetFreq > maxFreq)
        {
            targetFreq *= 0.5f;
            harmonicRatio *= 0.5f;
        }
        
        if (dbLevel > 0.001f)
        {
            float harmonic = std::sin(drawbarPhases[i]);
            output += harmonic * dbLevel;
        }
        
        // Always advance phase using the (possibly folded) ratio
        drawbarPhases[i] += static_cast<float>(angleDelta * harmonicRatio * drawbarDetunes[i]);
        if (drawbarPhases[i] >= juce::MathConstants<float>::twoPi)
            drawbarPhases[i] -= juce::MathConstants<float>::twoPi;
    }
    
    // Add percussion
    if (percussionEnabled && percussionActive && percussionEnvelope > 0.001f)
    {
        int percIndex = (percussionHarmonic == 0) ? 3 : 4;
        if (percIndex < static_cast<int>(drawbarPhases.size()))
        {
            float percHarmonic = std::sin(drawbarPhases[percIndex]);
            output += percHarmonic * percussionVolume * percussionEnvelope * 0.4f;  // Reduced to prevent clipping
            percussionEnvelope *= percussionDecayRate;
            
            if (percussionEnvelope < 0.001f)
                percussionActive = false;
        }
    }
    
    // Key click - broadband burst with transformer character
    if (keyClickCounter < KEY_CLICK_SAMPLES && keyClickLevel > 0.001f)
    {
        float clickNoise = random.nextFloat() * 2.0f - 1.0f;
        
        // Simple one-pole lowpass for transformer "thump"
        keyClickBPF1 = keyClickBPF1 * 0.6f + clickNoise * 0.4f;
        
        // Simple one-pole highpass to remove DC/sub content
        float hpOut = clickNoise - keyClickBPF2;
        keyClickBPF2 = keyClickBPF2 * 0.95f + clickNoise * 0.05f;
        
        // Mix filtered components
        float clickSample = (keyClickBPF1 * 0.5f + hpOut * 0.5f);
        
        // Limit click amplitude to prevent spikes on fast retriggering
        clickSample = juce::jlimit(-0.5f, 0.5f, clickSample);
        
        // Punchy fast decay with reduced level to prevent spikes
        output += clickSample * keyClickLevel * 0.1f * keyClickEnvelope;
        keyClickEnvelope *= 0.85f;  // Faster decay
        keyClickCounter++;
    }
    
    // Leakage - relative harmonic ratios (subtle beating, musically related)
    if (leakageLevel > 0.001f)
    {
        static const float leakageRatios[NUM_LEAKAGE_PHASES] = {
            0.995f, 1.005f,   // Very close neighbors - subtle beating
            0.498f, 0.502f,   // Sub-octave neighbors
            1.995f, 2.005f,   // Octave neighbors
            2.995f            // Third harmonic neighbor
        };
        
        static const float leakageAmplitudes[NUM_LEAKAGE_PHASES] = {
            0.003f, 0.003f, 0.002f, 0.002f, 0.002f, 0.002f, 0.001f
        };
        
        for (int i = 0; i < NUM_LEAKAGE_PHASES; ++i)
        {
            float amp = leakageAmplitudes[i] * leakageLevel;
            output += std::sin(leakagePhases[i]) * amp;
            
            // Advance relative to played note frequency
            float leakageIncrement = static_cast<float>(
                angleDelta * leakageRatios[i]);
            leakagePhases[i] += leakageIncrement;
            if (leakagePhases[i] >= juce::MathConstants<float>::twoPi)
                leakagePhases[i] -= juce::MathConstants<float>::twoPi;
        }
    }
    
    // Hammond noise floor - reduced to prevent buildup with many voices
    output += (random.nextFloat() * 2.0f - 1.0f) * 0.0004f;
    
    // Soft limit to prevent harsh clipping
    output = std::tanh(output * 0.8f);
    
    return output * 1.5f;  // Boost output level
}

// Linear interpolation read from delay line (FIXED: removed -1 offset bug)
float HammondB3Engine::readDelayLine(float delaySamples)
{
    if (scannerDelayLine.empty()) return 0.0f;
    
    int bufSize = static_cast<int>(scannerDelayLine.size());
    delaySamples = juce::jlimit(1.0f, static_cast<float>(bufSize - 2), delaySamples);
    
    int delayInt = static_cast<int>(delaySamples);
    float frac = delaySamples - static_cast<float>(delayInt);
    
    // Fixed: removed the -1 that was causing phase offset
    int readPos1 = (scannerWritePos - delayInt + bufSize) % bufSize;
    int readPos2 = (readPos1 + 1) % bufSize;  // Fixed: interpolate forward, not backward
    
    return scannerDelayLine[readPos1] * (1.0f - frac) + scannerDelayLine[readPos2] * frac;
}

float HammondB3Engine::applyChorusVibrato(float sample)
{
    if (vibratoMode == 0)
        return sample;
    
    // Write input to delay line
    if (scannerDelayLine.empty())
        return sample;
    
    scannerDelayLine[scannerWritePos] = sample;
    scannerWritePos = (scannerWritePos + 1) % static_cast<int>(scannerDelayLine.size());
    
    // Configure mode parameters - AUTHENTIC B3 VALUES
    // V modes run slightly slower than C modes due to mechanical differences
    float baseDelayMs = 0.0f;
    float modDepthMs = 0.0f;
    
    // Reduced scanner depths - authentic B3 values
    switch (vibratoMode)
    {
        case 1: // V1 - shallow vibrato
            baseDelayMs = 2.3f;
            modDepthMs = 0.35f;
            isChorusMode = false;
            scannerWetMix = 0.90f;  // 10% dry blend stabilizes pitch
            scannerRateHz = SCANNER_RATE_VIBRATO_HZ;
            break;
        case 2: // V2 - medium vibrato
            baseDelayMs = 3.0f;
            modDepthMs = 0.6f;
            isChorusMode = false;
            scannerWetMix = 0.90f;
            scannerRateHz = SCANNER_RATE_VIBRATO_HZ;
            break;
        case 3: // V3 - deep vibrato
            baseDelayMs = 4.0f;
            modDepthMs = 0.85f;
            isChorusMode = false;
            scannerWetMix = 0.90f;
            scannerRateHz = SCANNER_RATE_VIBRATO_HZ;
            break;
        case 4: // C1 - shallow chorus
            baseDelayMs = 2.8f;
            modDepthMs = 0.45f;
            isChorusMode = true;
            scannerWetMix = 0.55f;
            scannerRateHz = SCANNER_RATE_CHORUS_HZ;
            break;
        case 5: // C2 - medium chorus
            baseDelayMs = 3.6f;
            modDepthMs = 0.75f;
            isChorusMode = true;
            scannerWetMix = 0.60f;
            scannerRateHz = SCANNER_RATE_CHORUS_HZ;
            break;
        case 6: // C3 - deep chorus (classic B3 sound)
            baseDelayMs = 4.4f;
            modDepthMs = 1.0f;
            isChorusMode = true;
            scannerWetMix = 0.65f;
            scannerRateHz = SCANNER_RATE_CHORUS_HZ;
            break;
        default:
            return sample;
    }
    
    // Convert ms to samples
    float baseDelaySamples = static_cast<float>(baseDelayMs * sampleRate / 1000.0);
    float modDepthSamples = static_cast<float>(modDepthMs * sampleRate / 1000.0);
    
    // Advance scanner phase using mode-specific rate
    float scannerIncrement = static_cast<float>((scannerRateHz / sampleRate) * 
                             juce::MathConstants<double>::twoPi);
    scannerPhase += scannerIncrement;
    if (scannerPhase >= juce::MathConstants<float>::twoPi)
        scannerPhase -= juce::MathConstants<float>::twoPi;
    
    // Sum 6 taps using pre-initialized phase offsets (authentic rotating disc)
    float output = 0.0f;
    float maxDelay = static_cast<float>(scannerDelayLine.size()) - 2.0f;
    
    for (int tap = 0; tap < NUM_TAPS; ++tap)
    {
        // Use pre-initialized tap phase offset (60° apart)
        float tapPhase = scannerPhase + scannerTaps[tap].phaseOffset;
        
        // Modulate delay time with sine wave
        float delay = baseDelaySamples + std::sin(tapPhase) * modDepthSamples;
        
        // Clamp to valid range
        delay = juce::jlimit(1.0f, maxDelay, delay);
        
        // Read from delay line and weight by tap level
        float tapSample = readDelayLine(delay);
        output += tapSample * scannerTaps[tap].level;
    }
    
    // Smooth wet/dry mix to prevent clicks when switching modes
    // Faster smoothing for more responsive mode switching
    smoothedWetMix += 0.005f * (scannerWetMix - smoothedWetMix);
    
    // Mix wet/dry - vibrato modes also get slight dry blend for stability
    return sample * (1.0f - smoothedWetMix) + output * smoothedWetMix;
}

void HammondB3Engine::processRotarySpeaker(float& leftSample, float& rightSample)
{
    // Set target speeds (Hz)
    rotary.targetHornSpeed = rotaryFast ? 7.5f : 0.8f;
    rotary.targetDrumSpeed = rotaryFast ? 6.67f : 0.67f;
    
    // Smooth speed transitions - sample-rate independent
    // Real Leslie: horn ~1.5s ramp, drum ~4s ramp
    float sampleTime = 1.0f / static_cast<float>(sampleRate);
    float hornAccel = rotaryFast ? (4.5f * sampleTime) : (1.5f * sampleTime);
    float drumAccel = rotaryFast ? (1.5f * sampleTime) : (0.5f * sampleTime);
    
    if (rotary.hornSpeed < rotary.targetHornSpeed)
        rotary.hornSpeed = std::min(rotary.hornSpeed + hornAccel, rotary.targetHornSpeed);
    else if (rotary.hornSpeed > rotary.targetHornSpeed)
        rotary.hornSpeed = std::max(rotary.hornSpeed - hornAccel, rotary.targetHornSpeed);
    
    if (rotary.drumSpeed < rotary.targetDrumSpeed)
        rotary.drumSpeed = std::min(rotary.drumSpeed + drumAccel, rotary.targetDrumSpeed);
    else if (rotary.drumSpeed > rotary.targetDrumSpeed)
        rotary.drumSpeed = std::max(rotary.drumSpeed - drumAccel, rotary.targetDrumSpeed);
    
    float monoSignal = (leftSample + rightSample) * 0.5f;
    
    // 800Hz crossover filter - real Leslie has passive crossover
    // Frequencies > 800Hz go to Horn (fast spinning, high doppler)
    // Frequencies < 800Hz go to Drum (slow spinning, mostly AM)
    // Simple 1-pole crossover: 800Hz at 44.1kHz -> coeff ~0.89
    const float crossoverCoeff = 0.89f;
    rotary.crossoverLow = rotary.crossoverLow * crossoverCoeff + monoSignal * (1.0f - crossoverCoeff);
    float signalLows = rotary.crossoverLow;               // To Drum
    float signalHighs = monoSignal - rotary.crossoverLow; // To Horn
    
    // === HORN ROTOR (high frequencies) ===
    // Non-linear modulation: real horn has asymmetric doppler due to physical geometry
    float hornSin = std::sin(rotary.hornPhase);
    float hornCos = std::cos(rotary.hornPhase);
    // Add 2nd harmonic for non-linear character (horn shape asymmetry)
    float hornMod = hornSin * 0.85f + std::sin(rotary.hornPhase * 2.0f) * 0.15f;
    
    float hornLeft = 0.0f, hornRight = 0.0f;
    
    if (!rotary.hornDelayBuffer.empty())
    {
        rotary.hornDelayBuffer[rotary.hornWritePos] = signalHighs;  // Horn gets highs only
        int hornBufSize = static_cast<int>(rotary.hornDelayBuffer.size());
        
        // Realistic Leslie horn doppler - ±0.8ms (real Leslie 122/147)
        float baseDelaySamples = static_cast<float>(sampleRate * 0.0015f);  // 1.5ms base
        float modDepthSamples = static_cast<float>(sampleRate * 0.0008f);   // ±0.8ms
        float hornDelayTime = baseDelaySamples + (hornMod * modDepthSamples);
        hornDelayTime = juce::jlimit(1.0f, static_cast<float>(hornBufSize - 2), hornDelayTime);
        
        // Linear interpolation read
        int delayInt = static_cast<int>(hornDelayTime);
        float frac = hornDelayTime - static_cast<float>(delayInt);
        int readPos1 = (rotary.hornWritePos - delayInt + hornBufSize) % hornBufSize;
        int readPos2 = (readPos1 + 1) % hornBufSize;
        
        float hornSignal = rotary.hornDelayBuffer[readPos1] * (1.0f - frac) + 
                          rotary.hornDelayBuffer[readPos2] * frac;
        
        // Amplitude modulation (horn directivity) - subtle, not extreme
        float hornAM = 1.0f + hornMod * 0.2f;
        hornSignal *= hornAM;
        
        // Realistic stereo panning with crosstalk
        // Real Leslie: moderate stereo width, not hard L/R
        float panL = 0.5f + hornCos * 0.32f;  // 0.18 to 0.82
        float panR = 0.5f - hornCos * 0.32f;
        
        hornLeft = hornSignal * panL;
        hornRight = hornSignal * panR;
        
        // Add crosstalk (microphone bleed in real cabinet)
        // Use temp vars to avoid double-contribution bug
        float crosstalkAmt = 0.12f;
        float hl = hornLeft + hornRight * crosstalkAmt;
        float hr = hornRight + hornLeft * crosstalkAmt;
        hornLeft = hl;
        hornRight = hr;
        
        // Smooth to prevent zipper noise
        hornLeft = rotary.prevHornLeft * 0.1f + hornLeft * 0.9f;
        hornRight = rotary.prevHornRight * 0.1f + hornRight * 0.9f;
        rotary.prevHornLeft = hornLeft;
        rotary.prevHornRight = hornRight;
        
        rotary.hornWritePos = (rotary.hornWritePos + 1) % hornBufSize;
    }
    
    // === DRUM ROTOR (low frequencies) ===
    // Drum has phase offset from horn (~90°) and different modulation character
    float drumPhaseOffset = rotary.drumPhase + juce::MathConstants<float>::halfPi * 0.7f;
    float drumSin = std::sin(drumPhaseOffset);
    float drumCos = std::cos(drumPhaseOffset);
    // Drum is more sinusoidal but with slight 3rd harmonic
    float drumMod = drumSin * 0.92f + std::sin(drumPhaseOffset * 3.0f) * 0.08f;
    
    float drumLeft = 0.0f, drumRight = 0.0f;
    
    if (!rotary.drumDelayBuffer.empty())
    {
        rotary.drumDelayBuffer[rotary.drumWritePos] = signalLows;  // Drum gets lows only
        int drumBufSize = static_cast<int>(rotary.drumDelayBuffer.size());
        
        // Drum doppler is very subtle - ±0.3ms
        float drumBaseDelay = static_cast<float>(sampleRate * 0.0008f);  // 0.8ms base
        float drumModDepth = static_cast<float>(sampleRate * 0.0003f);   // ±0.3ms
        float drumDelayTime = drumBaseDelay + (drumMod * drumModDepth);
        drumDelayTime = juce::jlimit(1.0f, static_cast<float>(drumBufSize - 2), drumDelayTime);
        
        int delayInt = static_cast<int>(drumDelayTime);
        float frac = drumDelayTime - static_cast<float>(delayInt);
        int readPos1 = (rotary.drumWritePos - delayInt + drumBufSize) % drumBufSize;
        int readPos2 = (readPos1 + 1) % drumBufSize;
        
        float drumSignal = rotary.drumDelayBuffer[readPos1] * (1.0f - frac) + 
                          rotary.drumDelayBuffer[readPos2] * frac;
        
        // Drum AM is gentler
        float drumAM = 1.0f + drumMod * 0.15f;
        drumSignal *= drumAM;
        
        // Drum stereo - subtle movement
        float drumPanL = 0.5f + drumCos * 0.25f;
        float drumPanR = 0.5f - drumCos * 0.25f;
        
        drumLeft = drumSignal * drumPanL;
        drumRight = drumSignal * drumPanR;
        
        rotary.drumWritePos = (rotary.drumWritePos + 1) % drumBufSize;
    }
    
    // Mix horn (highs) and drum (lows) - horn dominates in real Leslie
    leftSample = hornLeft * 0.65f + drumLeft * 0.35f;
    rightSample = hornRight * 0.65f + drumRight * 0.35f;
    
    // Advance phases
    rotary.hornPhase += (rotary.hornSpeed / static_cast<float>(sampleRate)) * 
                        juce::MathConstants<float>::twoPi;
    if (rotary.hornPhase >= juce::MathConstants<float>::twoPi)
        rotary.hornPhase -= juce::MathConstants<float>::twoPi;
    
    rotary.drumPhase += (rotary.drumSpeed / static_cast<float>(sampleRate)) * 
                        juce::MathConstants<float>::twoPi;
    if (rotary.drumPhase >= juce::MathConstants<float>::twoPi)
        rotary.drumPhase -= juce::MathConstants<float>::twoPi;
}

float HammondB3Engine::applyPreampSaturation(float sample)
{
    // Hammond preamp - gentler to prevent volume spikes
    // Scale drive down to prevent stacking with generator saturation
    float scaledDrive = preampDrive * 0.4f;
    float gained = sample * (1.0f + scaledDrive * 0.8f);
    
    // Asymmetric soft-clip (tube-like) - very subtle
    float asymmetry = 0.05f * scaledDrive;
    gained += asymmetry * gained * gained;
    
    // Main saturation - gentler curve
    float saturated = std::tanh(gained * 0.5f);
    
    // Light compression
    float compressed = saturated / (1.0f + std::abs(saturated) * 0.1f * scaledDrive);
    
    return compressed;
}

float HammondB3Engine::applyLowCut(float sample)
{
    // DC blocker - more aggressive to prevent DC buildup
    // 0.995 = ~35Hz cutoff, catches subsonic buildup
    float output = sample - dcBlockerX1 + 0.995f * dcBlockerY1;
    dcBlockerX1 = sample;
    dcBlockerY1 = output;
    return output;
}

float HammondB3Engine::applyHighCut(float sample)
{
    // One-pole lowpass for B3 cabinet/speaker character
    // alpha ~0.85 = gentle rolloff above ~8kHz at 44.1kHz
    // Real B3 + Leslie has natural HF rolloff
    float alpha = 0.85f;
    float output = alpha * sample + (1.0f - alpha) * highShelfY1;
    highShelfY1 = output;
    return output;
}

