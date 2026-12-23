#include <JuceHeader.h>
#include <cmath>
#include "modules/SonivexSynthProcessor.h"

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

int main()
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    juce::Array<juce::UnitTest*> tests;
    tests.add(&sonivexSynthSmokeTest);
    runner.runTests(tests);

    int failures = 0;
    for (int i = 0; i < runner.getNumResults(); ++i)
        if (const auto* result = runner.getResult(i))
            failures += result->failures;

    return failures == 0 ? 0 : 1;
}
