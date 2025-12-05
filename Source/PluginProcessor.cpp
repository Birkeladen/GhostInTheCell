#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SynthVoice.h"
#include "SynthSound.h"

MoogVSTAudioProcessor::MoogVSTAudioProcessor()
    : AudioProcessor(BusesProperties()
                     .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout())
{
    // Add voices to the synth
    for (int i = 0; i < 8; ++i)
    {
        auto* voice = new SynthVoice(apvts);
        voice->setProcessorRef(this);  // Give voice access to PinkNoiseEngine
        synth.addVoice(voice);
    }

    synth.addSound(new SynthSound());
}

MoogVSTAudioProcessor::~MoogVSTAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MoogVSTAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // ===== ENGINE SELECTION =====
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "ENGINE_MODE", "Engine Mode",
        juce::StringArray{"Subtractive", "Hammond B3", "Grand Piano", "Hybrid"}, 0));
    
    // ===== OSCILLATOR & SOURCE CORE =====
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "OSC_TYPE", "Oscillator Type",
        juce::StringArray{"Sine", "Saw", "Square", "Triangle"}, 1));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "OSC_DETUNE", "Oscillator Detune",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    // Second oscillator
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "OSC2_TYPE", "Oscillator 2 Type",
        juce::StringArray{"Sine", "Saw", "Square", "Triangle", "Noise"}, 1));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "OSC_MIX", "Oscillator Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    // Unison
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "UNISON_VOICES", "Unison Voices",
        1, 7, 1));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "UNISON_SPREAD", "Unison Spread",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.2f));
    
    // FM Synthesis
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FM_AMOUNT", "FM Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FM_RATIO", "FM Ratio",
        juce::NormalisableRange<float>(0.25f, 8.0f, 0.01f), 1.0f));
    
    // Ring Modulation
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "RING_MOD_AMOUNT", "Ring Mod Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    // Wavefold
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "WAVEFOLD_AMOUNT", "Wavefold Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    // Wavetable position
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "WAVETABLE_POS", "Wavetable Position",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    // Filter
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_CUTOFF", "Filter Cutoff",
        juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.3f), 2000.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_RESONANCE", "Filter Resonance",
        juce::NormalisableRange<float>(0.0f, 4.0f, 0.01f), 0.5f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_ENV_AMOUNT", "Filter Envelope Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    // Amp ADSR
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "ATTACK", "Attack",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.01f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DECAY", "Decay",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.1f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "SUSTAIN", "Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.7f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "RELEASE", "Release",
        juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f), 0.3f));

    // Filter ADSR
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_ATTACK", "Filter Attack",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.01f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_DECAY", "Filter Decay",
        juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f), 0.3f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_SUSTAIN", "Filter Sustain",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FILTER_RELEASE", "Filter Release",
        juce::NormalisableRange<float>(0.001f, 5.0f, 0.001f), 0.3f));

    // ===== DISTORTION / NON-LINEAR EFFECTS =====
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRIVE", "Drive",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "BITCRUSH", "Bitcrush",
        juce::NormalisableRange<float>(1.0f, 16.0f, 1.0f), 16.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "SAMPLE_RATE_REDUCTION", "Sample Rate Reduction",
        juce::NormalisableRange<float>(1.0f, 50.0f, 1.0f), 1.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "SATURATION_TYPE", "Saturation Type",
        juce::StringArray{"Off", "Soft", "Hard", "Tube", "Fold"}, 0));
    
    // ===== MOVEMENT / MODULATION =====
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "LFO_RATE", "LFO Rate",
        juce::NormalisableRange<float>(0.01f, 20.0f, 0.01f), 5.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "LFO_DEPTH", "LFO Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "LFO_TARGET", "LFO Target",
        juce::StringArray{"Pitch", "Filter", "Volume", "FM", "Wavefold"}, 1));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "RANDOM_PITCH", "Random Pitch",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "ANALOG_DRIFT", "Analog Drift",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "CHAOS_AMOUNT", "Chaos Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    // ===== PITCH ENVELOPE (for 808 kicks) =====
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PITCH_ENV_AMOUNT", "Pitch Env Amount",
        juce::NormalisableRange<float>(0.0f, 48.0f, 0.1f), 0.0f));  // Semitones
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PITCH_ENV_DECAY", "Pitch Env Decay",
        juce::NormalisableRange<float>(0.01f, 0.5f, 0.001f), 0.05f));  // Seconds
    
    // ===== EFFECTS =====
    // Reverb
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERB_MIX", "Reverb Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERB_SIZE", "Reverb Size",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERB_DECAY", "Reverb Decay",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERB_PREDELAY", "Reverb Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 10.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERB_DAMPING", "Reverb Damping",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERB_WIDTH", "Reverb Width",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));
    
    // Delay
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DELAY_MIX", "Delay Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DELAY_TIME", "Delay Time",
        juce::NormalisableRange<float>(0.01f, 2.0f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DELAY_FEEDBACK", "Delay Feedback",
        juce::NormalisableRange<float>(0.0f, 0.95f, 0.01f), 0.5f));
    
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "DELAY_PINGPONG", "Delay Ping-Pong", false));
    
    // Chorus
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "CHORUS_DEPTH", "Chorus Depth",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "CHORUS_RATE", "Chorus Rate",
        juce::NormalisableRange<float>(0.1f, 10.0f, 0.1f), 2.0f));
    
    // ===== EFFECT TOGGLES =====
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "REVERB_ENABLED", "Reverb Enabled", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "FILTER_ENABLED", "Filter Enabled", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "LFO_ENABLED", "LFO Enabled", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "DELAY_ENABLED", "Delay Enabled", true));
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "CHORUS_ENABLED", "Chorus Enabled", true));
    
    // ===== GHOST-SPECIFIC EFFECTS =====
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "SHIMMER", "Shimmer",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "SPECTRAL_BLUR", "Spectral Blur",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "GRANULAR_AMOUNT", "Granular Amount",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "FORMANT_SHIFT", "Formant Shift",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), 0.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "REVERSE_MIX", "Reverse Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    // Synth Mode (0=Pink Noise, 1=Pure Oscillator, 2=Hybrid, 3=Sub Bass)
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "SYNTH_MODE", "Synth Mode",
        juce::StringArray{"Pink Noise", "Pure Oscillator", "Hybrid", "Sub Bass"}, 1)); // Default to Pure Oscillator

    // Ghost Intensity (smooth drag, snaps to 3 modes on release: 0.0=sad, 0.5=happy, 1.0=angry)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "GHOST_INTENSITY", "Ghost Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

    // ===== HAMMOND B3 DRAWBARS =====
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_16", "Drawbar 16'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.7f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_8", "Drawbar 8'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 1.0f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_5_1_3", "Drawbar 5 1/3'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.6f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_4", "Drawbar 4'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.8f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_2_2_3", "Drawbar 2 2/3'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.4f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_2", "Drawbar 2'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_1_3_5", "Drawbar 1 3/5'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.2f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_1_1_3", "Drawbar 1 1/3'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.15f));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "DRAWBAR_1", "Drawbar 1'",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.1f));
    
    // Key click
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "KEY_CLICK", "Key Click",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.02f));
    
    // Tonewheel leakage
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "LEAKAGE", "Tonewheel Leakage",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.015f));
    
    // Chorus/Vibrato Scanner
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "VIBRATO_MODE", "Vibrato/Chorus",
        juce::StringArray{"Off", "V1", "V2", "V3", "C1", "C2", "C3"}, 0));
    
    // Rotary Speaker
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "ROTARY_FAST", "Rotary Fast", false));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "ROTARY_MIX", "Rotary Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.8f));
    
    // Hammond Percussion
    params.push_back(std::make_unique<juce::AudioParameterBool>(
        "PERCUSSION_ON", "Percussion On", false));
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "PERCUSSION_HARMONIC", "Percussion Harmonic",
        juce::StringArray{"2nd", "3rd"}, 0));
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "PERCUSSION_VOLUME", "Percussion Volume",
        juce::StringArray{"Soft", "Normal"}, 1));
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "PERCUSSION_DECAY", "Percussion Decay",
        juce::StringArray{"Fast", "Slow"}, 0));

    // Master Volume
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "VOLUME", "Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

    // ===== PINK NOISE ENGINE PARAMETERS =====
    // Use static helper to add all pink noise parameters
    PinkNoiseEngine::addParameters(params);

    // ===== GRAND PIANO PARAMETERS =====
    // Brightness - controls high frequency content (0.3=dark, 0.9=bright)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_BRIGHTNESS", "Piano Brightness",
        juce::NormalisableRange<float>(0.3f, 0.95f, 0.01f), 0.65f));
    
    // Stiffness - controls inharmonicity/dispersion (0=pure, 0.015=very stiff)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_STIFFNESS", "Piano Stiffness",
        juce::NormalisableRange<float>(0.0f, 0.015f, 0.0001f), 0.003f));
    
    // Damping - controls decay rate (0.995=short, 0.9999=long)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_DAMPING", "Piano Damping",
        juce::NormalisableRange<float>(0.995f, 0.9999f, 0.0001f), 0.9995f));
    
    // Hammer hardness - controls attack character (0=soft felt, 1=hard)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_HAMMER_HARDNESS", "Hammer Hardness",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    // Hammer noise - amount of attack noise (0=none, 1=full)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_HAMMER_NOISE", "Hammer Noise",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    // String detune - amount of string pair detuning (0=unison, 1=honky-tonk)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_DETUNE", "Piano Detune",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.15f));
    
    // Sympathetic resonance - amount of string resonance (0=none, 1=full)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_SYMPATHETIC", "Sympathetic Resonance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    // Soundboard resonance - modal resonator intensity (0=dry, 1=full)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_SOUNDBOARD", "Soundboard Resonance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.7f));
    
    // Damper noise - release noise amount (0=none, 1=full)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_DAMPER_NOISE", "Damper Noise",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));
    
    // Stereo width - note panning spread (0=mono, 1=full)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PIANO_STEREO_WIDTH", "Piano Stereo Width",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.6f));

    // ===== PLUCK ENGINE PARAMETERS =====
    // Excitation mode - dramatically changes attack character
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "PLUCK_EXCITE_MODE", "Pluck Excitation",
        juce::StringArray{"Noise", "Impulse", "Sawtooth", "Triangle", "Hammer"}, 0));
    
    // Pluck position - where string is plucked (0=bridge, 1=middle)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PLUCK_POSITION", "Pluck Position",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.3f));
    
    // Pickup position - where we "listen" on the string
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PLUCK_PICKUP", "Pickup Position",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.25f));
    
    // Number of strings per note (1-6)
    params.push_back(std::make_unique<juce::AudioParameterInt>(
        "PLUCK_STRINGS", "String Count",
        1, 6, 3));
    
    // Body resonance amount
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PLUCK_BODY", "Body Resonance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.0f));
    
    // Body resonance frequency
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "PLUCK_BODY_FREQ", "Body Frequency",
        juce::NormalisableRange<float>(80.0f, 400.0f, 1.0f), 180.0f));

    return { params.begin(), params.end() };
}

const juce::String MoogVSTAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool MoogVSTAudioProcessor::acceptsMidi() const
{
    return true;
}

bool MoogVSTAudioProcessor::producesMidi() const
{
    return false;
}

bool MoogVSTAudioProcessor::isMidiEffect() const
{
    return false;
}

double MoogVSTAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int MoogVSTAudioProcessor::getNumPrograms()
{
    return 1;
}

int MoogVSTAudioProcessor::getCurrentProgram()
{
    return 0;
}

void MoogVSTAudioProcessor::setCurrentProgram(int /*index*/)
{
}

const juce::String MoogVSTAudioProcessor::getProgramName(int /*index*/)
{
    return {};
}

void MoogVSTAudioProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/)
{
}

void MoogVSTAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
    midiCollector.reset(sampleRate);

    // Prepare visualization buffer
    visualizationBuffer.setSize(2, samplesPerBlock);
    
    // Prepare GLOBAL effects processor (LFO, Chorus, Delay, Reverb)
    globalEffects.prepareToPlay(sampleRate, samplesPerBlock);
    
    // Prepare pink noise engine (hybrid processor for intensity modes)
    pinkNoiseEngine.prepareToPlay(sampleRate, samplesPerBlock);

    // Prepare all voices
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto voice = dynamic_cast<SynthVoice*>(synth.getVoice(i)))
        {
            voice->prepareToPlay(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
        }
    }
}

void MoogVSTAudioProcessor::releaseResources()
{
}

bool MoogVSTAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void MoogVSTAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    // Check if mood needs to be updated based on GHOST_INTENSITY changes
    checkAndApplyMood();

    // Get MIDI from the keyboard component
    juce::MidiBuffer incomingMidi;
    midiCollector.removeNextBlockOfMessages(incomingMidi, buffer.getNumSamples());

    // Merge with any existing MIDI
    midiMessages.addEvents(incomingMidi, 0, buffer.getNumSamples(), 0);

    buffer.clear();
    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
    
    // === PINK NOISE HYBRID PROCESSING ===
    // When intensity is "happy" or "angry", route through PinkNoiseEngine
    // Signal flow: Engine Output -> PinkNoiseEngine -> EffectsProcessor
    pinkNoiseEngine.updateParameters(apvts);
    pinkNoiseEngine.processBlock(buffer);
    
    // Apply GLOBAL effects (LFO, Chorus, Delay, Reverb) - these persist after notes end!
    globalEffects.updateParameters(apvts);
    globalEffects.processBlock(buffer);

    // Apply master volume
    float volume = apvts.getRawParameterValue("VOLUME")->load();
    buffer.applyGain(volume);

    // Copy to visualization buffer
    visualizationBuffer.makeCopyOf(buffer, true);
}

bool MoogVSTAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* MoogVSTAudioProcessor::createEditor()
{
    return new MoogVSTAudioProcessorEditor(*this);
}

void MoogVSTAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void MoogVSTAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState.get() != nullptr)
        if (xmlState->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
}

// Preset management
juce::File MoogVSTAudioProcessor::getPresetsFolder()
{
    auto appData = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    auto presetsFolder = appData.getChildFile("GhostInTheCell").getChildFile("Presets");
    
    if (!presetsFolder.exists())
        presetsFolder.createDirectory();
    
    return presetsFolder;
}

juce::Array<juce::File> MoogVSTAudioProcessor::getAvailablePresets()
{
    juce::Array<juce::File> presets;
    auto folder = getPresetsFolder();
    
    for (auto& file : folder.findChildFiles(juce::File::findFiles, false, "*.preset"))
    {
        presets.add(file);
    }
    
    return presets;
}

void MoogVSTAudioProcessor::loadPreset(const juce::File& presetFile)
{
    DBG("=== LOADING PRESET: " << presetFile.getFileName() << " ===");
    
    if (!presetFile.existsAsFile())
    {
        DBG("ERROR: Preset file does not exist!");
        return;
    }
    
    auto xml = juce::parseXML(presetFile);
    if (xml == nullptr)
    {
        DBG("ERROR: Failed to parse XML!");
        return;
    }
    
    DBG("XML parsed successfully, root tag: " << xml->getTagName());
    
    // Store the preset file and XML for mood switching
    currentPresetFile = presetFile;
    currentPresetXml = std::move(xml);
    
    int paramCount = 0;
    // Load base parameters (skip MOOD sections)
    for (auto* param : currentPresetXml->getChildIterator())
    {
        if (param->hasTagName("PARAM"))
        {
            juce::String paramId = param->getStringAttribute("id");
            float value = (float)param->getDoubleAttribute("value");
            
            if (auto* parameter = apvts.getParameter(paramId))
            {
                // For Choice parameters, the value is already the index (0, 1, 2, 3)
                // We need to normalize it to 0-1 range based on number of choices
                if (auto* choiceParam = dynamic_cast<juce::AudioParameterChoice*>(parameter))
                {
                    int index = juce::jlimit(0, choiceParam->choices.size() - 1, (int)value);
                    float normalized = parameter->convertTo0to1((float)index);
                    parameter->setValueNotifyingHost(normalized);
                    
                    if (paramId == "OSC_TYPE" || paramId == "SYNTH_MODE")
                        DBG("Loading " << paramId << ": value=" << value << " index=" << index << " normalized=" << normalized);
                }
                else
                {
                    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
                    
                    if (paramId == "UNISON_VOICES" || paramId == "UNISON_SPREAD")
                        DBG("Loading " << paramId << ": value=" << value);
                }
                paramCount++;
            }
            else
            {
                DBG("WARNING: Parameter not found: " << paramId);
            }
        }
    }
    
    DBG("Loaded " << paramCount << " parameters");
    
    // Apply initial mood based on current GHOST_INTENSITY
    checkAndApplyMood();
    
    DBG("=== PRESET LOAD COMPLETE ===");
}

void MoogVSTAudioProcessor::checkAndApplyMood()
{
    if (currentPresetXml == nullptr)
        return;
    
    float ghostIntensity = apvts.getRawParameterValue("GHOST_INTENSITY")->load();
    
    // Only apply mood if GHOST_INTENSITY changed significantly
    if (std::abs(ghostIntensity - lastGhostIntensity) < 0.01f)
        return;
    
    lastGhostIntensity = ghostIntensity;
    
    // Determine which mood to apply based on GHOST_INTENSITY value
    juce::String activeMood;
    if (ghostIntensity < 0.33f)
        activeMood = "SAD";
    else if (ghostIntensity < 0.66f)
        activeMood = "HAPPY";
    else
        activeMood = "ANGRY";
    
    applyMoodOverrides(activeMood);
}

void MoogVSTAudioProcessor::applyMoodOverrides(const juce::String& moodName)
{
    if (currentPresetXml == nullptr)
        return;
    
    // Find and apply the specified mood section
    for (auto* moodSection : currentPresetXml->getChildIterator())
    {
        if (moodSection->hasTagName("MOOD") && 
            moodSection->getStringAttribute("name") == moodName)
        {
            // Apply all parameter overrides in this mood
            for (auto* param : moodSection->getChildIterator())
            {
                if (param->hasTagName("PARAM"))
                {
                    juce::String paramId = param->getStringAttribute("id");
                    float value = (float)param->getDoubleAttribute("value");
                    
                    if (auto* parameter = apvts.getParameter(paramId))
                    {
                        parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
                    }
                }
            }
            break;
        }
    }
}

void MoogVSTAudioProcessor::savePreset(const juce::File& presetFile)
{
    auto state = apvts.copyState();
    auto xml = state.createXml();
    
    if (xml != nullptr)
        xml->writeTo(presetFile);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MoogVSTAudioProcessor();
}
