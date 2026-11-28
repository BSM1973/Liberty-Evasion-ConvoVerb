#pragma once
#include "Convolution.hpp"
#include "AdvancedDSP.hpp"
#include <atomic>
#include <mutex>
namespace ec {
struct AnalysisView {std::array<float,256> spectrum{},spectrumRight{};std::array<evasion::Stereo,512> field{};float correlation=0;double sampleRate=48000;};
class Analyzer {
 static constexpr unsigned capacity=32768,N=4096;
 std::array<evasion::Stereo,capacity> buffer{};
 std::atomic<unsigned> write{0},read{0};
 mutable std::mutex mutex;
 AnalysisView view;
 double rate=48000;
public:
 void reset(double sr){rate=sr;write.store(0);read.store(0);std::lock_guard<std::mutex> lock(mutex);view={};view.spectrum.fill(-90);view.spectrumRight.fill(-90);view.sampleRate=sr;}
 void push(float l,float r)noexcept{auto w=write.load(std::memory_order_relaxed),next=(w+1)%capacity;if(next==read.load(std::memory_order_acquire))return;buffer[w]={l,r};write.store(next,std::memory_order_release);}
 void update(){auto r=read.load(std::memory_order_relaxed),w=write.load(std::memory_order_acquire);unsigned available=(w+capacity-r)%capacity;if(available<N)return;
  r=(w+capacity-N)%capacity;std::vector<evasion::Complex> fftData(N),fftRight(N);AnalysisView next;next.sampleRate=rate;double ll=0,rr=0,lr=0;constexpr double pi=3.141592653589793;
  for(unsigned i=0;i<N;++i){auto x=buffer[(r+i)%capacity];ll+=double(x[0])*x[0];rr+=double(x[1])*x[1];lr+=double(x[0])*x[1];float window=float(.5-.5*std::cos(2*pi*i/(N-1)));fftData[i]=x[0]*window;fftRight[i]=x[1]*window;if(i%8==0)next.field[i/8]=x;}
  read.store(w,std::memory_order_release);evasion::fft(fftData,false);evasion::fft(fftRight,false);next.correlation=float(lr/std::sqrt(std::max(1e-20,ll*rr)));
  for(size_t i=0;i<256;++i){double lo=20*std::pow(rate*.5/20,double(i)/256),hi=20*std::pow(rate*.5/20,double(i+1)/256);size_t a=std::clamp(size_t(lo*N/rate),size_t(1),size_t(N/2)),b=std::clamp(size_t(std::ceil(hi*N/rate)),a,size_t(N/2));float peak=0,peakR=0;for(size_t k=a;k<=b;++k){peak=std::max(peak,std::abs(fftData[k])*4/N);peakR=std::max(peakR,std::abs(fftRight[k])*4/N);}next.spectrum[i]=std::clamp(20*std::log10(std::max(peak,1e-6f)),-90.f,6.f);next.spectrumRight[i]=std::clamp(20*std::log10(std::max(peakR,1e-6f)),-90.f,6.f);}
  std::lock_guard<std::mutex> lock(mutex);view=next;
 }
 AnalysisView snapshot()const{std::lock_guard<std::mutex> lock(mutex);return view;}
};
}
