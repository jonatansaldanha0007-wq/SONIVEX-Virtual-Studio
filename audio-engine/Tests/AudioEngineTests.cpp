#include <JuceHeader.h>
#include <cmath>
#include "modules/SonivexSynthProcessor.h"
#include "modules/SonivexInstrumentRackProcessor.h"
#include "modules/mixaura/TuneEngine.h"
#include "modules/SonivexSfzParser.h"

class SonivexSynthSmokeTest final : public juce::UnitTest
{
public:
    SonivexSynthSmokeTest() : UnitTest("SONIVEX legacy synth smoke test", "Audio Engine") {}
    void runTest() override
    {
        beginTest("Legacy sine synth still renders MIDI");
        SonivexSynthProcessor synth;
        synth.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buffer(2, 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 0);
        synth.processBlock(buffer, midi);
        float peak = 0.0f; bool finite = true;
        for (int ch=0; ch<2; ++ch) for (int i=0; i<512; ++i)
        { const float v=buffer.getSample(ch,i); peak=juce::jmax(peak,std::abs(v)); finite=finite&&std::isfinite(v); }
        expect(finite); expect(peak > 0.0001f);
    }
};
static SonivexSynthSmokeTest sonivexSynthSmokeTest;

class SonivexInstrumentRackTest final : public juce::UnitTest
{
public:
    SonivexInstrumentRackTest() : UnitTest("SONIVEX modular instrument rack", "Audio Engine") {}
    void runTest() override
    {
        beginTest("Piano-like patch renders finite non-zero stereo audio");
        SonivexInstrumentRackProcessor rack;
        rack.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> audio(2, 512);
        juce::MidiBuffer midi;
        midi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.85f), 0);
        rack.processBlock(audio, midi);
        float peak=0.0f; bool finite=true;
        for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i)
        { const float v=audio.getSample(ch,i); peak=juce::jmax(peak,std::abs(v)); finite=finite&&std::isfinite(v); }
        expect(finite); expect(peak > 0.0001f);
        beginTest("Drum channel responds to kick MIDI note");
        audio.clear(); midi.clear();
        midi.addEvent(juce::MidiMessage::noteOn(10, 36, 1.0f), 0);
        rack.processBlock(audio, midi);
        peak=0.0f;
        for(int ch=0;ch<2;++ch) for(int i=0;i<512;++i) peak=juce::jmax(peak,std::abs(audio.getSample(ch,i)));
        expect(peak > 0.0001f);
        expectEquals(rack.getNumPrograms(), 5);
    }
};
static SonivexInstrumentRackTest instrumentRackTest;

class MixauraEngineSmokeTest final : public juce::UnitTest
{
public:
    MixauraEngineSmokeTest() : UnitTest("MixAura AT 007 DSP integration smoke test", "Audio Engine") {}
    void runTest() override
    {
        beginTest("Pinned MixAura DSP processes stereo audio and reports latency");
        mixaura::TuneEngine engine;
        engine.prepare(48000.0, mixaura::QualityMode::LowLatency);
        expect(engine.getLatencySamples() > 0);
        mixaura::EngineParams params;
        params.key=0; params.scale=mixaura::ScaleType::Chromatic; params.enabledNotes=0x0FFF;
        params.mode=mixaura::CorrectionMode::HardTune; params.retuneMs=0.1f; params.amount=1.0f;
        params.flexTune=0.0f; params.humanize=0.0f; params.naturalVibrato=0.0f; params.tracking=0.8f;
        engine.setParams(params);
        constexpr int blockSize=512, blockCount=96;
        juce::AudioBuffer<float> block(2,blockSize);
        float phase=0.0f, peak=0.0f; bool finite=true;
        const float step=juce::MathConstants<float>::twoPi*450.0f/48000.0f;
        for(int b=0;b<blockCount;++b)
        {
            for(int i=0;i<blockSize;++i)
            { const float v=0.2f*std::sin(phase); phase+=step; if(phase>=juce::MathConstants<float>::twoPi) phase-=juce::MathConstants<float>::twoPi; block.setSample(0,i,v); block.setSample(1,i,v); }
            engine.process(block.getArrayOfWritePointers(),2,blockSize);
            for(int ch=0;ch<2;++ch) for(int i=0;i<blockSize;++i)
            { const float v=block.getSample(ch,i); peak=juce::jmax(peak,std::abs(v)); finite=finite&&std::isfinite(v); }
        }
        expect(finite); expect(peak>0.0001f);
        const int liveLatency=engine.getLatencySamples();
        engine.setQuality(mixaura::QualityMode::HighQuality);
        expect(engine.getLatencySamples()>liveLatency);
    }
};
static MixauraEngineSmokeTest mixauraEngineSmokeTest;


class SonivexSfzParserTest final : public juce::UnitTest
{
public:
    SonivexSfzParserTest() : UnitTest("SONIVEX SFZ parser", "Audio Engine") {}
    void runTest() override
    {
        beginTest("Parses regions, group inheritance, key/velocity ranges and envelope opcodes");
        const juce::String sfz =
            "<group> ampeg_attack=0.01 ampeg_release=0.4 volume=-2\\n"
            "<region> sample=piano/C4.wav lokey=48 hikey=60 pitch_keycenter=60 lovel=1 hivel=90 loop_mode=loop_continuous loop_start=100 loop_end=900\\n"
            "<region> sample=piano/C5.wav key=72 pitch_keycenter=72 pan=15";
        const auto parsed = sonivex::SonivexSfzParser::parseText(sfz, juce::File("/instruments/test.sfz"));
        expect(parsed.wasSuccessful());
        expectEquals((int) parsed.regions.size(), 2);
        if (parsed.regions.size() == 2)
        {
            expectEquals(parsed.regions[0].lowKey, 48);
            expectEquals(parsed.regions[0].highKey, 60);
            expectEquals(parsed.regions[0].rootKey, 60);
            expectEquals(parsed.regions[0].highVelocity, 90);
            expect(parsed.regions[0].loopEnabled);
            expectEquals(parsed.regions[0].loopStart, 100);
            expectWithinAbsoluteError(parsed.regions[0].attackSeconds, 0.01f, 0.0001f);
            expectWithinAbsoluteError(parsed.regions[0].releaseSeconds, 0.4f, 0.0001f);
            expectEquals(parsed.regions[1].lowKey, 72);
            expectEquals(parsed.regions[1].highKey, 72);
            expectWithinAbsoluteError(parsed.regions[1].pan, 15.0f, 0.001f);
        }
    }
};
static SonivexSfzParserTest sfzParserTest;

int main()
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    juce::Array<juce::UnitTest*> tests;
    tests.add(&sonivexSynthSmokeTest);
    tests.add(&instrumentRackTest);
    tests.add(&mixauraEngineSmokeTest);
    tests.add(&sfzParserTest);
    runner.runTests(tests);
    int failures=0;
    for(int i=0;i<runner.getNumResults();++i)
        if(const auto* result=runner.getResult(i)) failures+=result->failures;
    return failures==0?0:1;
}
