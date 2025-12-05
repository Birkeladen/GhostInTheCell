/*
  ==============================================================================
    PluckEngine.cpp
    Enhanced plucked string synthesis - optimized for acoustic guitar.
  ==============================================================================
*/

#include "PluckEngine.h"
#include <cmath>

//==============================================================================
// Body Resonator - simulates instrument body resonances
//==============================================================================
void PluckEngine::BodyResonator::setParams(float f, float qVal, float g, double sr)
{
    freq = juce::jlimit(40.0f, 1500.0f, f);
    q = juce::jlimit(1.0f, 15.0f, qVal);
    gain = juce::jlimit(0.0f, 0.4f, g);
    
    float w0 = 2.0f * juce::MathConstants<float>::pi * freq / (float)sr;
    float cosw0 = std::cos(w0);
    float sinw0 = std::sin(w0);
    float alpha = sinw0 / (2.0f * q);
    
    // Peaking EQ filter - adds resonance without removing content
    float A = std::sqrt(1.0f + gain * 2.0f);
    float a0 = 1.0f + alpha / A;
    b0 = (1.0f + alpha * A) / a0;
    b1 = (-2.0f * cosw0) / a0;
    b2 = (1.0f - alpha * A) / a0;
    a1 = b1;
    a2 = (1.0f - alpha / A) / a0;
}

float PluckEngine::BodyResonator::process(float in)
{
    in = juce::jlimit(-1.0f, 1.0f, in);
    
    float out = b0 * in + b1 * z1 + b2 * z2 - a1 * z1 - a2 * z2;
    
    if (!std::isfinite(out) || !std::isfinite(z1) || !std::isfinite(z2)) {
        out = in;
        z1 = z2 = 0.0f;
    }
    
    z2 = z1;
    z1 = juce::jlimit(-2.0f, 2.0f, out);
    
    return juce::jlimit(-1.5f, 1.5f, out);
}

//==============================================================================
// PluckString - realistic plucked string with tunable loop filter
//==============================================================================
void PluckEngine::PluckString::excite(int len, float amplitude, ExcitationMode mode,
                                       float brightness, float pluckPos, float fb,
                                       float stiffness, float pickupPos, juce::Random& rng)
{
    length = juce::jmax(8, juce::jmin(len, (int)delayLine.size() - 1));
    feedback = juce::jlimit(0.95f, 0.9995f, fb);
    allpassCoeff = juce::jlimit(0.0f, 0.4f, stiffness);
    
    // Tunable lowpass - brightness controls the cutoff
    // Higher brightness = higher lpCoeff = brighter sound
    lpCoeff = 0.3f + brightness * 0.65f;
    lpCoeff = juce::jlimit(0.2f, 0.95f, lpCoeff);
    
    writePos = 0;
    prevOut = 0.0f;
    lpState = 0.0f;
    allpassState = 0.0f;
    dcBlockState = 0.0f;
    active = true;
    
    // Clear delay line
    std::fill(delayLine.begin(), delayLine.begin() + length + 1, 0.0f);
    
    amplitude = juce::jlimit(0.0f, 0.7f, amplitude);
    
    // Pluck position determines comb filtering
    int pluckPoint = juce::jmax(1, (int)(pluckPos * length * 0.45f));
    
    switch (mode) {
        case ExcitationMode::Noise:
        {
            // GUITAR - Classic KS noise burst, warm and natural
            for (int i = 0; i < length; ++i) {
                float noise = rng.nextFloat() * 2.0f - 1.0f;
                delayLine[i] = amplitude * noise;
            }
        }
        break;
            
        case ExcitationMode::Impulse:
        {
            // HARPSICHORD - Bright sawtooth-ish with sharp attack
            // Creates that characteristic bright, metallic harpsichord tone
            for (int i = 0; i < length; ++i) {
                float phase = (float)i / length;
                // Sawtooth base for brightness
                float saw = 1.0f - 2.0f * phase;
                // Add harmonics for metallic character
                float harm = std::sin(phase * juce::MathConstants<float>::twoPi * 2.0f) * 0.3f;
                harm += std::sin(phase * juce::MathConstants<float>::twoPi * 3.0f) * 0.2f;
                // Small noise for realism
                float noise = (rng.nextFloat() * 2.0f - 1.0f) * 0.15f;
                delayLine[i] = amplitude * (saw * 0.6f + harm + noise);
            }
        }
        break;
            
        case ExcitationMode::Sawtooth:
        {
            // BOWED STRING - Pure sawtooth, rich harmonics
            for (int i = 0; i < length; ++i) {
                float phase = (float)i / length;
                delayLine[i] = amplitude * (1.0f - 2.0f * phase);
            }
        }
        break;
            
        case ExcitationMode::Triangle:
        {
            // HARP/SOFT - Triangle wave, mellow odd harmonics only
            for (int i = 0; i < length; ++i) {
                float phase = (float)i / length;
                float tri;
                if (phase < 0.5f)
                    tri = 4.0f * phase - 1.0f;
                else
                    tri = 3.0f - 4.0f * phase;
                delayLine[i] = amplitude * tri;
            }
        }
        break;
            
        case ExcitationMode::Hammer:
        {
            // PIANO/MALLET - Gaussian pulse, soft attack
            for (int i = 0; i < length; ++i) {
                float phase = (float)i / length;
                float center = 0.3f;
                float width = 0.2f;
                float dist = phase - center;
                float env = std::exp(-(dist * dist) / (2.0f * width * width));
                float noise = (rng.nextFloat() * 2.0f - 1.0f) * 0.1f;
                delayLine[i] = amplitude * (env + noise * env);
            }
        }
        break;
    }
    
    // Apply pluck position comb filter - removes harmonics at pluck point
    // This is key to realistic guitar sound
    if (pluckPoint > 2 && pluckPoint < length - 2) {
        std::vector<float> temp(length);
        for (int i = 0; i < length; ++i) {
            int combIdx = (i + pluckPoint) % length;
            temp[i] = delayLine[i] - delayLine[combIdx] * 0.5f * pluckPos;
        }
        for (int i = 0; i < length; ++i) {
            delayLine[i] = temp[i];
        }
    }
    
    // Initial brightness filtering
    int passes = static_cast<int>((1.0f - brightness) * 4.0f) + 1;
    for (int p = 0; p < passes; ++p) {
        float prev = delayLine[length - 1];
        for (int i = 0; i < length; ++i) {
            float curr = delayLine[i];
            delayLine[i] = prev * 0.4f + curr * 0.6f;
            prev = curr;
        }
    }
    
    // Setup pickup
    pickupOffset = juce::jmax(1, (int)(pickupPos * length * 0.25f));
    pickupMix = pickupPos * 0.3f;
}

float PluckEngine::PluckString::tick()
{
    if (!active || length < 8) return 0.0f;
    
    if (writePos < 0 || writePos >= length) writePos = 0;
    
    // Read from delay line
    float out = delayLine[writePos];
    
    // Secondary pickup for tonal variation
    int pickupIdx = (writePos + pickupOffset) % length;
    if (pickupIdx < 0) pickupIdx += length;
    float out2 = delayLine[pickupIdx];
    
    // Blend pickups
    float blended = out * (1.0f - pickupMix) + out2 * pickupMix;
    
    // Tunable one-pole lowpass in feedback loop
    // This is more musical than simple averaging
    lpState = lpState + lpCoeff * (blended - lpState);
    float filtered = lpState;
    
    // Apply feedback (energy loss)
    filtered *= feedback;
    
    // Allpass for slight inharmonicity
    if (allpassCoeff > 0.005f) {
        float ap = allpassCoeff;
        float apOut = -ap * filtered + allpassState;
        allpassState = filtered + ap * apOut;
        
        if (!std::isfinite(apOut) || std::abs(apOut) > 2.0f) {
            apOut = filtered;
            allpassState = 0.0f;
        }
        filtered = apOut;
    }
    
    // DC blocker - prevents low frequency drift
    float dcOut = filtered - dcBlockState + 0.995f * dcBlockState;
    dcBlockState = filtered;
    filtered = dcOut;
    
    // Safety clamp
    filtered = juce::jlimit(-1.2f, 1.2f, filtered);
    
    // Write back to delay line
    delayLine[writePos] = filtered;
    
    // Advance
    writePos = (writePos + 1) % length;
    
    // Check decay
    if (std::abs(out) < 0.00002f && std::abs(filtered) < 0.00002f) {
        active = false;
    }
    
    return blended;  // Return pre-filter for brighter attack
}

//==============================================================================
// PluckEngine
//==============================================================================
PluckEngine::PluckEngine()
{
    random.setSeedRandomly();
    
    for (auto& v : voices) {
        v.active = false;
        for (auto& s : v.strings)
            s.init(8192);
    }
}

void PluckEngine::prepareToPlay(double sr, int)
{
    sampleRate = sr;
    for (auto& v : voices) {
        v.adsr.setSampleRate(sr);
    }
    
    // Guitar body resonances (typical acoustic guitar modes)
    bodyFilter1.setParams(98.0f, 8.0f, 0.15f, sr);   // Air resonance ~G2
    bodyFilter2.setParams(196.0f, 6.0f, 0.12f, sr);  // Top plate ~G3
    bodyFilter3.setParams(392.0f, 5.0f, 0.08f, sr);  // Back plate ~G4
    bodyFilter4.setParams(280.0f, 4.0f, 0.06f, sr);  // Cross mode
}

void PluckEngine::reset()
{
    for (auto& v : voices) {
        v.active = false;
        v.releasing = false;
        for (auto& s : v.strings) {
            std::fill(s.delayLine.begin(), s.delayLine.end(), 0.0f);
            s.active = false;
            s.lpState = 0.0f;
            s.dcBlockState = 0.0f;
        }
        v.attackSamples = 0;
        v.adsr.reset();
    }
    bodyFilter1.reset();
    bodyFilter2.reset();
    bodyFilter3.reset();
    bodyFilter4.reset();
}

int PluckEngine::findFreeVoice()
{
    for (int i = 0; i < MAX_VOICES; ++i)
        if (!voices[i].active) return i;
    for (int i = 0; i < MAX_VOICES; ++i)
        if (voices[i].releasing) return i;
    return 0;
}

int PluckEngine::findVoiceForNote(int note)
{
    for (int i = 0; i < MAX_VOICES; ++i)
        if (voices[i].active && voices[i].midiNote == note) return i;
    return -1;
}

void PluckEngine::noteOn(int midiNote, float velocity)
{
    int idx = findFreeVoice();
    Voice& v = voices[idx];
    
    double freq = juce::MidiMessage::getMidiNoteInHertz(midiNote);
    int baseDelayLen = static_cast<int>(sampleRate / freq);
    baseDelayLen = juce::jmax(16, baseDelayLen);
    
    // Note-dependent parameters
    float noteNorm = (midiNote - 40) / 48.0f;  // Guitar range E2-E5
    noteNorm = juce::jlimit(0.0f, 1.0f, noteNorm);
    
    // Feedback - higher notes decay faster
    float baseFb = 0.994f + paramDamping * 0.005f;
    float fb = baseFb - noteNorm * 0.003f;
    fb = juce::jlimit(0.990f, 0.9985f, fb);
    
    // Brightness - higher notes naturally brighter
    float bright = paramBrightness * 0.85f + noteNorm * 0.12f;
    bright = juce::jlimit(0.15f, 0.92f, bright);
    
    // Stiffness
    float stiff = paramStiffness * 0.25f * (0.3f + noteNorm * 0.7f);
    
    // Velocity-dependent amplitude and brightness
    float amp = 0.25f + velocity * 0.45f;
    bright += velocity * 0.08f;  // Harder pluck = brighter
    
    v.numStrings = paramStringCount;
    
    // Excite strings
    for (int i = 0; i < v.numStrings; ++i) {
        float detuneCents = 0.0f;
        if (i > 0 && v.numStrings > 1) {
            float spread = paramDetune * 2.0f;
            detuneCents = spread * ((float)i / (v.numStrings - 1) - 0.5f) * 2.0f;
        }
        float detuneRatio = std::pow(2.0f, detuneCents / 1200.0f);
        int delayLen = static_cast<int>(baseDelayLen / detuneRatio);
        
        // Slight variation per string
        float sBright = bright * (0.97f + random.nextFloat() * 0.06f);
        float sFb = fb * (0.9995f + random.nextFloat() * 0.0005f);
        float sAmp = amp * (0.92f + random.nextFloat() * 0.08f);
        
        v.strings[i].excite(delayLen, sAmp, paramExciteMode,
                           sBright, paramPluckPosition, sFb,
                           stiff, paramPickupPosition, random);
    }
    
    for (int i = v.numStrings; i < MAX_STRINGS; ++i) {
        v.strings[i].active = false;
    }
    
    // Attack transient
    v.attackSamples = static_cast<int>(sampleRate * 0.012f);
    v.attackNoiseLevel = paramAttackNoise * velocity * 0.35f;
    
    v.active = true;
    v.releasing = false;
    v.midiNote = midiNote;
    v.velocity = velocity;
    
    juce::ADSR::Parameters params;
    params.attack = 0.0005f;
    params.decay = 0.05f;
    params.sustain = 1.0f;
    params.release = 0.12f + (1.0f - velocity) * 0.25f;
    v.adsr.setParameters(params);
    v.adsr.noteOn();
}

void PluckEngine::noteOff(int midiNote)
{
    int idx = findVoiceForNote(midiNote);
    if (idx >= 0) {
        voices[idx].releasing = true;
        voices[idx].adsr.noteOff();
    }
}

void PluckEngine::updateParameters(juce::AudioProcessorValueTreeState& apvts)
{
    if (auto* p = apvts.getRawParameterValue("PIANO_BRIGHTNESS"))
        paramBrightness = p->load();
    if (auto* p = apvts.getRawParameterValue("PIANO_DAMPING"))
        paramDamping = p->load();
    if (auto* p = apvts.getRawParameterValue("PIANO_DETUNE"))
        paramDetune = p->load();
    if (auto* p = apvts.getRawParameterValue("PIANO_HAMMER_NOISE"))
        paramAttackNoise = p->load();
    if (auto* p = apvts.getRawParameterValue("PIANO_STEREO_WIDTH"))
        paramStereoWidth = p->load();
    if (auto* p = apvts.getRawParameterValue("PIANO_STIFFNESS"))
        paramStiffness = p->load();
    
    if (auto* p = apvts.getRawParameterValue("PLUCK_EXCITE_MODE"))
        paramExciteMode = static_cast<ExcitationMode>((int)p->load());
    if (auto* p = apvts.getRawParameterValue("PLUCK_POSITION"))
        paramPluckPosition = p->load();
    if (auto* p = apvts.getRawParameterValue("PLUCK_PICKUP"))
        paramPickupPosition = p->load();
    if (auto* p = apvts.getRawParameterValue("PLUCK_STRINGS"))
        paramStringCount = juce::jlimit(1, MAX_STRINGS, (int)p->load());
    if (auto* p = apvts.getRawParameterValue("PLUCK_BODY"))
        paramBodyResonance = juce::jlimit(0.0f, 1.0f, p->load());
    if (auto* p = apvts.getRawParameterValue("PLUCK_BODY_FREQ"))
        paramBodyFreq = p->load();
    
    if (sampleRate > 1000.0) {
        // Scale body resonances based on paramBodyFreq
        float freqScale = paramBodyFreq / 165.0f;
        bodyFilter1.setParams(98.0f * freqScale, 8.0f, paramBodyResonance * 0.18f, sampleRate);
        bodyFilter2.setParams(196.0f * freqScale, 6.0f, paramBodyResonance * 0.14f, sampleRate);
        bodyFilter3.setParams(392.0f * freqScale, 5.0f, paramBodyResonance * 0.10f, sampleRate);
        bodyFilter4.setParams(280.0f * freqScale, 4.0f, paramBodyResonance * 0.08f, sampleRate);
    }
}

float PluckEngine::processSample(double, double, float)
{
    float output = 0.0f;
    
    for (auto& v : voices)
    {
        if (!v.active) continue;
        
        float sample = 0.0f;
        int activeCount = 0;
        
        for (int i = 0; i < v.numStrings; ++i) {
            if (v.strings[i].active) {
                sample += v.strings[i].tick();
                activeCount++;
            }
        }
        
        if (activeCount > 0) {
            sample /= std::sqrt((float)activeCount);
        }
        
        // Attack noise - filtered for realism
        if (v.attackSamples > 0) {
            float t = (float)v.attackSamples / (sampleRate * 0.012f);
            float attackEnv = t * t * (3.0f - 2.0f * t);  // Smoothstep
            float noise = random.nextFloat() * 2.0f - 1.0f;
            // Bandpass the noise for pick sound
            static float noiseState = 0.0f;
            noiseState = noiseState * 0.7f + noise * 0.3f;
            sample += (noise - noiseState) * v.attackNoiseLevel * attackEnv;
            v.attackSamples--;
        }
        
        float env = v.adsr.getNextSample();
        
        if (v.releasing && !v.adsr.isActive()) {
            v.active = false;
            continue;
        }
        
        if (v.releasing) {
            sample *= env;
        }
        
        bool anyActive = false;
        for (int i = 0; i < v.numStrings; ++i) {
            if (v.strings[i].active) {
                anyActive = true;
                break;
            }
        }
        if (!anyActive && !v.releasing) {
            v.active = false;
            continue;
        }
        
        output += sample * v.velocity;
    }
    
    output = juce::jlimit(-1.0f, 1.0f, output);
    
    // Apply body resonances
    if (paramBodyResonance > 0.02f && sampleRate > 1000.0) {
        float body = bodyFilter1.process(output);
        body += bodyFilter2.process(output);
        body += bodyFilter3.process(output);
        body += bodyFilter4.process(output);
        body = juce::jlimit(-0.6f, 0.6f, body);
        output = output * (1.0f - paramBodyResonance * 0.25f) + body * paramBodyResonance;
    }
    
    output *= masterLevel;
    
    if (!std::isfinite(output)) {
        output = 0.0f;
        bodyFilter1.reset();
        bodyFilter2.reset();
        bodyFilter3.reset();
        bodyFilter4.reset();
    }
    
    return juce::jlimit(-1.0f, 1.0f, output);
}

void PluckEngine::processSampleStereo(double phase, double freq, float vel,
                                      float& leftOut, float& rightOut)
{
    float mono = processSample(phase, freq, vel);
    
    float pan = 0.0f;
    int count = 0;
    for (const auto& v : voices) {
        if (v.active) {
            pan += (v.midiNote - 60) / 48.0f;
            count++;
        }
    }
    if (count > 0) pan /= count;
    pan = juce::jlimit(-0.5f, 0.5f, pan * paramStereoWidth);
    
    leftOut = mono * (0.5f - pan * 0.5f);
    rightOut = mono * (0.5f + pan * 0.5f);
}
