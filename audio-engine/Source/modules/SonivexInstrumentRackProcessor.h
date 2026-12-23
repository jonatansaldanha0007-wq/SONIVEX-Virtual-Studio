#pragma once

#include <JuceHeader.h>
#include <array>
#include <cstdint>
#include "SonivexSamplePlayer.h"

class SonivexInstrumentRackProcessor final : public juce::AudioProcessor
{
public:
    SonivexInstrumentRackProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi) override;
    // Load only while audio processing is suspended.
    bool loadSfzInstrument(const juce::File& sfzFile, juce::String& error);
    static constexpr size_t mixerChannelCount = 3;
    static constexpr size_t midiChannelCount = 16;
    float getMidiChannelMeterLevel(int channel) const noexcept { return channel >= 0 && channel < (int)midiChannelCount ? midiChannelMeterLevels[(size_t)channel].load(std::memory_order_relaxed) : 0.0f; }
    float getMixerMeterLevel(int channel) const noexcept { return channel >= 0 && channel < (int)mixerChannelCount ? mixerMeterLevels[(size_t)channel].load(std::memory_order_relaxed) : 0.0f; }
    void setMixerParameters(const std::array<std::atomic<float>*, mixerChannelCount>& gain,
                            const std::array<std::atomic<float>*, mixerChannelCount>& pan,
                            const std::array<std::atomic<float>*, mixerChannelCount>& mute,
                            const std::array<std::atomic<float>*, mixerChannelCount>& solo);

    juce::AudioProcessorEditor* createEditor() override { return nullptr; }
    bool hasEditor() const override { return false; }
    const juce::String getName() const override { return "SONIVEX Instrument Rack"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.5; }
    int getNumPrograms() override { return 5; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram(int index) override { currentProgram = juce::jlimit(0, 4, index); }
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*, int) override {}

private:
    enum class Patch : int { PianoLike = 0, ElectricKeys, Bass, WarmPad, Lead };
    struct Voice
    {
        int note = -1;
        int channel = 1;
        Patch patch = Patch::PianoLike;
        double phase = 0.0;
        double increment = 0.0;
        float envelope = 0.0f;
        float velocity = 0.0f;
        bool releasing = false;
        bool active = false;
    };
    struct DrumVoice
    {
        int note = -1;
        int channel = 10;
        double phase = 0.0;
        double frequency = 0.0;
        float envelope = 0.0f;
        float noise = 0.0f;
        float decayCoefficient = 0.0f;
        bool active = false;
    };

    static constexpr size_t voiceCount = 24;
    static constexpr size_t drumVoiceCount = 12;
    std::array<Voice, voiceCount> voices {};
    std::array<DrumVoice, drumVoiceCount> drums {};
    double sampleRate = 44100.0;
    float attackCoefficient = 0.0f;
    float releaseCoefficient = 0.0f;
    int currentProgram = 0;
    std::array<int, 16> channelPrograms {};
    uint32_t noiseState = 0x12345678u;
    sonivex::SonivexSamplePlayer samplePlayer;
    juce::AudioBuffer<float> synthBuffer, drumBuffer, sampleBuffer;
    std::array<juce::AudioBuffer<float>, midiChannelCount> synthChannelBuffers, drumChannelBuffers;
    std::array<std::atomic<float>, midiChannelCount> midiChannelMeterLevels {};
    std::array<std::atomic<float>*, mixerChannelCount> mixerGain {}, mixerPan {}, mixerMute {}, mixerSolo {};
    std::array<juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear>, mixerChannelCount> smoothedGain;
    std::array<std::atomic<float>, mixerChannelCount> mixerMeterLevels {};
    std::array<float, mixerChannelCount> smoothedMeterPeaks {};
    void applyMixerAndSum(juce::AudioBuffer<float>& output) noexcept;

    void handleMidi(const juce::MidiMessage& message) noexcept;
    void noteOn(int channel, int note, float velocity) noexcept;
    void noteOff(int channel, int note) noexcept;
    void drumOn(int channel, int note, float velocity) noexcept;
    void render(juce::AudioBuffer<float>& synth, juce::AudioBuffer<float>& drum, int start, int count) noexcept;
    float nextNoise() noexcept;
    float oscillator(double phase, Patch patch, double increment) const noexcept;
    static float polyBlep(float phase, float increment) noexcept;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonivexInstrumentRackProcessor)
};
