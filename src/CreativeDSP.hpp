#pragma once
#include "AdvancedDSP.hpp"
#include <vector>
#include <cstddef>
namespace evasion {
constexpr double creativePi=3.14159265358979323846;
inline double wrap01(double x){return x-std::floor(x);}
inline double noteBeats(int division){
 // Whole, half, quarter, eighth, sixteenth, thirty-second; straight, dotted, triplet.
 constexpr double base[]={4,2,1,.5,.25,.125};
 division=std::clamp(division,0,17);
 return base[division/3]*(division%3==1?1.5:(division%3==2?2./3.:1.));
}
inline double noteSeconds(double bpm,int division){return noteBeats(division)*60/std::clamp(bpm,20.,400.);}
inline float wave(double p,int shape){
 p=wrap01(p);switch(shape){case 1:return float(1-4*std::abs(p-.5));case 2:return float(2*p-1);case 3:return p<.5?1.f:-1.f;default:return float(std::sin(2*creativePi*p));}
}
struct StereoDelay{
 std::vector<Stereo> memory;size_t write=0;
 void prepare(size_t n){memory.assign(std::max(size_t(8),n),{});write=0;}
 void push(Stereo x){memory[write]=x;write=(write+1)%memory.size();}
 float tap(size_t c,double delay)const{
  double p=double(write)-1-std::clamp(delay,0.,double(memory.size()-3));while(p<0)p+=memory.size();
  size_t i=size_t(p),j=(i+1)%memory.size();float f=float(p-i);return memory[i][c]+f*(memory[j][c]-memory[i][c]);
 }
 Stereo tap(double delay)const{double p=double(write)-1-std::clamp(delay,0.,double(memory.size()-3));if(p<0)p+=memory.size();size_t i=size_t(p),j=(i+1)%memory.size();float f=float(p-i);return {memory[i][0]+f*(memory[j][0]-memory[i][0]),memory[i][1]+f*(memory[j][1]-memory[i][1])};}
};
struct PitchHeads{
 StereoDelay line;double phase=0,window=3840;
 void prepare(double sr){window=std::max(32.,sr*.08);line.prepare(size_t(window)+8);phase=0;}
 Stereo run(Stereo input,double ratio,bool enabled){
  line.push(input);if(!enabled)return {};
  if(std::abs(ratio-1)<1e-6)return input;
  phase=wrap01(phase+(1-ratio)/window);double second=wrap01(phase+.5);
  float a=float(.5-.5*std::cos(2*creativePi*phase)),b=1-a;auto x=line.tap(3+phase*window),y=line.tap(3+second*window);
  return {a*x[0]+b*y[0],a*x[1]+b*y[1]};
 }
};
struct ReverseHeads{
 StereoDelay line;double rate=48000,phase=0;
 void prepare(double sr){rate=sr;line.prepare(size_t(sr*2.1)+8);phase=0;}
 Stereo run(Stereo x,float ms,float curve,bool enabled){
  line.push(x);if(!enabled)return x;
  double length=std::clamp(double(ms)*.001*rate,32.,rate);phase=wrap01(phase+1/length);double q=wrap01(phase+.5);
  double wa=.5-.5*std::cos(2*creativePi*phase),wb=.5-.5*std::cos(2*creativePi*q);float a=float(curve==1.f?wa:std::pow(wa,curve)),b=float(curve==1.f?wb:std::pow(wb,curve));float norm=1/std::max(.001f,a+b);
  auto u=line.tap(3+2*phase*length),v=line.tap(3+2*q*length);return {(u[0]*a+v[0]*b)*norm,(u[1]*a+v[1]*b)*norm};
 }
};
struct FDN{
 std::array<std::vector<float>,4> delay;std::array<size_t,4> pos{};std::array<float,4> damp{},gains{};
 double rate=48000;float freezeSmooth=0;
 void prepare(double sr){rate=sr;constexpr double seconds[]={.0297,.0371,.0411,.0533};for(size_t i=0;i<4;++i)delay[i].assign(std::max(size_t(3),size_t(sr*seconds[i])+i*2+1),0);pos={};damp={};gains={};freezeSmooth=0;}
 void configure(float decay){for(size_t i=0;i<4;++i)gains[i]=float(std::pow(.001,double(delay[i].size())/(rate*std::max(.2f,decay))));}
 Stereo run(Stereo x,float freeze,float damping,float smooth){
  freezeSmooth+=smooth*(freeze-freezeSmooth);
  std::array<float,4> y{},f{};
  for(size_t i=0;i<4;++i){y[i]=delay[i][pos[i]];damp[i]+=damping*(y[i]-damp[i]);f[i]=(damp[i]+freezeSmooth*(y[i]-damp[i]))*(gains[i]+freezeSmooth*(1-gains[i]));}
  std::array<float,4> mix{(f[0]+f[1]+f[2]+f[3])*.5f,(f[0]-f[1]+f[2]-f[3])*.5f,(f[0]+f[1]-f[2]-f[3])*.5f,(f[0]-f[1]-f[2]+f[3])*.5f};
  for(size_t i=0;i<4;++i){float inject=(i%2?x[1]:x[0])*(i<2?.35f:-.35f)*(1-freezeSmooth);delay[i][pos[i]]=std::clamp(mix[i]+inject,-4.f,4.f);pos[i]=(pos[i]+1)%delay[i].size();}
  return {(y[0]+y[1]-y[2]+y[3])*.5f,(y[0]-y[1]+y[2]+y[3])*.5f};
 }
};
struct CreativeSettings{
 float freeze=0,hybrid=0,decay=3,dampHz=6500,shimmer=0,interval=12,feedback=.25f,modDepth=0,modRate=.35f,modPhase=90;
 int shape=0;
 float reverse=0,reverseMs=300,reverseCurve=1,dynamic=0,threshold=-24,attack=20,release=250;
};
class CreativeSpace {
 FDN fdn;PitchHeads pitch;ReverseHeads reverse;StereoDelay mod;
 Stereo lastTail{};double sr=48000,lfo=0;float env=0,coef=.001f,freezeMix=0,modOffsetL=0,modOffsetR=0;
 float damping=.5f,attack=.001f,release=.001f,threshold=.1f,ratio=2;
 std::array<float,6> previousConfig{};
public:
 void prepare(double rate){sr=rate;fdn.prepare(sr);pitch.prepare(sr);reverse.prepare(sr);mod.prepare(size_t(sr*.065)+8);lastTail={};previousConfig.fill(-9999);lfo=0;env=freezeMix=modOffsetL=modOffsetR=0;coef=float(1-std::exp(-1/(.02*sr)));}
 double visualPhase()const noexcept{return lfo;}
 void configure(const CreativeSettings& s){std::array<float,6> config{s.decay,s.dampHz,s.attack,s.release,s.threshold,s.interval};if(config==previousConfig)return;previousConfig=config;fdn.configure(s.decay);damping=float(1-std::exp(-2*creativePi*std::min(double(s.dampHz),sr*.45)/sr));attack=float(1-std::exp(-1/(sr*.001*std::max(1.f,s.attack))));release=float(1-std::exp(-1/(sr*.001*std::max(1.f,s.release))));threshold=std::pow(10.f,s.threshold/20);ratio=std::pow(2.f,s.interval/12);}
 Stereo run(Stereo wet,Stereo dry,float detector,const CreativeSettings& s){
  freezeMix+=coef*(s.freeze-freezeMix);
  Stereo excitation{wet[0]*(1-s.hybrid)+dry[0]*s.hybrid,wet[1]*(1-s.hybrid)+dry[1]*s.hybrid};
  Stereo pitchIn{wet[0]+lastTail[0]*std::clamp(s.feedback,0.f,.65f),wet[1]+lastTail[1]*std::clamp(s.feedback,0.f,.65f)};
  auto shifted=pitch.run(pitchIn,ratio,s.shimmer>1e-6f);
  for(size_t i=0;i<2;++i)excitation[i]+=shifted[i]*s.shimmer*.35f;
  lastTail=fdn.run(excitation,freezeMix,damping,coef);
  float blend=1-(1-s.hybrid)*(1-freezeMix);
  Stereo out{};for(size_t i=0;i<2;++i)out[i]=wet[i]*(1-blend)+lastTail[i]*blend+lastTail[i]*s.shimmer*(1-blend)*.7f;
  auto rev=reverse.run(out,s.reverseMs,s.reverseCurve,s.reverse>1e-6f);
  for(size_t i=0;i<2;++i)out[i]+=(rev[i]-out[i])*s.reverse;
  mod.push(out);lfo=wrap01(lfo+std::clamp(double(s.modRate),.005,40.)/sr);
  if(s.modDepth>1e-5f){float depth=s.modDepth*float(sr*.001);float l=depth*(1+wave(lfo,s.shape)),r=depth*(1+wave(lfo+s.modPhase/360.,s.shape));modOffsetL+=coef*(l-modOffsetL);modOffsetR+=coef*(r-modOffsetR);float blendMod=std::min(1.f,s.modDepth/.5f);out[0]+=(mod.tap(0,modOffsetL)-out[0])*blendMod;out[1]+=(mod.tap(1,modOffsetR)-out[1])*blendMod;}
  else {modOffsetL=modOffsetR=0;}
  env+=(detector>env?attack:release)*(detector-env);float activity=std::clamp(env/std::max(threshold,1e-6f),0.f,1.f);
  float gain=s.dynamic>=0?1-s.dynamic*(1-activity):1+s.dynamic*activity;
  for(auto& v:out)v*=gain;
  return out;
 }
};
}
