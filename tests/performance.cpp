#include "NonUniform.hpp"
#include "FactoryLibrary.hpp"
#include "CreativeDSP.hpp"
#include "MidiLearn.hpp"
#include <cassert>
#include <chrono>
#include <iostream>
#include <random>
#include <iomanip>
#include <string>
using namespace evasion;
using Clock=std::chrono::steady_clock;
static double ms(Clock::time_point a,Clock::time_point b){return std::chrono::duration<double,std::milli>(b-a).count();}
int main(int argc,char** argv){
 std::mt19937 gen(881);std::uniform_real_distribution<float> rnd(-.2f,.2f);
 std::cout<<"SIMD backend "<<macName(chooseMac())<<"\n";
 std::vector<Complex> h(259),x(259),ref(259),out(259);
 for(size_t i=0;i<h.size();++i){h[i]={rnd(gen),rnd(gen)};x[i]={rnd(gen),rnd(gen)};ref[i]=out[i]={rnd(gen),rnd(gen)};}
 scalarMac(ref.data(),h.data(),x.data(),h.size());chooseMac()(out.data(),h.data(),x.data(),h.size());
 for(size_t i=0;i<h.size();++i)assert(std::abs(out[i]-ref[i])<1e-6f);
 #if defined(__x86_64__) || defined(_M_X64)
 out.assign(h.size(),{});ref=out;scalarMac(ref.data(),h.data(),x.data(),h.size());sseMac(out.data(),h.data(),x.data(),h.size());for(size_t i=0;i<h.size();++i)assert(std::abs(out[i]-ref[i])<1e-6f);
 #endif
 // Dense IR crossing both partition boundaries, including unequal channel lengths.
 IR dense;for(size_t p=0;p<4;++p){dense[p].resize(12345-p*153);for(auto& v:dense[p])v=rnd(gen)*.01f;}
 TrueStereoConvolver baseline;baseline.prepare(dense,128,true,false);
 NonUniformConvolver scalar,simd;scalar.prepare(dense,128,false);simd.prepare(dense,128,true,32);
 double energy=0,error=0;float maxErr=0;std::array<float,2> input{};
 for(int i=0;i<24576;++i){input=i<8192?Stereo{rnd(gen),rnd(gen)}:Stereo{};auto a=baseline.process(input[0],input[1]),b=scalar.process(input[0],input[1]),c=simd.process(input[0],input[1]);for(int ch=0;ch<2;++ch){assert(std::isfinite(c[ch]));maxErr=std::max({maxErr,std::abs(a[ch]-b[ch]),std::abs(a[ch]-c[ch])});energy+=double(a[ch])*a[ch];error+=double(a[ch]-c[ch])*(a[ch]-c[ch]);}}
 assert(maxErr<.0005f&&error/std::max(energy,1e-15)<1e-7);
 std::cout<<"Nonuniform equivalence max delta="<<maxErr<<" relative error energy="<<error/energy<<"\n";
 // Real factory long IR: same input, same 128-sample convolution latency.
 auto ir=factoryIR(45,48000);TrueStereoConvolver old;NonUniformConvolver opt;
 old.prepare(ir,128,true,false);opt.prepare(ir,128,true);
 std::vector<Stereo> signal(48000);for(auto& v:signal)v={rnd(gen),rnd(gen)};
 auto measure=[&](auto& kernel){double sum=0,worst=0;auto start=Clock::now();for(size_t b=0;b<signal.size();b+=128){auto begin=Clock::now();for(size_t i=b;i<std::min(b+128,signal.size());++i){auto y=kernel.process(signal[i][0],signal[i][1]);sum+=y[0]*y[0]+y[1]*y[1];}worst=std::max(worst,ms(begin,Clock::now()));}return std::array<double,3>{ms(start,Clock::now()),worst,sum};};
 auto before=measure(old),after=measure(opt);
 assert(std::abs(before[2]-after[2])/std::max(before[2],1e-10)<.001);
 std::cout<<"BENCH 48k / 128 / one second: scalar uniform ms="<<before[0]<<" nonuniform SIMD ms="<<after[0]<<" worst callback ms="<<before[1]<<" -> "<<after[1]<<" spectral bytes="<<old.spectralBytes()<<" -> "<<opt.spectralBytes()<<"\n";
 for(double sr:{44100.,48000.,88200.,96000.,176400.,192000.}){
  IR impulse;for(size_t p=0;p<4;++p){impulse[p].resize(10241);impulse[p][0]=.2f;impulse[p][1024]=.1f;impulse[p][8192]=.05f;}
  for(size_t block:{32,64,128,256,512,1024,2048}){NonUniformConvolver engine;engine.prepare(impulse,128,true,32);double energy=0;for(size_t b=0;b<12288;b+=block)for(size_t n=b;n<std::min(b+block,size_t(12288));++n){auto v=engine.process(n==0?.5f:0,n==0?.25f:0);assert(std::isfinite(v[0]));if(n==128)assert(std::abs(v[0]-.15f)<1e-5f);if(n==1152)assert(std::abs(v[0]-.075f)<1e-5f);if(n==8320)assert(std::abs(v[0]-.0375f)<1e-5f);energy+=v[0]*v[0]+v[1]*v[1];}assert(energy>0);
   CreativeSpace creative;CreativeSettings settings;settings.hybrid=.45f;settings.shimmer=.3f;settings.reverse=.2f;settings.modDepth=4;creative.prepare(sr);creative.configure(settings);for(size_t b=0;b<4096;b+=block)for(size_t i=b;i<std::min(b+block,size_t(4096));++i){auto v=creative.run({.01f,-.02f},{.01f,-.02f},.03f,settings);assert(std::isfinite(v[0])&&std::isfinite(v[1]));}
   std::cout<<"PASS matrix "<<sr<<" Hz / "<<block<<" samples\n";
  }
 }
 // Repeated render with identical initial state and sample stream.
 NonUniformConvolver one,two;one.prepare(dense);two.prepare(dense);for(auto x:signal)assert(one.process(x[0],x[1])==two.process(x[0],x[1]));
 // Validate all 70 original procedural spaces at production sample rate.
 for(size_t i=0;i<spaceCount;++i){auto ir=factoryIR(i,48000);double energy=0;size_t taps=0;for(const auto& p:ir)for(float x:p){assert(std::isfinite(x));energy+=double(x)*x;if(x!=0)++taps;}assert(std::abs(energy-.85*.85)<1e-5&&taps>0);std::cout<<"PASS 48k space "<<i+1<<" "<<spaces[i].name<<" samples="<<ir[0].size()<<" energy="<<energy<<" nonzero="<<taps<<"\n";}
 // Render every factory preset at 48 kHz through the optimized dual core.
 for(size_t i=0;i<presetCount;++i){const auto& p=presets[i];auto srcA=factoryIR(size_t(p.a),48000),srcB=factoryIR(size_t(p.b),48000);IREdit ea,eb;ea.decay=p.decay;eb.decay=p.decay*.92f;auto a=transformIR(srcA,48000,48000,ea),b=transformIR(srcB,48000,48000,eb);NonUniformConvolver aConv,bConv;aConv.prepare(a);bConv.prepare(b,128,true,32);double energy=0;float peak=0;
  for(int n=0;n<48000;++n){float x=n==0?.25f:0;auto aa=aConv.process(x,x),bb=bConv.process(x,x);for(int ch=0;ch<2;++ch){float y=(aa[ch]*(1-p.morph*.01f)+bb[ch]*p.morph*.01f)*p.mix*.01f;assert(std::isfinite(y));energy+=y*y;peak=std::max(peak,std::abs(y));}}
  assert(energy>1e-12);std::cout<<"PASS 48k preset core render "<<i+1<<" "<<p.name<<" energy="<<energy<<" peak="<<peak<<"\n";
 }
 // Sustained dual convolution + creative engine stress. 60 seconds of processed audio, not wall time.
 auto shortIr=factoryIR(0,48000);NonUniformConvolver aa,bb;aa.prepare(shortIr);bb.prepare(shortIr,128,true,32);CreativeSpace creative;CreativeSettings s;s.hybrid=.35f;s.shimmer=.25f;s.modDepth=5;s.reverse=.2f;creative.prepare(48000);creative.configure(s);
 auto start=Clock::now();double sum=0;for(int n=0;n<60*48000;++n){auto x=signal[size_t(n)%signal.size()];auto a=aa.process(x[0],x[1]),b=bb.process(x[0],x[1]);auto y=creative.run({(a[0]+b[0])*.5f,(a[1]+b[1])*.5f},x,.1f,s);assert(std::isfinite(y[0])&&std::isfinite(y[1]));sum+=y[0]*y[0]+y[1]*y[1];}assert(sum>0);std::cout<<"PASS 60-second DSP stress; elapsed ms="<<ms(start,Clock::now())<<"\n";
}
