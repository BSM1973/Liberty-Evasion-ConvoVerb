#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Convolution.hpp"
#include "NonUniform.hpp"
#include "MidiLearn.hpp"
#include "IRLoader.hpp"
#include "FactoryLibrary.hpp"
#include "AdvancedDSP.hpp"
#include "CreativeDSP.hpp"
#include "Analyzer.hpp"
#include <array>
#include <atomic>
#include <vector>

namespace ec {
struct Spec { const char* id; const char* name; float min,max,def,step; const char* unit; };
inline constexpr Spec specs[]={
 {"a_pre","A Pre-delay",0,500,18,.1f,"ms"},{"a_damp","A Damping",1000,20000,11000,1,"Hz"},{"a_width","A Width",0,200,100,.1f,"%"},{"a_gain","A Gain",-18,6,0,.1f,"dB"},{"a_pan","A Pan",-100,100,0,.1f,"%"},{"a_mute","A Mute",0,1,0,1,""},
 {"b_pre","B Pre-delay",0,500,18,.1f,"ms"},{"b_damp","B Damping",1000,20000,11000,1,"Hz"},{"b_width","B Width",0,200,100,.1f,"%"},{"b_gain","B Gain",-18,6,0,.1f,"dB"},{"b_pan","B Pan",-100,100,0,.1f,"%"},{"b_mute","B Mute",0,1,0,1,""},
 {"morph","Morph A/B",0,100,25,.1f,"%"},{"mix","Mix",0,100,25,.1f,"%"},{"input","Input gain",-24,12,0,.1f,"dB"},{"output","Output gain",-24,12,0,.1f,"dB"},{"wet","Wet solo",0,1,0,1,""},{"bypass","Bypass",0,1,0,1,""},
 {"lowcut","Low cut",20,1000,100,1,"Hz"},{"duck","Ducking depth",0,100,0,.1f,"%"},{"threshold","Ducking threshold",-60,0,-24,.1f,"dB"},{"ratio","Ratio",1,12,4,.1f,""},{"attack","Attack",1,200,12,.1f,"ms"},{"release","Release",20,2000,250,1,"ms"},{"gate","Reverb gate",0,1,0,1,""},{"gateThreshold","Gate threshold",-80,-6,-48,.1f,"dB"},{"gateRelease","Gate release",10,1000,180,1,"ms"},
 {"a_size","A Size",25,200,100,0.1f, "%"},
 {"a_decay","A Decay",10,400,100,0.1f, "%"},
 {"a_start","A IR start position",0,95,0,0.1f, "%"},
 {"a_end","A IR end position",5,100,100,0.1f, "%"},
 {"a_fadein","A IR fade in",0,50,0,0.1f, "%"},
 {"a_fadeout","A IR fade out",0,50,10,0.1f, "%"},
 {"a_earlylate","A Early / late balance",-100,100,0,0.1f, "%"},
 {"a_reverse","A Reverse impulse",0,1,0,1, ""},
 {"a_normalize","A Normalize IR",0,1,0,1, ""},
 {"b_size","B Size",25,200,100,0.1f, "%"},
 {"b_decay","B Decay",10,400,100,0.1f, "%"},
 {"b_start","B IR start position",0,95,0,0.1f, "%"},
 {"b_end","B IR end position",5,100,100,0.1f, "%"},
 {"b_fadein","B IR fade in",0,50,0,0.1f, "%"},
 {"b_fadeout","B IR fade out",0,50,10,0.1f, "%"},
 {"b_earlylate","B Early / late balance",-100,100,0,0.1f, "%"},
 {"b_reverse","B Reverse impulse",0,1,0,1, ""},
 {"b_normalize","B Normalize IR",0,1,0,1, ""},
 {"routing","Routing",0,4,0,1,""},
 {"split","Frequency split",40,12000,900,1,"Hz"},
 {"phase","Phase-aware morph",0,1,0,1,""},
 {"sidechain","External sidechain",0,1,0,1,""},
 {"gateAttack","Gate attack",1,200,12,0.1f,"ms"},
 {"gateHold","Gate hold",0,1000,0,1,"ms"},
 {"a_lowHz","A Low shelf frequency",40,500,120,1,"Hz"},
 {"a_lowGain","A Low shelf gain",-18,18,0,0.1f,"dB"},
 {"a_midHz","A Mid frequency",100,12000,1500,1,"Hz"},
 {"a_midGain","A Mid gain",-18,18,0,0.1f,"dB"},
 {"a_midQ","A Mid Q",0.25f,8,0.707f,0.001f,""},
 {"a_highHz","A High shelf frequency",1000,18000,6000,1,"Hz"},
 {"a_highGain","A High shelf gain",-18,18,0,0.1f,"dB"},
 {"a_dampHz","A Damping shelf frequency",500,18000,5000,1,"Hz"},
 {"a_dampGain","A Damping shelf gain",-24,0,0,0.1f,"dB"},
 {"a_solo","A Solo",0,1,0,1,""},
 {"a_polarity","A Invert polarity",0,1,0,1,""},
 {"b_lowHz","B Low shelf frequency",40,500,120,1,"Hz"},
 {"b_lowGain","B Low shelf gain",-18,18,0,0.1f,"dB"},
 {"b_midHz","B Mid frequency",100,12000,1500,1,"Hz"},
 {"b_midGain","B Mid gain",-18,18,0,0.1f,"dB"},
 {"b_midQ","B Mid Q",0.25f,8,0.707f,0.001f,""},
 {"b_highHz","B High shelf frequency",1000,18000,6000,1,"Hz"},
 {"b_highGain","B High shelf gain",-18,18,0,0.1f,"dB"},
 {"b_dampHz","B Damping shelf frequency",500,18000,5000,1,"Hz"},
 {"b_dampGain","B Damping shelf gain",-24,0,0,0.1f,"dB"},
 {"b_solo","B Solo",0,1,0,1,""},
 {"b_polarity","B Invert polarity",0,1,0,1,""},
 {"freeze","Freeze",0,1,0,1,""},
 {"hybrid","Hybrid algorithmic mix",0,100,0,0.1f,"%"},
 {"algoDecay","Algorithmic decay",0.2f,20,3,0.01f,"s"},
 {"algoDamp","Algorithmic damping",500,18000,6500,1,"Hz"},
 {"shimmer","Shimmer amount",0,100,0,0.1f,"%"},
 {"shimmerPitch","Shimmer interval",-24,24,12,1,"st"},
 {"shimmerFeedback","Shimmer feedback",0,65,25,0.1f,"%"},
 {"modDepth","Modulation depth",0,25,0,0.01f,"ms"},
 {"modRate","Modulation rate",0.02f,12,0.35f,0.01f,"Hz"},
 {"modPhase","Stereo phase",0,360,90,1,"deg"},
 {"modShape","Modulation waveform",0,3,0,1,""},
 {"modSync","Modulation tempo sync",0,1,0,1,""},
 {"modDivision","Modulation division",0,17,6,1,""},
 {"a_sync","A Pre-delay sync",0,1,0,1,""},
 {"a_division","A Pre-delay division",0,17,12,1,""},
 {"b_sync","B Pre-delay sync",0,1,0,1,""},
 {"b_division","B Pre-delay division",0,17,12,1,""},
 {"reverseMix","Reverse reverb mix",0,100,0,0.1f,"%"},
 {"reverseWindow","Reverse window",40,1000,300,1,"ms"},
 {"reverseCurve","Reverse grain curve",0.25f,4,1,0.01f,""},
 {"dynamicAmount","Dynamic reverb amount",-100,100,0,0.1f,"%"},
 {"dynamicThreshold","Dynamic threshold",-60,0,-24,0.1f,"dB"},
 {"dynamicAttack","Envelope attack",1,500,20,1,"ms"},
 {"dynamicRelease","Envelope release",10,3000,250,1,"ms"}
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
  std::unique_ptr<evasion::NonUniformConvolver> conv, incoming;
  std::atomic<evasion::NonUniformConvolver*> pending{nullptr},retired{nullptr};
  int transition=0,warmup=0,fadeSamples=2400;size_t stagger=0;
  ~Path(){delete pending.exchange(nullptr);delete retired.exchange(nullptr);}
  void clearQueues(){delete pending.exchange(nullptr);delete retired.exchange(nullptr);incoming.reset();transition=warmup=0;}
  std::vector<std::array<float,2>> delay;
  size_t pos=0;
  float delaySmooth=0;
  std::array<float,2> lp{};
  void prepare(double sr,int id);
  std::array<float,2> run(float l,float r,float delaySamples,float damping,float width,float gain,float pan,float mute,float smooth,bool allowAdopt);
  bool transitioning()const noexcept{return incoming!=nullptr;}
 };
 std::array<Path,2> engines;
 std::array<std::array<float,2>,256> dry{};
 std::array<std::array<evasion::Stereo,128>,2> align{};
 size_t alignCursor=0;
 std::array<std::array<evasion::Biquad,4>,2> eq{};
 evasion::Stereo crossover{};
 evasion::PhaseBlend phaseBlend;
 evasion::Gate gateControl;
 int routeMode=0,requestedRoute=0;
 float routeGain=1;
 Analyzer analyzer;
 evasion::CreativeSpace creative;
 size_t cursor=0;
 double rate=48000;
 float smooth=.001f, envelope=0, gateGain=1;
 std::array<float,2> low{};
 std::array<float,count> smoothed{};
 std::array<std::atomic<float>*,count> values{};
 std::array<juce::RangedAudioParameter*,count> parameters{};
 bool ready=false;
 mutable std::mutex irMutex;
 std::array<juce::String,2> irPaths;
 std::array<std::atomic<unsigned>,2> irRevision{};
 std::array<IRView,2> irViews;
 juce::StringArray irLibrary;
 std::atomic<bool> stopWorker{true};
 std::thread irWorker;
 void stopIRWorker();
 void runIRWorker();
 evasion::IREdit editFor(int) const;
 IRSource sourceFor(int,const juce::String&,double) const;
 std::atomic<double> tail{9.1};
 std::atomic<int> factoryProgram{-1};
 juce::StringArray favouriteKeys;
 struct Audition {std::vector<std::array<float,2>> samples;};
 std::atomic<Audition*> auditionPending{nullptr},auditionRetired{nullptr};
 std::unique_ptr<Audition> auditionActive;
 size_t auditionPos=0;
 std::atomic<int> auditionRequest{-1};
 juce::String exportPath;
 int exportEngine=-1;
 void processLibraryJobs();
 void process(juce::AudioBuffer<float>&,juce::MidiBuffer&,bool);
 static juce::AudioProcessorValueTreeState::ParameterLayout layout();
public:
 juce::AudioProcessorValueTreeState state;
 evasion::MidiLearn<count> midi;
 std::atomic<float> outputL{0},outputR{0};
 std::atomic<bool> externalAvailable{false};
 std::atomic<float> visualLfo{0};
 std::atomic<double> visualSampleRate{48000};
 std::atomic<double> hostBpm{120};
 std::atomic<bool> tempoAvailable{false};
 AnalysisView analysisView()const{return analyzer.snapshot();}
 std::atomic<bool> reduced{false},lighter{false},english{false};
 void setLanguage(bool useEnglish);
 juce::ValueTree savedPreset;
 Processor();
 ~Processor() override;
 void requestIR(int,const juce::String&);
 bool importPresetData(const juce::MemoryBlock&);
 void selectSpace(int,int);
 void applyFactoryPreset(int);
 int selectedFactory()const noexcept{return factoryProgram.load();}
 bool isFavourite(const juce::String&)const;
 void toggleFavourite(const juce::String&);
 void requestAudition(int e){auditionRequest.store(e);}
 void requestIRExport(int,const juce::String&);
 void clearAudition();
 IRView irView(int) const;
 juce::StringArray library() const;
 juce::String irPath(int) const;
 const juce::String getName()const override{return "Evasion ConvoVerb";}
 bool acceptsMidi()const override{return true;}
 bool producesMidi()const override{return false;}
 bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return values[73]->load()>.5f?3600.0:std::max(tail.load(),(values[74]->load()>0||values[77]->load()>0)?double(values[75]->load())+10.0:9.1);}
 int getNumPrograms()override{return 1;}
 int getCurrentProgram()override{return 0;}
 void setCurrentProgram(int)override{}
 const juce::String getProgramName(int)override{return "Init";}
 void changeProgramName(int,const juce::String&)override{}
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override;
 bool isBusesLayoutSupported(const BusesLayout&)const override;
 void prepareToPlay(double,int)override;
 void releaseResources()override;
 void processBlock(juce::AudioBuffer<float>& b,juce::MidiBuffer& m)override{process(b,m,false);}
 void processBlockBypassed(juce::AudioBuffer<float>& b,juce::MidiBuffer& m)override{process(b,m,true);}
 juce::AudioProcessorParameter* getBypassParameter()const override{return parameters[17];}
 void getStateInformation(juce::MemoryBlock&)override;
 void setStateInformation(const void*,int)override;
 void resetParameters();
 float value(const juce::String& id)const {auto i=indexOf(id);return i>=0?values[size_t(i)]->load():0;}
};
}
