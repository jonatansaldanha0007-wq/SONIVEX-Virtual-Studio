#include <JuceHeader.h>
#include <cmath>
#include "modules/SonivexSynthProcessor.h"
#include "modules/mixaura/TuneEngine.h"

class SonivexSynthSmokeTest final : public juce::UnitTest
{
public:
    SonivexSynthSmokeTest() : UnitTest("SONIVEX synth smoke test", "Audio Engine") {}

    void runTest() override
    {
        beginTest("MIDI note produces finite non-zero audio with fixed voice storage");
        SonivexSynthProcessor synth;
        synth.prepareToPlay(48000.0, 512);

        juce::AudioBuffer<float> buffer(2, 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        synth.processBlock(buffer, midi);

        float peak = 0.0f;
        bool allFinite = true;
        for (int channel = 0; channel < buffer.getNumChannels(); ++channel)
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            {
                const float value = buffer.getSample(channel, sample);
                peak = juce::jmax(peak, std::abs(value));
                allFinite = allFinite && std::isfinite(value);
            }

        expect(allFinite, "Synth output must not contain NaN or infinity.");
        expect(peak > 0.0001f, "A MIDI note-on should generate audible non-zero samples.");

        juce::MidiBuffer noteOff;
        noteOff.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
        synth.processBlock(buffer, noteOff);
        synth.releaseResources();
    }
};

static SonivexSynthSmokeTest sonivexSynthSmokeTest;

class MixauraEngineSmokeTest final : public juce::UnitTest
{
public:
    MixauraEngineSmokeTest() : UnitTest("MixAura AT 007 DSP integration smoke test", "Audio Engine") {}

    void runTest() override
    {
        beginTest("Pinned MixAura DSP processes stereo audio with finite output and reports latency");
        mixaura::TuneEngine engine;
        engine.prepare(48000.0, mixaura::QualityMode::LowLatency);

        expect(engine.getLatencySamples() > 0, "The pitch engine must report its algorithmic latency.");

        mixaura::EngineParams params;
        params.key = 0;
        params.scale = mixaura::ScaleType::Chromatic;
        params.enabledNotes = 0x0FFF;
        params.mode = mixaura::CorrectionMode::HardTune;
        params.retuneMs = 0.1f;
        params.amount = 1.0f;
        params.flexTune = 0.0f;
        params.humanize = 0.0f;
        params.naturalVibrato = 0.0f;
        params.tracking = 0.8f;
        engine.setParams(params);

        constexpr int blockSize = 512;
        constexpr int blockCount = 96;
        juce::AudioBuffer<float> block(2, blockSize);
        float phase = 0.0f;
        const float phaseStep = juce::MathConstants<float>::twoPi * 450.0f / 48000.0f;
        float peak = 0.0f;
        bool allFinite = true;

        for (int blockIndex = 0; blockIndex < blockCount; ++blockIndex)
        {
            for (int sample = 0; sample < blockSize; ++sample)
            {
                const float value = 0.2f * std::sin(phase);
                phase += phaseStep;
                if (phase >= juce::MathConstants<float>::twoPi)
                    phase -= juce::MathConstants<float>::twoPi;
                block.setSample(0, sample, value);
                block.setSample(1, sample, value);
            }

            engine.process(block.getArrayOfWritePointers(), 2, blockSize);
            for (int channel = 0; channel < 2; ++channel)
                for (int sample = 0; sample < blockSize; ++sample)
                {
                    const float value = block.getSample(channel, sample);
                    peak = juce::jmax(peak, std::abs(value));
                    allFinite = allFinite && std::isfinite(value);
                }
        }

        expect(allFinite, "MixAura output must not contain NaN or infinity.");
        expect(peak > 0.0001f, "A sustained vocal-range tone must produce non-zero output.");

        const int liveLatency = engine.getLatencySamples();
        engine.setQuality(mixaura::QualityMode::HighQuality);
        expect(engine.getLatencySamples() > liveLatency,
               "Studio quality should report its larger low-frequency analysis latency.");
    }
};

static MixauraEngineSmokeTest mixauraEngineSmokeTest;


int main()
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    juce::Array<juce::UnitTest*> tests;
    tests.add(&sonivexSynthSmokeTest);
    tests.add(&mixauraEngineSmokeTest);
    runner.runTests(tests);

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        if (const auto* result = runner.getResult(i))
            failures += result->failures;

    return failures == 0 ? 0 : 1;
}
