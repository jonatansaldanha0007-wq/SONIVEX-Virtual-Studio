#pragma once

#include <JuceHeader.h>
#include "modules/mixaura/TuneEngine.h"
#include <array>
#include <memory>
#include <juce_dsp/juce_dsp.h>

class SonivexInstrumentRackProcessor;

class SONIVEXAudioProcessor final : public juce::AudioProcessor, private juce::AsyncUpdater
{
public:
    SONIVEXAudioProcessor();
    ~SONIVEXAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "SONIVEX Virtual Studio"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    // Longest synthesized drum tail is the kick (0.42 s exponential time constant,
    // rendered until its envelope falls below 0.0005), approximately 3.2 seconds.
    double getTailLengthSeconds() const override { return 3.3; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

    // Safely loads an SFZ while plugin processing is suspended.
    bool loadSfzInstrument(const juce::File& sfzFile, juce::String& error);
    juce::String getLoadedSfzPath() const { return loadedSfzPath; }
    float getMixerMeterLevel(int channel) const noexcept { return instrumentRack != nullptr ? instrumentRack->getMixerMeterLevel(channel) : 0.0f; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    std::unique_ptr<juce::AudioProcessorGraph> graph;
    SonivexInstrumentRackProcessor* instrumentRack = nullptr; // Owned by graph.
    std::atomic<float>* masterGainDb = nullptr;
    std::atomic<float>* masterReverbWet = nullptr;
    std::atomic<float>* masterStereoWidth = nullptr;
    std::array<std::atomic<float>*, 3> mixerGain {}, mixerPan {}, mixerMute {}, mixerSolo {};
    juce::dsp::Reverb masterReverb;
    juce::String loadedSfzPath, pendingSfzPath;

    std::atomic<float>* mixauraEnabled = nullptr;
    std::atomic<float>* mixauraBypass = nullptr;
    std::atomic<float>* mixauraKey = nullptr;
    std::atomic<float>* mixauraScale = nullptr;
    std::atomic<float>* mixauraRetune = nullptr;
    std::atomic<float>* mixauraAmount = nullptr;
    std::atomic<float>* mixauraFlex = nullptr;
    std::atomic<float>* mixauraHumanize = nullptr;
    std::atomic<float>* mixauraVibrato = nullptr;
    std::atomic<float>* mixauraTracking = nullptr;
    std::atomic<float>* mixauraMode = nullptr;
    std::atomic<float>* mixauraQuality = nullptr;
    std::array<std::atomic<float>*, 12> mixauraNotes {};

    mixaura::TuneEngine mixauraEngine;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGainLinear;
    std::atomic<int> pendingLatencySamples { 0 };
    std::atomic<bool> latencyReady { false };
    int activeQuality = 0;
    int64_t quietSamplesForQualitySwitch = 0;
    bool lastMixauraEnabled = false;

    void buildGraph(double sampleRate, int samplesPerBlock);
    void handleAsyncUpdate() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SONIVEXAudioProcessor)
};
