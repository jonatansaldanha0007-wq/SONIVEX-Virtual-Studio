#pragma once

#include <JuceHeader.h>
#include <array>

class SonivexSynthProcessor final : public juce::AudioProcessor
{
public:
    SonivexSynthProcessor();

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "SONIVEX Basic Synth"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.15; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

private:
    struct Voice
    {
        int note = -1;
        double phase = 0.0;
        double phaseIncrement = 0.0;
        float envelope = 0.0f;
        float target = 0.0f;
        bool active = false;
    };

    static constexpr size_t voiceCount = 16;
    std::array<Voice, voiceCount> voices {};
    double currentSampleRate = 44100.0;
    float attackCoefficient = 0.0f;
    float releaseCoefficient = 0.0f;

    void handleMidi(const juce::MidiMessage& message) noexcept;
    void render(juce::AudioBuffer<float>& buffer, int startSample, int numSamples) noexcept;
    void noteOn(int note, float velocity) noexcept;
    void noteOff(int note) noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonivexSynthProcessor)
};
