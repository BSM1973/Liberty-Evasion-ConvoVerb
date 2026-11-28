#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace evasion {
using Stereo=std::array<float,2>;
enum class Route {parallel,serial,stereo,midSide,frequency};
inline Stereo add(Stereo a,Stereo b){return {a[0]+b[0],a[1]+b[1]};}
struct Inputs{Stereo a,b;};
inline Inputs routeInput(Route mode,Stereo x,Stereo low){
 switch(mode){
 case Route::stereo:return {{x[0],0},{0,x[1]}};
 case Route::midSide:{float m=(x[0]+x[1])*.5f,s=(x[0]-x[1])*.5f;return {{m,m},{s,-s}};}
 case Route::frequency:return {low,{x[0]-low[0],x[1]-low[1]}};
 default:return {x,x};
 }
}
inline Stereo routeOutput(Route mode,Stereo a,Stereo b){
 if(mode==Route::stereo)return {a[0],b[1]};
 if(mode==Route::midSide){float m=(a[0]+a[1])*.5f,s=(b[0]-b[1])*.5f;return {m+s,m-s};}
 return add(a,b);
}
struct Biquad {
 struct Coeff {float b0=1,b1=0,b2=0,a1=0,a2=0;};
 Coeff c,target;std::array<float,2> z1{},z2{};
 enum Type{bell,lowShelf,highShelf};
 static Coeff make(Type kind,double sr,float hz,float gain,float q=0.707f){
  constexpr double pi=3.141592653589793;double w=2*pi*std::clamp(double(hz),10.,sr*.45)/sr,cs=std::cos(w),sn=std::sin(w),A=std::pow(10.,gain/40.),alpha=sn/(2*std::max(.1f,q)),a0,b0,b1,b2,a1,a2;
  if(kind==bell){b0=1+alpha*A;b1=-2*cs;b2=1-alpha*A;a0=1+alpha/A;a1=-2*cs;a2=1-alpha/A;}
  else{double beta=std::sqrt(2*A)*sn;if(kind==lowShelf){b0=A*((A+1)-(A-1)*cs+beta);b1=2*A*((A-1)-(A+1)*cs);b2=A*((A+1)-(A-1)*cs-beta);a0=(A+1)+(A-1)*cs+beta;a1=-2*((A-1)+(A+1)*cs);a2=(A+1)+(A-1)*cs-beta;}
   else{b0=A*((A+1)+(A-1)*cs+beta);b1=-2*A*((A-1)+(A+1)*cs);b2=A*((A+1)+(A-1)*cs-beta);a0=(A+1)-(A-1)*cs+beta;a1=2*((A-1)-(A+1)*cs);a2=(A+1)-(A-1)*cs-beta;}}
  return {float(b0/a0),float(b1/a0),float(b2/a0),float(a1/a0),float(a2/a0)};
 }
 void set(Coeff x){target=x;}
 Stereo run(Stereo x,float smooth){c.b0+=smooth*(target.b0-c.b0);c.b1+=smooth*(target.b1-c.b1);c.b2+=smooth*(target.b2-c.b2);c.a1+=smooth*(target.a1-c.a1);c.a2+=smooth*(target.a2-c.a2);
  for(size_t i=0;i<2;++i){float y=c.b0*x[i]+z1[i];z1[i]=c.b1*x[i]-c.a1*y+z2[i];z2[i]=c.b2*x[i]-c.a2*y;x[i]=y;}return x;}
};
struct PhaseBlend{
 float aa=0,bb=0,ab=0;
 Stereo run(Stereo a,Stereo b,float m,float enable,float smoothing){
  aa+=smoothing*(a[0]*a[0]+a[1]*a[1]-aa);bb+=smoothing*(b[0]*b[0]+b[1]*b[1]-bb);ab+=smoothing*(a[0]*b[0]+a[1]*b[1]-ab);
  float x=1-m,y=m,base=x*x*aa+y*y*bb,actual=base+2*x*y*ab;float correction=1;
  if(base>1e-10f)correction=std::clamp(std::sqrt(base/std::max(actual,base*.25f)),.7071f,1.4142f);
  correction=1+enable*(correction-1);return {(x*a[0]+y*b[0])*correction,(x*a[1]+y*b[1])*correction};
 }
};
struct Gate {
 float gain=1;int remaining=0;
 float run(float detector,float threshold,int hold,float attack,float release){
  if(detector>=threshold)remaining=hold;else if(remaining>0)--remaining;
  float target=(detector>=threshold||remaining>0)?1.f:0.f;gain+=(target>gain?attack:release)*(target-gain);return gain;
 }
};
}
