#pragma once
#include "AdvancedDSP.hpp"
#include <complex>
namespace evasion {
inline double eqMagnitude(const Biquad::Coeff& c,double hz,double sr){
 constexpr double pi=3.14159265358979323846;
 auto z=std::polar(1.,-2*pi*hz/sr),z2=z*z;
 return std::abs((double(c.b0)+double(c.b1)*z+double(c.b2)*z2)/(1.+double(c.a1)*z+double(c.a2)*z2));
}
inline double eqDb(const std::array<Biquad::Coeff,4>& coeff,double hz,double sr){
 double m=1;for(const auto& c:coeff)m*=eqMagnitude(c,hz,sr);return 20*std::log10(std::max(m,1e-9));
}
}
