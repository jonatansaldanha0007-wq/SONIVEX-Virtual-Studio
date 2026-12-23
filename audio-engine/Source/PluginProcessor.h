#pragma once

#include <JuceHeader.h>
#include <memory>

class SONIVEXAudioProcessor final : public juce::AudioProcessor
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
    double getTailLengthSeconds() const override { return 0.15; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destination) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState parameters;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    std::unique_ptr<juce::AudioProcessorGraph> graph;
    std::atomic<float>* masterGainDb = nullptr;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> masterGainLinear;

    void buildGraph(double sampleRate, int samplesPerBlock);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SONIVEXAudioProcessor)
};
