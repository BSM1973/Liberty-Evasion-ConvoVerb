#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Convolution.hpp"
#include "MidiLearn.hpp"
#include <array>
#include <atomic>
#include <vector>

namespace ec {
struct Spec { const char* id; const char* name; float min,max,def,step; const char* unit; };
inline constexpr Spec specs[]={
 {"a_pre","A Pre-delay",0,500,18,.1f,"ms"},{"a_damp","A Damping",1000,20000,11000,1,"Hz"},{"a_width","A Width",0,200,100,.1f,"%"},{"a_gain","A Gain",-18,6,0,.1f,"dB"},{"a_pan","A Pan",-100,100,0,.1f,"%"},{"a_mute","A Mute",0,1,0,1,""},
 {"b_pre","B Pre-delay",0,500,18,.1f,"ms"},{"b_damp","B Damping",1000,20000,11000,1,"Hz"},{"b_width","B Width",0,200,100,.1f,"%"},{"b_gain","B Gain",-18,6,0,.1f,"dB"},{"b_pan","B Pan",-100,100,0,.1f,"%"},{"b_mute","B Mute",0,1,0,1,""},
 {"morph","Morph A/B",0,100,25,.1f,"%"},{"mix","Mix",0,100,25,.1f,"%"},{"input","Input gain",-24,12,0,.1f,"dB"},{"output","Output gain",-24,12,0,.1f,"dB"},{"wet","Wet solo",0,1,0,1,""},{"bypass","Bypass",0,1,0,1,""},
 {"lowcut","Low cut",20,1000,100,1,"Hz"},{"duck","Ducking depth",0,100,0,.1f,"%"},{"threshold","Ducking threshold",-60,0,-24,.1f,"dB"},{"ratio","Ratio",1,12,4,.1f,""},{"attack","Attack",1,200,12,.1f,"ms"},{"release","Release",20,2000,250,1,"ms"},{"gate","Reverb gate",0,1,0,1,""},{"gateThreshold","Gate threshold",-80,-6,-48,.1f,"dB"},{"gateRelease","Gate release",10,1000,180,1,"ms"}
};
inline constexpr size_t count=sizeof(specs)/sizeof(specs[0]);
inline int indexOf(const juce::String& id){for(size_t i=0;i<count;++i)if(id==specs[i].id)return int(i);return -1;}
inline float db(float x){return juce::Decibels::decibelsToGain(x);}
inline evasion::IR makeIR(double sr,int engine){
 const double length=engine==0?.25:.48;
 const size_t n=size_t(std::ceil(sr*length))+1;
 evasion::IR ir; for(auto& v:ir)v.assign(n,0);
 uint32_t rng=engine==0?123456u:654321u;
 for(size_t p=0;p<4;++p){
  for(int t=0;t<96;++t){rng=1664525u*rng+1013904223u;double f=t==0?0.015:0.025+0.965*double(t)/95.0;
   const size_t pos=std::min(n-1,size_t(f*(n-1)));
   float sign=(rng&0x80000000u)?1.f:-1.f;
   float amp=float(std::exp(-5*f))*(p==0||p==3?.19f:.085f);
   ir[p][pos]+=sign*amp;
  }
 }
 return ir;
}
class Processor final:public juce::AudioProcessor {
 struct Path{
  evasion::TrueStereoConvolver conv;
  std::vector<std::array<float,2>> delay;
  size_t pos=0;
  float delaySmooth=0;
  std::array<float,2> lp{};
  void prepare(double sr,int id);
  std::array<float,2> run(float l,float r,float delaySamples,float damping,float width,float gain,float pan,float mute,float smooth);
 };
 std::array<Path,2> engines;
 std::array<std::array<float,2>,128> dry{};
 size_t cursor=0;
 double rate=48000;
 float smooth=.001f, envelope=0, gateGain=1;
 std::array<float,2> low{};
 std::array<float,count> smoothed{};
 std::array<std::atomic<float>*,count> values{};
 std::array<juce::RangedAudioParameter*,count> parameters{};
 bool ready=false;
 void process(juce::AudioBuffer<float>&,juce::MidiBuffer&,bool);
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
public:
 juce::AudioProcessorValueTreeState state;
 evasion::MidiLearn<count> midi;
 std::atomic<float> outputL{0},outputR{0};
 std::atomic<bool> reduced{false},lighter{false};
 juce::ValueTree savedPreset;
 Processor();
 const juce::String getName()const override{return "Evasion ConvoVerb";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 1.0;}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const juce::String getProgramName(int)override{return "Init";}
 void changeProgramName(int,const juce::String&)override{}
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 bool isBusesLayoutSupported(const BusesLayout&)const override;
 void prepareToPlay(double,int)override;
 void releaseResources()override{ready=false;}
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& m)override{process(b,m,false);}
 void processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer& m)override{process(b,m,true);}
 juce::AudioProcessorParameter* getBypassParameter()const override{return parameters[17];}
 void getStateInformation(juce::MemoryBlock&)override;
 void setStateInformation(const void*,int)override;
 void resetParameters();
 float value(const juce::String& id)const {auto i=indexOf(id);return i>=0?values[size_t(i)]->load():0;}
};
}
