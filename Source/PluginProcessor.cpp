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
        synth.addVoice(new SynthVoice(apvts));
    
    synth.addSound(new SynthSound());
}

MoogVSTAudioProcessor::~MoogVSTAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout MoogVSTAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Oscillator
    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        "OSC_TYPE", "Oscillator Type", 
        juce::StringArray{"Sine", "Saw", "Square", "Triangle"}, 1));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "OSC_DETUNE", "Oscillator Detune",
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

    // Ghost Intensity (smooth drag, snaps to 3 modes on release: 0.0=sad, 0.5=happy, 1.0=angry)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "GHOST_INTENSITY", "Ghost Intensity",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f));

    // Master Volume
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        "VOLUME", "Volume",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.5f));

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

void MoogVSTAudioProcessor::setCurrentProgram(int index)
{
}

const juce::String MoogVSTAudioProcessor::getProgramName(int index)
{
    return {};
}

void MoogVSTAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
}

void MoogVSTAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate(sampleRate);
    midiCollector.reset(sampleRate);
    
    // Prepare visualization buffer
    visualizationBuffer.setSize(2, samplesPerBlock);
    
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
    
    // Get MIDI from the keyboard component
    juce::MidiBuffer incomingMidi;
    midiCollector.removeNextBlockOfMessages(incomingMidi, buffer.getNumSamples());
    
    // Merge with any existing MIDI
    midiMessages.addEvents(incomingMidi, 0, buffer.getNumSamples(), 0);
    
    buffer.clear();
    synth.renderNextBlock(buffer, midiMessages, 0, buffer.getNumSamples());
    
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

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MoogVSTAudioProcessor();
}
