#include "Convolution.hpp"
#include "MidiLearn.hpp"
#include "IRTransform.hpp"
#include "FactoryLibrary.hpp"
#include "AdvancedDSP.hpp"
#include <set>
#include <string>
#include <chrono>
#include <cassert>
#include <iostream>
#include <random>
using namespace evasion;
int main(){
    IR ir; std::mt19937 gen(123);std::uniform_real_distribution<float> rnd(-0.2f,0.2f);
    for(auto& p:ir){p.resize(177);for(auto& v:p)v=rnd(gen);}
    std::array<std::vector<float>,2> input;for(auto& p:input){p.resize(230);for(auto& v:p)v=rnd(gen);}
    float maxError=0;
    for(size_t B:{16,32,128}){TrueStereoConvolver c;c.prepare(ir,B);for(size_t n=0;n<600;++n){auto y=c.process(n<230?input[0][n]:0,n<230?input[1][n]:0);for(size_t o=0;o<2;++o){float ref=0;if(n>=B){for(size_t j=0;j<177 && j<=n-B;++j){size_t k=n-B-j;if(k<230)ref+=input[0][k]*ir[o][j]+input[1][k]*ir[2+o][j];}}maxError=std::max(maxError,std::abs(y[o]-ref));assert(std::abs(y[o]-ref)<1e-4f);}}}
    std::cout<<"PASS: true stereo FFT vs direct convolution; maximum error "<<maxError<<"\n";
    IR a,b;a[0]={1};a[3]={1};b[0]={0.5};b[3]={0.5};DualConvolver d;d.prepare(a,b,32,48000);for(int i=0;i<20000;++i)d.process(0,0,1,1);for(int i=0;i<=32;++i){auto y=d.process(i==0?1:0,0,1,1);assert(std::abs(y[0]-(i==32?0.5f:0))<1e-4f);}for(int i=0;i<20000;++i)d.process(0,0,1,0);for(int i=0;i<=32;++i){auto y=d.process(i==0?1:0,0,1,0);assert(std::abs(y[0]-(i==32?1.f:0))<1e-4f);}
    std::cout<<"PASS: dual engine morph and dry/wet latency alignment\n";
    MidiLearn<16> m;m.arm(2);std::array<float,16> vals{};auto apply=[&](size_t i,float v)noexcept{vals[i]=v;};m.onCC(3,74,127,apply);assert(vals[2]==1);assert(m.map(3,3,74,.2f,.8f,true));m.onCC(3,74,0,apply);assert(vals[2]==0&&std::abs(vals[3]-.8f)<.0001f);m.onCC(2,74,127,apply);assert(vals[2]==0);auto s=m.snapshot();m.clear(2);m.onCC(3,74,127,apply);assert(vals[2]==0);assert(m.restore(s));m.onCC(3,74,127,apply);assert(vals[2]==1&&std::abs(vals[3]-.2f)<.0001f);assert(!m.map(2,0,74));s[0]=1ull<<50;assert(!m.restore(s));
    std::cout<<"PASS: MIDI Learn, shared CC, channel, range, inversion, clear, restore and invalid state\n";
    IR impulse;impulse[0]={1,0,0,0};impulse[3]={0,0,.5f,0};
    IREdit edit;edit.fadeOut=0;auto clean=transformIR(impulse,48000,48000,edit);assert(clean[0]==impulse[0]&&clean[3]==impulse[3]);
    edit.reverse=true;auto rev=transformIR(impulse,48000,48000,edit);assert(rev[0][3]==1&&rev[3][1]==.5f);
    edit.reverse=false;edit.size=200;auto stretched=transformIR(impulse,48000,48000,edit);assert(stretched[0].size()==8);
    edit.size=100;edit.start=50;auto trimmed=transformIR(impulse,48000,48000,edit);assert(trimmed[0].size()==2&&trimmed[3][0]==.5f);
    edit.normalize=true;auto norm=transformIR(impulse,48000,48000,edit);assert(std::abs(norm[3][0]-.99f)<1e-5f);
    edit=IREdit{};edit.fadeOut=0;auto converted=transformIR(impulse,48000,96000,edit);assert(converted[0].size()==8);
    std::cout<<"PASS: IR transform identity, reverse, size, trim, normalize, resample\n";
    std::set<std::string> spaceNames,presetNames;std::set<std::array<float,10>> settings;std::array<int,10> categories{};
    for(size_t i=0;i<spaceCount;++i){assert(spaceNames.insert(spaces[i].name).second);auto ir=factoryIR(i,8000);double energy=0;for(auto& p:ir)for(float v:p){assert(std::isfinite(v));energy+=double(v)*v;}assert(std::abs(energy-.85*.85)<1e-5);}
    for(size_t i=0;i<presetCount;++i){const auto& p=presets[i];assert(presetNames.insert(p.name).second);assert(p.a>=0&&p.a<int(spaceCount)&&p.b>=0&&p.b<int(spaceCount));++categories[size_t(p.family)];assert(settings.insert({float(p.a),float(p.b),p.pre,p.mix,p.morph,p.damp,p.lowcut,p.width,p.duck,p.decay}).second);auto a=factoryIR(size_t(p.a),8000),b=factoryIR(size_t(p.b),8000);IREdit e;e.decay=p.decay;e.fadeOut=10;auto a2=transformIR(a,8000,8000,e),b2=transformIR(b,8000,8000,e);DualConvolver d;d.prepare(a2,b2,128,8000);double energy=0;for(int n=0;n<2048;++n){auto y=d.process(n==0?.25f:0,n==0?.25f:0,p.morph*.01f,p.mix*.01f);assert(std::isfinite(y[0])&&std::isfinite(y[1]));if(n>128)energy+=double(y[0])*y[0]+double(y[1])*y[1];}assert(energy>1e-12);std::cout<<"PASS preset "<<i+1<<" "<<p.name<<" wet-tail energy "<<energy<<"\n";}
    const std::array<int,10> expected{15,10,10,10,10,10,10,10,10,5};assert(categories==expected);
    auto longIR=factoryIR(45,48000);TrueStereoConvolver old,optimized;old.prepare(longIR,128,false);optimized.prepare(longIR,128,true);assert(optimized.spectralBytes()<old.spectralBytes());
    std::vector<float> samples(8192);for(auto& x:samples)x=rnd(gen);
    auto measure=[&](TrueStereoConvolver& engine,std::vector<std::array<float,2>>& out){auto start=std::chrono::steady_clock::now();for(float v:samples)out.push_back(engine.process(v,v*.5f));return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();};
    std::vector<std::array<float,2>> before,after;before.reserve(samples.size());after.reserve(samples.size());auto m1=measure(old,before),m2=measure(optimized,after);float err=0;for(size_t i=0;i<before.size();++i)for(size_t c=0;c<2;++c)err=std::max(err,std::abs(before[i][c]-after[i][c]));assert(err<1e-4f);
    std::cout<<"FFT benchmark full-spectrum ms="<<m1<<" half-spectrum ms="<<m2<<" full bytes="<<old.spectralBytes()<<" half bytes="<<optimized.spectralBytes()<<" max delta="<<err<<"\n";
    for(auto route:{Route::parallel,Route::serial,Route::stereo,Route::midSide,Route::frequency}){
     Stereo x{.3f,-.2f},lo{.1f,-.05f};auto input=routeInput(route,x,lo);
     if(route==Route::midSide||route==Route::stereo||route==Route::frequency){auto result=routeOutput(route,input.a,input.b);assert(std::abs(result[0]-x[0])<1e-6f&&std::abs(result[1]-x[1])<1e-6f);}
    }
    for(auto kind:{Biquad::bell,Biquad::lowShelf,Biquad::highShelf}){Biquad filter;filter.set(Biquad::make(kind,48000,1000,0));for(int n=0;n<1000;++n){Stereo x{rnd(gen),rnd(gen)};auto y=filter.run(x,.01f);assert(std::abs(x[0]-y[0])<1e-6f&&std::abs(x[1]-y[1])<1e-6f);}}
    Biquad boost;boost.set(Biquad::make(Biquad::bell,48000,1000,6));double inEnergy=0,outEnergy=0;for(int n=0;n<48000;++n){float x=std::sin(6.283185307179586*1000*n/48000);auto y=boost.run({x,x},.01f);if(n>24000){inEnergy+=x*x;outEnergy+=y[0]*y[0];}}assert(std::abs(10*std::log10(outEnergy/inEnergy)-6)<.1);
    Gate gate;gate.run(1,.5f,5,1,1);for(int n=0;n<4;++n)assert(gate.run(0,.5f,5,1,1)==1);assert(gate.run(0,.5f,5,1,1)==0);
    PhaseBlend phase;for(int n=0;n<1000;++n){auto y=phase.run({1,1},{-1,-1},.5f,1,.01f);assert(std::isfinite(y[0]));}
    std::cout<<"PASS: split reconstruction, EQ unity and boost, gate hold, bounded phase correction\n";
}
