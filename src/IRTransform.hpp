#pragma once
#include "Convolution.hpp"
#include <limits>
namespace evasion {
struct IREdit {float size=100,decay=100,start=0,end=100,fadeIn=0,fadeOut=10,earlyLate=0;bool reverse=false,normalize=false;};
inline IR transformIR(const IR& input,double sourceRate,double targetRate,const IREdit& e){
 if(!std::isfinite(sourceRate)||!std::isfinite(targetRate)||sourceRate<8000||sourceRate>384000||targetRate<8000||targetRate>192000)throw std::invalid_argument("Unsupported sample rate");
 size_t length=0;for(auto& path:input)length=std::max(length,path.size());
 if(!length)throw std::invalid_argument("Empty impulse");
 const size_t first=std::min(length-1,size_t(length*std::clamp(e.start,0.f,95.f)*.01));
 const size_t last=std::clamp(size_t(std::ceil(length*std::clamp(e.end,5.f,100.f)*.01)),first+1,length);
 const size_t span=last-first;
 const double scale=targetRate/sourceRate*std::clamp(e.size,25.f,200.f)*.01;
 const size_t n=std::max(size_t(1),size_t(std::ceil(span*scale)));
 if(n>size_t(targetRate*4))throw std::invalid_argument("Edited IR exceeds 4 seconds; trim or reduce SIZE");
 IR result;float peak=0;
 const double cutoff=std::min(1.0,scale);
 constexpr double pi=3.14159265358979323846;
 for(size_t p=0;p<4;++p){auto& dst=result[p];dst.resize(n);const auto& src=input[p];
  for(size_t i=0;i<n;++i){
   double x=std::min(double(span-1),double(i)/scale);if(e.reverse)x=span-1-x;
   const long center=long(std::floor(x));double sum=0;
   if(std::abs(scale-1)<1e-9){size_t k=first+size_t(std::llround(x));if(k<src.size())sum=src[k];}
   else for(long k=center-15;k<=center+16;++k){if(k<0||k>=long(span)||first+size_t(k)>=src.size())continue;double d=x-k;if(std::abs(d)>=16)continue;double a=pi*d*cutoff;double sinc=std::abs(a)<1e-12?1:std::sin(a)/a;sum+=src[first+size_t(k)]*cutoff*sinc*(.5+.5*std::cos(pi*d/16));}
   double u=n>1?double(i)/double(n-1):0;
   double fadeIn=e.fadeIn*.01,fadeOut=e.fadeOut*.01;
   double gain=std::exp(-5*u*(100.0/std::clamp(e.decay,10.f,400.f)-1.0));
   if(fadeIn>0)gain*=std::min(1.0,u/fadeIn);
   if(fadeOut>0&&n>1)gain*=std::min(1.0,(1-u)/fadeOut);
   gain*=std::pow(10.0,(e.earlyLate*.01)*(u<.2?-6.0:6.0)/20.0);
   double v=sum*gain;if(!std::isfinite(v))throw std::invalid_argument("Invalid IR samples");dst[i]=float(v);peak=std::max(peak,std::abs(dst[i]));
  }
 }
 if(e.normalize&&peak>1e-12f)for(auto& path:result)for(auto& v:path)v*=.99f/peak;
 return result;
}
}
