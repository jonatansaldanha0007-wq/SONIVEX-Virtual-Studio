#include <JuceHeader.h>
#include <cmath>
#include "modules/SonivexSynthProcessor.h"
#include "modules/SonivexInstrumentRackProcessor.h"
#include "modules/mixaura/TuneEngine.h"
#include "modules/SonivexSfzParser.h"
#include "modules/SonivexSamplePlayer.h"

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

        beginTest("Program Change is independent across MIDI channels");
        SonivexInstrumentRackProcessor combinedRack;
        combinedRack.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> combined(2, 512);
        juce::MidiBuffer combinedMidi;
        combinedMidi.addEvent(juce::MidiMessage::programChange(1, 1), 0);
        combinedMidi.addEvent(juce::MidiMessage::programChange(2, 3), 0);
        combinedMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 1);
        combinedMidi.addEvent(juce::MidiMessage::noteOn(2, 60, 0.8f), 1);
        combinedRack.processBlock(combined, combinedMidi);

        SonivexInstrumentRackProcessor firstRack;
        firstRack.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> first(2, 512);
        juce::MidiBuffer firstMidi;
        firstMidi.addEvent(juce::MidiMessage::programChange(1, 1), 0);
        firstMidi.addEvent(juce::MidiMessage::noteOn(1, 60, 0.8f), 1);
        firstRack.processBlock(first, firstMidi);

        SonivexInstrumentRackProcessor secondRack;
        secondRack.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> second(2, 512);
        juce::MidiBuffer secondMidi;
        secondMidi.addEvent(juce::MidiMessage::programChange(2, 3), 0);
        secondMidi.addEvent(juce::MidiMessage::noteOn(2, 60, 0.8f), 1);
        secondRack.processBlock(second, secondMidi);

        float difference = 0.0f;
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
                difference = juce::jmax(difference, std::abs(combined.getSample(ch, i)
                    - first.getSample(ch, i) - second.getSample(ch, i)));
        expect(difference < 0.00001f, "Each MIDI channel must retain its own selected patch.");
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
            "<group> ampeg_attack=0.01 ampeg_release=0.4 volume=-2\n"
            "<region> sample=piano/C4.wav lokey=48 hikey=60 pitch_keycenter=60 lovel=1 hivel=90 loop_mode=loop_continuous loop_start=100 loop_end=900\n"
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

class SonivexSamplePlayerTest final : public juce::UnitTest {
public:
 SonivexSamplePlayerTest():UnitTest("SONIVEX SFZ sample playback","Audio Engine"){}
 void runTest() override {
  beginTest("Loads WAV off-thread and renders from MIDI");
  const auto folder=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SONIVEX_SamplePlayer_Test");
  folder.deleteRecursively();expect(folder.createDirectory());const auto wavFile=folder.getChildFile("tone.wav");
  juce::WavAudioFormat wav;auto stream=wavFile.createOutputStream();expect(stream!=nullptr);
  if(stream!=nullptr){juce::AudioBuffer<float> source(1,4096);for(int i=0;i<source.getNumSamples();++i)source.setSample(0,i,0.5f*std::sin(juce::MathConstants<float>::twoPi*440.0f*i/44100.0f));
   std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.release(),44100.0,1,24,{},0));expect(writer!=nullptr);if(writer!=nullptr)expect(writer->writeFromAudioSampleBuffer(source,0,source.getNumSamples()));}
  const auto sfz=folder.getChildFile("test.sfz");expect(sfz.replaceWithText("<region> sample=tone.wav key=69 pitch_keycenter=69 ampeg_attack=0.001 ampeg_release=0.02"));
  sonivex::SonivexSamplePlayer player;juce::String error;const bool loaded=player.loadSfzFile(sfz,error);expect(loaded,error);
  expectEquals(player.getNumRegions(),1);expectEquals(player.getNumLoadedSamples(),1);
  beginTest("A failed SFZ replacement preserves the previous playable instrument");
  const auto invalidSfz = folder.getChildFile("invalid.sfz");
  expect(invalidSfz.replaceWithText("<region> sample=missing.wav key=69"));
  juce::String replacementError;
  expect(!player.loadSfzFile(invalidSfz, replacementError));
  expectEquals(player.getNumRegions(), 1);
  expectEquals(player.getNumLoadedSamples(), 1);
  if(loaded){player.prepareToPlay(48000.0);juce::AudioBuffer<float> output(2,512);juce::MidiBuffer midi;midi.addEvent(juce::MidiMessage::noteOn(1,69,0.9f),0);player.processBlock(output,midi);
   float peak=0.0f;bool finite=true;for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i){const float x=output.getSample(ch,i);peak=juce::jmax(peak,std::abs(x));finite=finite&&std::isfinite(x);}expect(finite);expect(peak>0.001f);
   midi.clear();midi.addEvent(juce::MidiMessage::noteOff(1,69),0);player.processBlock(output,midi);}
  beginTest("All Notes Off on one MIDI channel does not release SFZ voices on other channels");
  const auto channelSfz=folder.getChildFile("channel-routing.sfz");
  expect(channelSfz.replaceWithText("<region> sample=tone.wav key=69 pitch_keycenter=69 ampeg_attack=0.001 ampeg_release=0.001"));
  sonivex::SonivexSamplePlayer mixedPlayer, channelTwoPlayer;
  juce::String channelError;
  expect(mixedPlayer.loadSfzFile(channelSfz,channelError),channelError);
  expect(channelTwoPlayer.loadSfzFile(channelSfz,channelError),channelError);
  mixedPlayer.prepareToPlay(48000.0); channelTwoPlayer.prepareToPlay(48000.0);
  juce::AudioBuffer<float> mixedBlock(2,512), channelTwoBlock(2,512);
  juce::MidiBuffer mixedStart, channelTwoStart;
  mixedStart.addEvent(juce::MidiMessage::noteOn(1,69,0.8f),0);
  mixedStart.addEvent(juce::MidiMessage::noteOn(2,69,0.8f),0);
  channelTwoStart.addEvent(juce::MidiMessage::noteOn(2,69,0.8f),0);
  mixedPlayer.processBlock(mixedBlock,mixedStart);
  channelTwoPlayer.processBlock(channelTwoBlock,channelTwoStart);
  juce::MidiBuffer stopChannelOne;
  stopChannelOne.addEvent(juce::MidiMessage::allNotesOff(1),0);
  mixedPlayer.processBlock(mixedBlock,stopChannelOne);
  channelTwoPlayer.processBlock(channelTwoBlock,channelTwoStart = juce::MidiBuffer{});
  float channelDifference=0.0f;
  for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i)
   channelDifference=juce::jmax(channelDifference,std::abs(mixedBlock.getSample(ch,i)-channelTwoBlock.getSample(ch,i)));
  expect(channelDifference<0.0001f,"Channel 2 SFZ voice must continue identically after channel 1 All Notes Off.");
  folder.deleteRecursively();
  beginTest("Rack loads an SFZ instrument and renders its samples");
  const auto rackFolder=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("SONIVEX_Rack_Sampler_Test");
  rackFolder.deleteRecursively();expect(rackFolder.createDirectory());
  const auto rackWav=rackFolder.getChildFile("rack-tone.wav");
  auto rackStream=rackWav.createOutputStream();expect(rackStream!=nullptr);
  if(rackStream!=nullptr){
   juce::AudioBuffer<float> source(1,4096);
   for(int i=0;i<source.getNumSamples();++i)source.setSample(0,i,0.4f*std::sin(juce::MathConstants<float>::twoPi*330.0f*i/44100.0f));
   juce::WavAudioFormat wav;std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(rackStream.release(),44100.0,1,24,{},0));
   expect(writer!=nullptr);if(writer!=nullptr)expect(writer->writeFromAudioSampleBuffer(source,0,source.getNumSamples()));
  }
  const auto rackSfz=rackFolder.getChildFile("rack.sfz");
  expect(rackSfz.replaceWithText("<region> sample=rack-tone.wav key=57 pitch_keycenter=57"));
  SonivexInstrumentRackProcessor rack;rack.prepareToPlay(48000.0,512);
  juce::String loadError;const bool rackLoaded=rack.loadSfzInstrument(rackSfz,loadError);expect(rackLoaded,loadError);
  juce::AudioBuffer<float> rackAudio(2,512);juce::MidiBuffer rackMidi;
  rackMidi.addEvent(juce::MidiMessage::noteOn(1,57,0.9f),0);rack.processBlock(rackAudio,rackMidi);
  float rackPeak=0.0f;bool rackFinite=true;
  for(int ch=0;ch<2;++ch)for(int i=0;i<512;++i){const float x=rackAudio.getSample(ch,i);rackPeak=juce::jmax(rackPeak,std::abs(x));rackFinite=rackFinite&&std::isfinite(x);}
  expect(rackFinite);expect(rackPeak>0.001f);
  rackFolder.deleteRecursively();
 }
}; static SonivexSamplePlayerTest samplePlayerTest;

int main()
{
    juce::UnitTestRunner runner;
    runner.setAssertOnFailure(false);
    juce::Array<juce::UnitTest*> tests;
    tests.add(&sonivexSynthSmokeTest);
    tests.add(&instrumentRackTest);
    tests.add(&mixauraEngineSmokeTest);
    tests.add(&sfzParserTest);
    tests.add(&samplePlayerTest);
    runner.runTests(tests);
    int failures=0;
    for(int i=0;i<runner.getNumResults();++i)
        if(const auto* result=runner.getResult(i)) failures+=result->failures;
    return failures==0?0:1;
}
