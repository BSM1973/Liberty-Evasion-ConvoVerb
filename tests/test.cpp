#include "Convolution.hpp"
#include "MidiLearn.hpp"
#include "IRTransform.hpp"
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
}
