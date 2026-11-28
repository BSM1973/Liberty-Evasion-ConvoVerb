#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstddef>
#include <stdexcept>
#include <vector>
#include "SpectralSIMD.hpp"
namespace evasion {
using Complex = std::complex<float>;
using IR = std::array<std::vector<float>,4>; // LL, LR (L input -> R output), RL, RR
inline void fft(std::vector<Complex>& a, bool inverse) noexcept {
    const auto n=a.size();
    for(size_t i=1,j=0;i<n;++i){size_t b=n>>1;for(;j&b;b>>=1)j^=b;j^=b;if(i<j)std::swap(a[i],a[j]);}
    for(size_t len=2;len<=n;len*=2){const float angle=(inverse?1.f:-1.f)*6.2831853071795864769f/float(len);const Complex root(std::cos(angle),std::sin(angle));for(size_t i=0;i<n;i+=len){Complex w(1,0);for(size_t j=0;j<len/2;++j){auto u=a[i+j],v=a[i+j+len/2]*w;a[i+j]=u+v;a[i+j+len/2]=u-v;w*=root;}}}
    if(inverse)for(auto& v:a)v/=float(n);
}
// Uniform partitioned overlap-add convolution. Fixed B-sample latency.
// prepare() must be called OFF the audio thread and never concurrently with process().
class TrueStereoConvolver {
    size_t b_=0,n_=0,p_=0,head_=0,pos_=0,bins_=0;
    bool half_=true;
    SpectralMac mac_=scalarMac;
    std::array<std::vector<size_t>,2> active_;
    std::vector<Complex> forward_;
    using Bank=std::vector<std::vector<Complex>>;
    std::array<Bank,4> h_;
    std::array<std::vector<unsigned char>,4> nonzero_;
    std::array<Bank,2> x_;
    std::array<std::vector<Complex>,2> work_;
    std::array<std::vector<float>,2> in_,out_,overlap_;
    void block() noexcept {
        for(size_t c=0;c<2;++c){auto& f=x_[c][head_];std::fill(forward_.begin(),forward_.end(),Complex{});for(size_t i=0;i<b_;++i)forward_[i]=in_[c][i];fft(forward_,false);std::copy_n(forward_.begin(),bins_,f.begin());}
        for(size_t o=0;o<2;++o){auto& y=work_[o];std::fill(y.begin(),y.end(),Complex{});
            for(size_t p:active_[o]){auto k=(head_+p_-p)%p_;const bool left=nonzero_[o][p]!=0,right=nonzero_[2+o][p]!=0;
            if(left)mac_(y.data(),h_[o][p].data(),x_[0][k].data(),bins_);if(right)mac_(y.data(),h_[2+o][p].data(),x_[1][k].data(),bins_);}
            if(half_){y[0]=Complex(y[0].real(),0);y[b_]=Complex(y[b_].real(),0);for(size_t k=1;k<b_;++k)y[n_-k]=std::conj(y[k]);}fft(y,true);for(size_t i=0;i<b_;++i){out_[o][i]=y[i].real()+overlap_[o][i];overlap_[o][i]=y[i+b_].real();}}
        head_=(head_+1)%p_;
    }
public:
    void prepare(const IR& ir,size_t partition=128,bool halfSpectrum=true,bool simd=true){
        mac_=chooseMac(simd);
        if(partition<2 || partition>4096 || (partition&(partition-1)))throw std::invalid_argument("partition must be power of two, 2..4096");
        size_t length=0;for(auto& path:ir){length=std::max(length,path.size());for(float v:path)if(!std::isfinite(v))throw std::invalid_argument("non-finite IR");}
        if(!length)throw std::invalid_argument("empty IR");b_=partition;n_=2*b_;p_=(length+b_-1)/b_;head_=pos_=0;half_=halfSpectrum;bins_=half_?b_+1:n_;forward_.assign(n_,{});
        for(size_t c=0;c<4;++c){h_[c].assign(p_,{});nonzero_[c].assign(p_,0);for(size_t p=0;p<p_;++p){auto& f=h_[c][p];std::fill(forward_.begin(),forward_.end(),Complex{});for(size_t i=0;i<b_ && p*b_+i<ir[c].size();++i){float v=ir[c][p*b_+i];forward_[i]=v;if(v!=0)nonzero_[c][p]=1;}if(nonzero_[c][p]){fft(forward_,false);f.assign(forward_.begin(),forward_.begin()+bins_);}}}
        for(size_t c=0;c<2;++c){active_[c].clear();for(size_t p=0;p<p_;++p)if(nonzero_[c][p]||nonzero_[2+c][p])active_[c].push_back(p);x_[c].assign(p_,std::vector<Complex>(bins_));work_[c].assign(n_,{});in_[c].assign(b_,0);out_[c].assign(b_,0);overlap_[c].assign(b_,0);}
    }
    size_t latency() const noexcept{return b_;}
    size_t spectralBytes()const noexcept{size_t count=2*p_*bins_;for(auto& path:h_)for(auto& partition:path)count+=partition.size();return count*sizeof(Complex);}
    std::array<float,2> process(float l,float r) noexcept {
        if(!b_)return {0,0};auto y=std::array<float,2>{out_[0][pos_],out_[1][pos_]};in_[0][pos_]=l;in_[1][pos_]=r;if(++pos_==b_){block();pos_=0;}return y;
    }
};
// Parallel A/B with linear smoothed morph and latency-matched dry path.
class DualConvolver {
    TrueStereoConvolver a_,b_;
    std::vector<std::array<float,2>> dry_;
    size_t cursor_=0;float morph_=0,mix_=1,coeff_=1;
public:
    void prepare(const IR& a,const IR& b,size_t partition,double sampleRate){
        if(!std::isfinite(sampleRate)||sampleRate<=0)throw std::invalid_argument("invalid sample rate");
        a_.prepare(a,partition);b_.prepare(b,partition);dry_.assign(partition,{0,0});cursor_=0;morph_=0;mix_=1;coeff_=float(1-std::exp(-1/(0.02*sampleRate)));
    }
    size_t latency() const noexcept{return dry_.size();}
    std::array<float,2> process(float l,float r,float targetMorph,float targetMix) noexcept {
        if(dry_.empty())return {l,r};auto d=dry_[cursor_];dry_[cursor_]={l,r};cursor_=(cursor_+1)%dry_.size();
        if(std::isfinite(targetMorph))morph_+=coeff_*(std::clamp(targetMorph,0.f,1.f)-morph_);
        if(std::isfinite(targetMix))mix_+=coeff_*(std::clamp(targetMix,0.f,1.f)-mix_);
        auto a=a_.process(l,r),b=b_.process(l,r);std::array<float,2> y{};for(size_t i=0;i<2;++i)y[i]=(1-mix_)*d[i]+mix_*((1-morph_)*a[i]+morph_*b[i]);return y;
    }
};
}
