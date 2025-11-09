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

    float gainDB = 30.0f; // Strong emphasis to carve pitch from nois
    float q = 50.0f;       // Tight peaks

    auto coeff1 = juce::dsp::IIR::Coefficients<float>::makeBandPass(sampleRate,
                                                                         baseFreq,
                                                                         50);

    auto coeff2 = juce::dsp::IIR::Coefficients<float>::makePeakFilter(sampleRate, baseFreq,   q, juce::Decibels::decibelsToGain(gainDB));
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

void SynthVoice::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    if (!ampAdsr.isActive())
    {
        clearCurrentNote();
        return;
    }

    // Localize for performance
    int writePos = startSample;
    int samplesLeft = numSamples;

    while (samplesLeft-- > 0)
    {
        // Fetch current controller/state values
        float ghostIntensity = apvts.getRawParameterValue("GHOST_INTENSITY")->load();

        // Simple signal: noise-only (oscillator removed for bypass)
        // Reduce raw noise level a bit so the EQ doesn't have to fight as much broadband energy
        float noise = getNoiseSample();
        float currentSample = noise * (float)level;

        // Apply chord-pulling EQ so even the bypassed path keeps pitch emphasis
        float eqSample = currentSample;
        // Process through whole EQ chain: peaks then shelves
        eqSample = pitchEQChain.get<0>().processSample(eqSample);
        eqSample = pitchEQChain.get<1>().processSample(eqSample);

        //eqSample = pitchEQChain.get<2>().processSample(eqSample);
        currentSample = eqSample * 1.5f; // slight boost after EQ

        // Advance envelopes (this is the important fix) and gate amplitude
        float envValue = ampAdsr.getNextSample();
        currentSample *= envValue;

        // Mono -> stereo copy
        float leftSample = currentSample;
        float rightSample = currentSample;

        if (outputBuffer.getNumChannels() >= 1)
            outputBuffer.addSample(0, writePos, leftSample);
        if (outputBuffer.getNumChannels() >= 2)
            outputBuffer.addSample(1, writePos, rightSample);

        ++writePos;
    }
}
