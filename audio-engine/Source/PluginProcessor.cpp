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
    const auto input = layouts.getMainInputChannelSet();
    const auto output = layouts.getMainOutputChannelSet();
    return (input == juce::AudioChannelSet::stereo() || input == juce::AudioChannelSet::disabled())
        && output == juce::AudioChannelSet::stereo();
}

void SONIVEXAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    buildGraph();
    if (graph)
    {
        graph->setPlayConfigDetails(getTotalNumInputChannels(), getTotalNumOutputChannels(), sampleRate, samplesPerBlock);
        graph->prepareToPlay(sampleRate, samplesPerBlock);
    }
}

void SONIVEXAudioProcessor::releaseResources()
{
    if (graph)
        graph->releaseResources();
}

void SONIVEXAudioProcessor::buildGraph()
{
    graph = std::make_unique<juce::AudioProcessorGraph>();
    graph->setPlayConfigDetails(getTotalNumInputChannels(), getTotalNumOutputChannels(), getSampleRate(), getBlockSize());

    using IO = juce::AudioProcessorGraph::AudioGraphIOProcessor;
    auto audioInput = graph->addNode(std::make_unique<IO>(IO::audioInputNode));
    auto audioOutput = graph->addNode(std::make_unique<IO>(IO::audioOutputNode));
    auto midiInput = graph->addNode(std::make_unique<IO>(IO::midiInputNode));
    auto synth = graph->addNode(std::make_unique<SonivexSynthProcessor>());

    if (!audioInput || !audioOutput || !midiInput || !synth)
        return;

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

    const float gainDb = masterGainDb != nullptr ? masterGainDb->load(std::memory_order_relaxed) : -6.0f;
    const float gain = juce::Decibels::decibelsToGain(gainDb);
    buffer.applyGain(gain);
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
