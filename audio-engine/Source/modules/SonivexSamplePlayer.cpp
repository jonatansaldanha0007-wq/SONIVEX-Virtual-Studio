#include "SonivexSamplePlayer.h"
#include <algorithm>
#include <cmath>
namespace sonivex {
SonivexSamplePlayer::SonivexSamplePlayer() = default;
bool SonivexSamplePlayer::loadSfzFile(const juce::File& sfzFile, juce::String& error) {
 error.clear();
 if(!sfzFile.existsAsFile()){error="SFZ file does not exist: "+sfzFile.getFullPathName();return false;}
 const auto parsed=SonivexSfzParser::parseText(sfzFile.loadFileAsString(),sfzFile);
 if(!parsed.wasSuccessful()){error=parsed.error.isNotEmpty()?parsed.error:"SFZ contains no playable regions.";return false;}
 juce::AudioFormatManager formats; formats.registerBasicFormats();
 std::vector<Region> loadedRegions; std::vector<Sample> loadedSamples; juce::StringArray loadedPaths; int64_t decodedBytes=0;
 for(const auto& source:parsed.regions) {
  if(!source.sampleFile.existsAsFile()){error="Missing sample file: "+source.sampleFile.getFullPathName();return false;}
  int sampleIndex=loadedPaths.indexOf(source.sampleFile.getFullPathName());
  if(sampleIndex<0) {
   std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(source.sampleFile));
   if(reader==nullptr){error="Unsupported or unreadable sample: "+source.sampleFile.getFullPathName();return false;}
   if(reader->sampleRate<=0.0||reader->lengthInSamples<=0||reader->lengthInSamples>static_cast<int64_t>(reader->sampleRate*maxSampleSeconds)||reader->numChannels<1||reader->numChannels>2){error="Sample dimensions exceed supported limits: "+source.sampleFile.getFullPathName();return false;}
   const int channels=static_cast<int>(reader->numChannels), length=static_cast<int>(reader->lengthInSamples);
   const int64_t bytes=static_cast<int64_t>(channels)*length*static_cast<int64_t>(sizeof(float));
   if(decodedBytes+bytes>maxDecodedBytes){error="SFZ decoded sample memory limit (256 MiB) exceeded.";return false;}
   Sample sample; sample.audio.setSize(channels,length,false,false,true);
   if(!reader->read(&sample.audio,0,length,0,true,channels>1)){error="Failed to decode sample: "+source.sampleFile.getFullPathName();return false;}
   sample.sampleRate=reader->sampleRate; sampleIndex=static_cast<int>(loadedSamples.size());
   loadedPaths.add(source.sampleFile.getFullPathName()); loadedSamples.push_back(std::move(sample)); decodedBytes+=bytes;
  }
  const auto& audio=loadedSamples[static_cast<size_t>(sampleIndex)].audio; Region r;
  r.sampleIndex=sampleIndex;r.lowKey=source.lowKey;r.highKey=source.highKey;r.rootKey=source.rootKey;
  r.lowVelocity=source.lowVelocity;r.highVelocity=source.highVelocity;r.loopStart=source.loopStart;
  r.loopEnd=source.loopEnd>0?juce::jmin(source.loopEnd,audio.getNumSamples()):audio.getNumSamples();
  r.loopEnabled=source.loopEnabled&&r.loopEnd>r.loopStart;r.gain=juce::Decibels::decibelsToGain(source.volumeDb);
  r.pan=juce::jlimit(-1.0f,1.0f,source.pan*0.01f);r.attackSeconds=source.attackSeconds;r.releaseSeconds=source.releaseSeconds;
  loadedRegions.push_back(r);
 }
 samples=std::move(loadedSamples);regions=std::move(loadedRegions);voices={};return !regions.empty();
}
void SonivexSamplePlayer::prepareToPlay(double rate) noexcept {outputSampleRate=rate>0.0?rate:44100.0;voices={};}
void SonivexSamplePlayer::releaseResources() noexcept {voices={};}
void SonivexSamplePlayer::processBlock(juce::AudioBuffer<float>& output,juce::MidiBuffer& midi,bool clearOutput) noexcept {
 juce::ScopedNoDenormals noDenormals;if(clearOutput)output.clear();int cursor=0;
 for(const auto metadata:midi){const int position=juce::jlimit(cursor,output.getNumSamples(),metadata.samplePosition);render(output,cursor,position-cursor);handleMidi(metadata.getMessage());cursor=position;}
 render(output,cursor,output.getNumSamples()-cursor);
}
void SonivexSamplePlayer::handleMidi(const juce::MidiMessage& m) noexcept {
 if(m.isNoteOn())startVoice(m.getChannel(),m.getNoteNumber(),m.getFloatVelocity());
 else if(m.isNoteOff())stopVoice(m.getChannel(),m.getNoteNumber());
 else if(m.isAllNotesOff()||m.isAllSoundOff()){const int channel=m.getChannel();for(auto& v:voices)if(v.active&&(channel==0||v.channel==channel))v.releasing=true;}
}
void SonivexSamplePlayer::startVoice(int channel,int note,float velocity) noexcept {
 int selected=-1;
 for(int i=0;i<static_cast<int>(regions.size());++i){const auto& r=regions[static_cast<size_t>(i)];if(note>=r.lowKey&&note<=r.highKey&&velocity*127.0f>=r.lowVelocity&&velocity*127.0f<=r.highVelocity){selected=i;break;}}
 if(selected<0)return;
 auto it=std::find_if(voices.begin(),voices.end(),[](const Voice& v){return !v.active;});
 if(it==voices.end())it=std::min_element(voices.begin(),voices.end(),[](const Voice&a,const Voice&b){return a.age<b.age;});
 const auto& r=regions[static_cast<size_t>(selected)];const auto& s=samples[static_cast<size_t>(r.sampleIndex)];auto& v=*it;v={};
 v.sampleIndex=r.sampleIndex;v.regionIndex=selected;v.note=note;v.channel=channel;
 v.increment=(s.sampleRate/outputSampleRate)*std::pow(2.0,static_cast<double>(note-r.rootKey)/12.0);
 v.velocity=juce::jlimit(0.0f,1.0f,velocity);
 v.attackCoefficient=r.attackSeconds<=0.0f?1.0f:1.0f-std::exp(-1.0f/(r.attackSeconds*static_cast<float>(outputSampleRate)));
 v.releaseCoefficient=r.releaseSeconds<=0.0f?1.0f:1.0f-std::exp(-1.0f/(r.releaseSeconds*static_cast<float>(outputSampleRate)));
 v.age=++voiceAge;v.active=true;
}
void SonivexSamplePlayer::stopVoice(int channel,int note) noexcept {for(auto&v:voices)if(v.active&&v.channel==channel&&v.note==note)v.releasing=true;}
float SonivexSamplePlayer::readInterpolated(const juce::AudioBuffer<float>& a,int ch,double p) noexcept {
 const int n=a.getNumSamples(),i=static_cast<int>(p);if(i<0||i>=n)return 0.0f;const int j=juce::jmin(i+1,n-1);const float f=static_cast<float>(p-i);return a.getSample(ch,i)+(a.getSample(ch,j)-a.getSample(ch,i))*f;
}
void SonivexSamplePlayer::render(juce::AudioBuffer<float>& out,int start,int count) noexcept {
 const int outChannels=out.getNumChannels();
 for(auto&v:voices){if(!v.active)continue;const auto&s=samples[static_cast<size_t>(v.sampleIndex)];const auto&r=regions[static_cast<size_t>(v.regionIndex)];
  const int sampleChannels=s.audio.getNumChannels();const float lg=r.gain*std::sqrt(0.5f*(1.0f-r.pan)),rg=r.gain*std::sqrt(0.5f*(1.0f+r.pan));
  for(int i=start;i<start+count&&v.active;++i){
   if(v.position>=s.audio.getNumSamples()){if(r.loopEnabled)v.position=r.loopStart;else{v.active=false;break;}}
   if(r.loopEnabled&&v.position>=r.loopEnd)v.position=r.loopStart+std::fmod(v.position-r.loopStart,static_cast<double>(r.loopEnd-r.loopStart));
   if(v.releasing)v.envelope+=(0.0f-v.envelope)*v.releaseCoefficient;else v.envelope+=(1.0f-v.envelope)*v.attackCoefficient;
   const float left=readInterpolated(s.audio,0,v.position),right=sampleChannels==1?left:readInterpolated(s.audio,1,v.position);
   const float amp=v.envelope*v.velocity*0.7f;if(outChannels>0)out.addSample(0,i,left*amp*lg);if(outChannels>1)out.addSample(1,i,right*amp*rg);
   v.position+=v.increment;if(v.releasing&&v.envelope<0.00004f)v.active=false;
  }
 }
}
}
