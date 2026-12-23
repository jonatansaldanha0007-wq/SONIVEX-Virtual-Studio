#pragma once
#include <JuceHeader.h>
#include "SonivexSfzParser.h"
#include <array>
#include <vector>
namespace sonivex {
class SonivexSamplePlayer final {
public:
 SonivexSamplePlayer(); ~SonivexSamplePlayer() = default;
 // Call only while audio processing is stopped/suspended: this replaces sample storage.
 bool loadSfzFile(const juce::File& sfzFile, juce::String& error);
 void prepareToPlay(double outputSampleRate) noexcept;
 void releaseResources() noexcept;
 void processBlock(juce::AudioBuffer<float>& output, juce::MidiBuffer& midi, bool clearOutput = true) noexcept;
 int getNumRegions() const noexcept { return static_cast<int>(regions.size()); }
 int getNumLoadedSamples() const noexcept { return static_cast<int>(samples.size()); }
private:
 struct Sample { juce::AudioBuffer<float> audio; double sampleRate = 44100.0; };
 struct Region {
  int sampleIndex=-1, lowKey=0, highKey=127, rootKey=60, lowVelocity=1, highVelocity=127, loopStart=0, loopEnd=0;
  float gain=1.0f, pan=0.0f, attackSeconds=0.005f, releaseSeconds=0.12f; bool loopEnabled=false;
 };
 struct Voice {
  int sampleIndex=-1, regionIndex=-1, note=-1, channel=1; double position=0.0, increment=1.0;
  float envelope=0.0f, velocity=0.0f, attackCoefficient=0.0f, releaseCoefficient=0.0f;
  uint64_t age=0; bool releasing=false, active=false;
 };
 static constexpr size_t maxVoices=32;
 static constexpr int maxSampleSeconds=120;
 static constexpr int64_t maxDecodedBytes=256LL*1024LL*1024LL;
 std::vector<Sample> samples; std::vector<Region> regions; std::array<Voice,maxVoices> voices{};
 double outputSampleRate=44100.0; uint64_t voiceAge=0;
 void handleMidi(const juce::MidiMessage&) noexcept;
 void startVoice(int channel,int note,float velocity) noexcept;
 void stopVoice(int channel,int note) noexcept;
 void render(juce::AudioBuffer<float>&,int start,int count) noexcept;
 static float readInterpolated(const juce::AudioBuffer<float>&,int channel,double position) noexcept;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SonivexSamplePlayer)
};
}
