#include "PluginProcessor.h"
#include "modules/SonivexSynthProcessor.h"

SONIVEXAudioProcessor::SONIVEXAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Audio Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Audio Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "SONIVEXState", createParameterLayout())
{
    masterGainDb = parameters.getRawParameterValue("master_gain_db");
}

SONIVEXAudioProcessor::~SONIVEXAudioProcessor()
{
    releaseResources();
}

juce::AudioProcessorValueTreeState::ParameterLayout SONIVEXAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"master_gain_db", 1},
        "Master Gain",
        juce::NormalisableRange<float>{-60.0f, 6.0f, 0.1f},
        -6.0f));
    return layout;
}

bool SONIVEXAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void SONIVEXAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    masterGainLinear.reset(sampleRate, 0.02);
    masterGainLinear.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(-6.0f));
    buildGraph(sampleRate, samplesPerBlock);
    if (graph)
        graph->prepareToPlay(sampleRate, samplesPerBlock);
}

void SONIVEXAudioProcessor::releaseResources()
{
    if (graph)
        graph->releaseResources();
}

void SONIVEXAudioProcessor::buildGraph(double sampleRate, int samplesPerBlock)
{
    graph = std::make_unique<juce::AudioProcessorGraph>();
    graph->setPlayConfigDetails(getTotalNumInputChannels(), getTotalNumOutputChannels(), sampleRate, samplesPerBlock);

    using IO = juce::AudioProcessorGraph::AudioGraphIOProcessor;
    auto audioInput = graph->addNode(std::make_unique<IO>(IO::audioInputNode));
    auto audioOutput = graph->addNode(std::make_unique<IO>(IO::audioOutputNode));
    auto midiInput = graph->addNode(std::make_unique<IO>(IO::midiInputNode));
    auto synth = graph->addNode(std::make_unique<SonivexSynthProcessor>());

    if (!audioInput || !audioOutput || !midiInput || !synth)
    {
        graph.reset();
        return;
    }

    for (int channel = 0; channel < 2; ++channel)
    {
        graph->addConnection({{audioInput->nodeID, channel}, {audioOutput->nodeID, channel}});
        graph->addConnection({{synth->nodeID, channel}, {audioOutput->nodeID, channel}});
    }
    graph->addConnection({
        {midiInput->nodeID, juce::AudioProcessorGraph::midiChannelIndex},
        {synth->nodeID, juce::AudioProcessorGraph::midiChannelIndex}
    });
}

void SONIVEXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    if (graph)
        graph->processBlock(buffer, midi);
    else
        buffer.clear();

    const float gainDb = masterGainDb != nullptr ? masterGainDb->load(std::memory_order_relaxed) : -6.0f;
    masterGainLinear.setTargetValue(juce::Decibels::decibelsToGain(gainDb));
    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        const float gain = masterGainLinear.getNextValue();
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            buffer.setSample(channel, sample, buffer.getSample(channel, sample) * gain);
    }
}

juce::AudioProcessorEditor* SONIVEXAudioProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor(*this);
}

void SONIVEXAudioProcessor::getStateInformation(juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destination);
}

void SONIVEXAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SONIVEXAudioProcessor();
}
