#pragma once
#include <complex>
#include <cstddef>
#if defined(__aarch64__) || defined(_M_ARM64)
#include <arm_neon.h>
#elif defined(__x86_64__) || defined(_M_X64)
#include <immintrin.h>
#ifdef _MSC_VER
#include <intrin.h>
#endif
#endif
namespace evasion {
using SpectralMac=void(*)(std::complex<float>*,const std::complex<float>*,const std::complex<float>*,size_t) noexcept;
inline void scalarMac(std::complex<float>* y,const std::complex<float>* h,const std::complex<float>* x,size_t n)noexcept{for(size_t i=0;i<n;++i)y[i]+=h[i]*x[i];}
#if defined(__aarch64__) || defined(_M_ARM64)
inline void neonMac(std::complex<float>* y,const std::complex<float>* h,const std::complex<float>* x,size_t n)noexcept{
 size_t i=0;for(;i+4<=n;i+=4){auto a=vld2q_f32(reinterpret_cast<const float*>(h+i)),b=vld2q_f32(reinterpret_cast<const float*>(x+i)),o=vld2q_f32(reinterpret_cast<const float*>(y+i));
 o.val[0]=vaddq_f32(o.val[0],vsubq_f32(vmulq_f32(a.val[0],b.val[0]),vmulq_f32(a.val[1],b.val[1])));o.val[1]=vaddq_f32(o.val[1],vaddq_f32(vmulq_f32(a.val[0],b.val[1]),vmulq_f32(a.val[1],b.val[0])));vst2q_f32(reinterpret_cast<float*>(y+i),o);}
 scalarMac(y+i,h+i,x+i,n-i);
}
#elif defined(__x86_64__) || defined(_M_X64)
inline void sseMac(std::complex<float>* y,const std::complex<float>* h,const std::complex<float>* x,size_t n)noexcept{
 size_t i=0;const auto sign=_mm_set_ps(1,-1,1,-1);
 for(;i+2<=n;i+=2){auto a=_mm_loadu_ps(reinterpret_cast<const float*>(h+i)),b=_mm_loadu_ps(reinterpret_cast<const float*>(x+i));
 auto ar=_mm_shuffle_ps(a,a,_MM_SHUFFLE(2,2,0,0)),ai=_mm_shuffle_ps(a,a,_MM_SHUFFLE(3,3,1,1)),sw=_mm_shuffle_ps(b,b,_MM_SHUFFLE(2,3,0,1));auto v=_mm_add_ps(_mm_mul_ps(ar,b),_mm_mul_ps(_mm_mul_ps(ai,sw),sign));
 _mm_storeu_ps(reinterpret_cast<float*>(y+i),_mm_add_ps(_mm_loadu_ps(reinterpret_cast<const float*>(y+i)),v));}
 scalarMac(y+i,h+i,x+i,n-i);
}
#if defined(EVASION_AVX2_OBJECT)
void avxMac(std::complex<float>*,const std::complex<float>*,const std::complex<float>*,size_t)noexcept;
inline bool avxAvailable()noexcept{
#ifdef _MSC_VER
 int regs[4];__cpuid(regs,0);if(regs[0]<7)return false;__cpuidex(regs,1,0);if((regs[2]&((1<<27)|(1<<28)))!=((1<<27)|(1<<28)))return false;if((_xgetbv(0)&6)!=6)return false;__cpuidex(regs,7,0);return (regs[1]&(1<<5))!=0;
#else
 return __builtin_cpu_supports("avx2");
#endif
}
#endif
#endif
inline SpectralMac chooseMac(bool optimized=true)noexcept{
 if(!optimized)return scalarMac;
#if defined(__aarch64__) || defined(_M_ARM64)
 return neonMac;
#elif defined(__x86_64__) || defined(_M_X64)
#if defined(EVASION_AVX2_OBJECT)
 if(avxAvailable())return avxMac;
#endif
 return sseMac;
#else
 return scalarMac;
#endif
}
inline const char* macName(SpectralMac f)noexcept{
#if defined(__aarch64__) || defined(_M_ARM64)
 if(f==neonMac)return "NEON";
#elif defined(__x86_64__) || defined(_M_X64)
#if defined(EVASION_AVX2_OBJECT)
 if(f==avxMac)return "AVX2";
#endif
 if(f==sseMac)return "SSE2";
#endif
 return "scalar";
}
}
