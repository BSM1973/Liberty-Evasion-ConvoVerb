#include "SpectralSIMD.hpp"
#if defined(__x86_64__) || defined(_M_X64)
namespace evasion {
void avxMac(std::complex<float>* y,const std::complex<float>* h,const std::complex<float>* x,size_t n)noexcept{
 size_t i=0;for(;i+4<=n;i+=4){auto a=_mm256_loadu_ps(reinterpret_cast<const float*>(h+i)),b=_mm256_loadu_ps(reinterpret_cast<const float*>(x+i));auto ar=_mm256_moveldup_ps(a),ai=_mm256_movehdup_ps(a),sw=_mm256_permute_ps(b,0xb1);auto v=_mm256_addsub_ps(_mm256_mul_ps(ar,b),_mm256_mul_ps(ai,sw));_mm256_storeu_ps(reinterpret_cast<float*>(y+i),_mm256_add_ps(_mm256_loadu_ps(reinterpret_cast<const float*>(y+i)),v));}scalarMac(y+i,h+i,x+i,n-i);
}
}
#endif
