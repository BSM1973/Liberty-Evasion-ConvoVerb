#pragma once
#include "Convolution.hpp"
#include <memory>
namespace evasion {
// Three-stage frequency-domain convolution. Each stage adds a delay equal to
// its IR offset + base latency - its own FFT block latency.
class NonUniformConvolver{
 struct Stage{TrueStereoConvolver kernel;std::vector<std::array<float,2>> delay;size_t cursor=0;
  std::array<float,2> process(float l,float r)noexcept{auto y=kernel.process(l,r);if(delay.empty())return y;auto z=delay[cursor];delay[cursor]=y;if(++cursor==delay.size())cursor=0;return z;}
 };
 std::vector<std::unique_ptr<Stage>> stages;
 size_t base=128;
public:
 void prepare(const IR& ir,size_t partition=128,bool simd=true,size_t stagger=0){
  if(partition!=128)throw std::invalid_argument("Nonuniform engine requires 128-sample head");
  size_t n=0;for(auto& p:ir)n=std::max(n,p.size());if(!n)throw std::invalid_argument("Empty impulse");
  stages.clear();base=partition;
  constexpr size_t offsets[]={0,1024,8192},blocks[]={128,1024,4096};
  for(size_t j=0;j<3&&offsets[j]<n;++j){size_t first=offsets[j],last=j==2?n:std::min(n,offsets[j+1]);IR segment;
   for(size_t ch=0;ch<4;++ch){auto& p=ir[ch];if(first<p.size())segment[ch].assign(p.begin()+first,p.begin()+std::min(last,p.size()));}
   auto stage=std::make_unique<Stage>();stage->kernel.prepare(segment,blocks[j],true,simd);stage->delay.assign(first+base-blocks[j],{0,0});size_t prime=(stagger+(j==1?64:j==2?96:0))%blocks[j];for(size_t i=0;i<prime;++i)stage->kernel.process(0,0);stages.push_back(std::move(stage));
  }
 }
 size_t latency()const noexcept{return base;}
 size_t spectralBytes()const noexcept{size_t n=0;for(auto& s:stages)n+=s->kernel.spectralBytes();return n;}
 std::array<float,2> process(float l,float r)noexcept{std::array<float,2> y{};for(auto& s:stages){auto z=s->process(l,r);y[0]+=z[0];y[1]+=z[1];}return y;}
};
}
