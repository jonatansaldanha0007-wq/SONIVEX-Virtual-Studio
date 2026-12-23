#include "PluginProcessor.h"
#include "modules/SonivexSynthProcessor.h"

SONIVEXAudioProcessor::SONIVEXAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Audio Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Audio Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "SONIVEXState", createParameterLayout())
{
    masterGainDb = parameters.getRawParameterValue("master_gain_db");
    mixauraEnabled = parameters.getRawParameterValue("mixaura_enabled");
    mixauraBypass = parameters.getRawParameterValue("mixaura_bypass");
    mixauraKey = parameters.getRawParameterValue("mixaura_key");
    mixauraScale = parameters.getRawParameterValue("mixaura_scale");
    mixauraRetune = parameters.getRawParameterValue("mixaura_retune_ms");
    mixauraAmount = parameters.getRawParameterValue("mixaura_amount");
    mixauraFlex = parameters.getRawParameterValue("mixaura_flex");
    mixauraHumanize = parameters.getRawParameterValue("mixaura_humanize");
    mixauraVibrato = parameters.getRawParameterValue("mixaura_vibrato");
    mixauraTracking = parameters.getRawParameterValue("mixaura_tracking");
    mixauraMode = parameters.getRawParameterValue("mixaura_mode");
    mixauraQuality = parameters.getRawParameterValue("mixaura_quality");
    for (int i = 0; i < 12; ++i)
        mixauraNotes[(size_t)i] = parameters.getRawParameterValue("mixaura_note_" + juce::String(i));
}

SONIVEXAudioProcessor::~SONIVEXAudioProcessor()
{
    cancelPendingUpdate();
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

    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"mixaura_enabled", 1}, "MixAura AT 007 Enabled", false));
    layout.add(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{"mixaura_bypass", 1}, "MixAura AT 007 Bypass", false));

    juce::StringArray noteNames, scaleNames;
    for (const auto* name : mixaura::kNoteNames) noteNames.add(name);
    for (const auto* name : mixaura::kScaleNames) scaleNames.add(name);

    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"mixaura_key", 1}, "MixAura Key", noteNames, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"mixaura_scale", 1}, "MixAura Scale", scaleNames, 0));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixaura_retune_ms", 1}, "MixAura Retune Speed",
        juce::NormalisableRange<float>{0.1f, 400.0f, 0.1f, 0.35f}, 15.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixaura_amount", 1}, "MixAura Amount",
        juce::NormalisableRange<float>{0.0f, 100.0f, 0.1f}, 100.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixaura_flex", 1}, "MixAura Flex Tune",
        juce::NormalisableRange<float>{0.0f, 100.0f, 0.1f}, 55.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixaura_humanize", 1}, "MixAura Humanize",
        juce::NormalisableRange<float>{0.0f, 100.0f, 0.1f}, 25.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixaura_vibrato", 1}, "MixAura Natural Vibrato",
        juce::NormalisableRange<float>{0.0f, 100.0f, 0.1f}, 50.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"mixaura_tracking", 1}, "MixAura Tracking",
        juce::NormalisableRange<float>{0.0f, 100.0f, 0.1f}, 100.0f));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"mixaura_mode", 1}, "MixAura Mode",
        juce::StringArray{"Natural", "Hard Tune"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{"mixaura_quality", 1}, "MixAura Quality",
        juce::StringArray{"LIVE - Low Latency", "STUDIO - High Quality"}, 0,
        juce::AudioParameterChoiceAttributes().withAutomatable(false)));

    for (int i = 0; i < 12; ++i)
        layout.add(std::make_unique<juce::AudioParameterBool>(
            juce::ParameterID{"mixaura_note_" + juce::String(i), 1},
            "MixAura Note " + juce::String(mixaura::kNoteNames[i]), true));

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

    activeQuality = juce::jlimit(0, 1, (int)mixauraQuality->load(std::memory_order_relaxed));
    mixauraEngine.prepare(sampleRate, (mixaura::QualityMode)activeQuality);
    lastMixauraEnabled = mixauraEnabled->load(std::memory_order_relaxed) > 0.5f;
    const int initialLatency = lastMixauraEnabled ? mixauraEngine.getLatencySamples() : 0;
    setLatencySamples(initialLatency);
    latencyReady.store(lastMixauraEnabled, std::memory_order_release);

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

void SONIVEXAudioProcessor::handleAsyncUpdate()
{
    setLatencySamples(pendingLatencySamples.load(std::memory_order_relaxed));
    latencyReady.store(true, std::memory_order_release);
}

void SONIVEXAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const bool enabled = mixauraEnabled->load(std::memory_order_relaxed) > 0.5f;
    if (enabled != lastMixauraEnabled)
    {
        lastMixauraEnabled = enabled;
        latencyReady.store(false, std::memory_order_release);
        pendingLatencySamples.store(enabled ? mixauraEngine.getLatencySamples() : 0, std::memory_order_relaxed);
        triggerAsyncUpdate();
        quietSamplesForQualitySwitch = 0;
    }

    if (enabled && latencyReady.load(std::memory_order_acquire))
    {
        const int requestedQuality = juce::jlimit(0, 1, (int)mixauraQuality->load(std::memory_order_relaxed));
        if (requestedQuality != activeQuality)
        {
            bool hostPositionAvailable = false;
            bool transportPlaying = true;
            if (auto* playHead = getPlayHead())
            {
                if (auto position = playHead->getPosition())
                {
                    hostPositionAvailable = true;
                    transportPlaying = position->getIsPlaying();
                }
            }

            float inputPeak = 0.0f;
            for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
                for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
                    inputPeak = juce::jmax(inputPeak, std::abs(buffer.getReadPointer(channel)[sample]));

            if (inputPeak < 0.001f)
                quietSamplesForQualitySwitch += buffer.getNumSamples();
            else
                quietSamplesForQualitySwitch = 0;

            const bool safeToSwitch = hostPositionAvailable && !transportPlaying
                && quietSamplesForQualitySwitch >= (int64_t)(getSampleRate() * 0.1);
            if (safeToSwitch)
            {
                mixauraEngine.setQuality((mixaura::QualityMode)requestedQuality);
                activeQuality = requestedQuality;
                quietSamplesForQualitySwitch = 0;
                latencyReady.store(false, std::memory_order_release);
                pendingLatencySamples.store(mixauraEngine.getLatencySamples(), std::memory_order_relaxed);
                triggerAsyncUpdate();
            }
        }
        else
        {
            quietSamplesForQualitySwitch = 0;
        }

        if (latencyReady.load(std::memory_order_acquire))
        {
            mixaura::EngineParams engineParams;
            engineParams.key = (int)mixauraKey->load(std::memory_order_relaxed);
            engineParams.scale = (mixaura::ScaleType)(int)mixauraScale->load(std::memory_order_relaxed);

            uint16_t enabledNotes = 0;
            for (int note = 0; note < 12; ++note)
                if (mixauraNotes[(size_t)note]->load(std::memory_order_relaxed) > 0.5f)
                    enabledNotes = (uint16_t)(enabledNotes | (1u << note));
            engineParams.enabledNotes = enabledNotes;
            engineParams.retuneMs = mixauraRetune->load(std::memory_order_relaxed);
            engineParams.amount = mixauraAmount->load(std::memory_order_relaxed) * 0.01f;
            engineParams.flexTune = mixauraFlex->load(std::memory_order_relaxed) * 0.01f;
            engineParams.humanize = mixauraHumanize->load(std::memory_order_relaxed) * 0.01f;
            engineParams.naturalVibrato = mixauraVibrato->load(std::memory_order_relaxed) * 0.01f;
            engineParams.tracking = mixauraTracking->load(std::memory_order_relaxed) * 0.01f;
            engineParams.mode = (mixaura::CorrectionMode)(int)mixauraMode->load(std::memory_order_relaxed);
            engineParams.bypass = mixauraBypass->load(std::memory_order_relaxed) > 0.5f;
            mixauraEngine.setParams(engineParams);
            mixauraEngine.process(buffer.getArrayOfWritePointers(),
                juce::jmin(buffer.getNumChannels(), mixaura::TuneEngine::kMaxChannels),
                buffer.getNumSamples());
        }
    }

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
