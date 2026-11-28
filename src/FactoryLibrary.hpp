#pragma once
#include "IRTransform.hpp"
#include <cstdint>
#include <array>
#include <string_view>
namespace evasion {
struct Space {const char* name;const char* category;int family;float seconds;int variant;};
inline constexpr Space spaces[]={
 {"Small Studio Room","Rooms",0,0.32f,0},
 {"Medium Studio Room","Rooms",0,0.52f,1},
 {"Large Studio Room","Rooms",0,0.78f,2},
 {"Recording Booth","Rooms",0,0.22f,3},
 {"Vocal Booth","Rooms",0,0.19f,4},
 {"Control Room","Rooms",0,0.38f,5},
 {"Wooden Room","Rooms",0,0.62f,6},
 {"Concrete Room","Rooms",0,0.85f,7},
 {"Living Room","Rooms",0,0.48f,8},
 {"Bedroom","Rooms",0,0.29f,9},
 {"Professional Recording Studio","Studios",1,0.72f,0},
 {"Live Recording Room","Studios",1,1.05f,1},
 {"Drum Recording Room","Studios",1,0.64f,2},
 {"Piano Recording Studio","Studios",1,0.95f,3},
 {"Vintage Studio","Studios",1,0.82f,4},
 {"Modern Acoustic Studio","Studios",1,0.55f,5},
 {"Small Concert Hall","Halls",2,1.25f,0},
 {"Medium Concert Hall","Halls",2,1.65f,1},
 {"Large Concert Hall","Halls",2,2.35f,2},
 {"Symphonic Hall","Halls",2,2.8f,3},
 {"Orchestral Hall","Halls",2,2.55f,4},
 {"Opera House","Halls",2,2.15f,5},
 {"Recital Hall","Halls",2,1.45f,6},
 {"Grand Auditorium","Halls",2,3.15f,7},
 {"Small Chamber","Chambers",3,0.73f,0},
 {"Large Chamber","Chambers",3,1.25f,1},
 {"Vintage Echo Chamber","Chambers",3,1.55f,2},
 {"Stone Chamber","Chambers",3,1.8f,3},
 {"Wooden Chamber","Chambers",3,0.95f,4},
 {"Underground Chamber","Chambers",3,2.15f,5},
 {"Small Chapel","Churches & Cathedrals",4,1.8f,0},
 {"Gothic Cathedral","Churches & Cathedrals",4,3.75f,1},
 {"Stone Church","Churches & Cathedrals",4,2.5f,2},
 {"Ancient Monastery","Churches & Cathedrals",4,2.9f,3},
 {"Basilica","Churches & Cathedrals",4,3.4f,4},
 {"Sacred Hall","Churches & Cathedrals",4,3.25f,5},
 {"Vintage Plate","Plates",5,1.45f,0},
 {"Bright Plate","Plates",5,1.25f,1},
 {"Dark Plate","Plates",5,1.85f,2},
 {"Vocal Plate","Plates",5,1.55f,3},
 {"Classic Studio Plate","Plates",5,1.7f,4},
 {"Long Plate","Plates",5,2.65f,5},
 {"Vintage Spring Tank","Springs",6,0.95f,0},
 {"Guitar Amplifier Spring","Springs",6,0.8f,1},
 {"Dual Spring","Springs",6,1.3f,2},
 {"Dark Spring","Springs",6,1.45f,3},
 {"Surf Spring","Springs",6,1.15f,4},
 {"Infinite Space","Ambient & Cinematic",7,3.8f,0},
 {"Dream Hall","Ambient & Cinematic",7,3.1f,1},
 {"Cosmic Chamber","Ambient & Cinematic",7,2.7f,2},
 {"Ethereal Atmosphere","Ambient & Cinematic",7,3.35f,3},
 {"Frozen Cathedral","Ambient & Cinematic",7,3.7f,4},
 {"Deep Space","Ambient & Cinematic",7,3.6f,5},
 {"Cinematic Void","Ambient & Cinematic",7,2.95f,6},
 {"Ambient Universe","Ambient & Cinematic",7,3.85f,7},
 {"Tunnel","Special Spaces",8,2.1f,0},
 {"Cave","Special Spaces",8,2.85f,1},
 {"Warehouse","Special Spaces",8,2.4f,2},
 {"Stairwell","Special Spaces",8,1.25f,3},
 {"Parking Garage","Special Spaces",8,1.8f,4},
 {"Industrial Factory","Special Spaces",8,2.6f,5},
 {"Underground Bunker","Special Spaces",8,1.55f,6},
 {"Metal Container","Special Spaces",8,0.75f,7},
 {"Reverse Convolution","Experimental",9,2.2f,0},
 {"Spectral Atmosphere","Experimental",9,2.85f,1},
 {"Granular-Like Space","Experimental",9,1.75f,2},
 {"Metallic Reflections","Experimental",9,1.15f,3},
 {"Resonant Space","Experimental",9,2.4f,4},
 {"Hybrid Reverb","Experimental",9,2.7f,5},
 {"Impossible Room","Experimental",9,3.25f,6}
};
inline constexpr size_t spaceCount=sizeof(spaces)/sizeof(spaces[0]);
static_assert(spaceCount==70);
struct Preset {const char* name;const char* category;int family;int a,b,variant;float pre,mix,morph,damp,lowcut,width,duck,decay;};
inline constexpr Preset presets[]={
 {"Crystal Vocal Plate","Vocal Reverbs",0,39,40,0,28,22,35,11500,120,115,25,98},
 {"Intimate Vocal Room","Vocal Reverbs",0,4,6,1,31,24,38,11100,135,120,30,102},
 {"Velvet Vocal Chamber","Vocal Reverbs",0,26,29,2,34,26,41,10700,150,125,35,106},
 {"Silky Vocal Halo","Vocal Reverbs",0,39,40,3,37,28,44,10300,165,130,40,110},
 {"Airy Pop Plate","Vocal Reverbs",0,37,39,4,40,22,47,9900,120,135,25,114},
 {"Warm Lead Booth","Vocal Reverbs",0,3,6,5,28,24,35,9500,135,115,30,118},
 {"Vintage Vocal Echo","Vocal Reverbs",0,26,27,6,31,26,38,11500,150,120,35,122},
 {"Bright Harmony Hall","Vocal Reverbs",0,17,19,7,34,28,41,11100,165,125,40,98},
 {"Soft Whisper Room","Vocal Reverbs",0,9,12,8,37,22,44,10700,120,130,25,102},
 {"Soulful Studio Plate","Vocal Reverbs",0,40,41,9,40,24,47,10300,135,135,30,106},
 {"Wide Backing Vocals","Vocal Reverbs",0,16,18,10,28,26,35,9900,150,115,35,110},
 {"Dark Vocal Sanctuary","Vocal Reverbs",0,31,34,11,31,28,38,9500,165,120,40,114},
 {"Clear Speech Ambience","Vocal Reverbs",0,5,6,12,34,22,41,11500,120,125,25,118},
 {"Dream Pop Voice","Vocal Reverbs",0,47,49,13,37,24,44,11100,135,130,30,122},
 {"Close Vocal Polish","Vocal Reverbs",0,0,3,14,40,26,47,10700,150,135,35,98},
 {"Vintage Drum Studio","Drum Reverbs",1,14,15,0,8,30,22,11300,140,100,0,99},
 {"Epic Drum Hall","Drum Reverbs",1,18,20,1,11,24,25,10900,95,105,0,103},
 {"Tight Snare Room","Drum Reverbs",1,12,15,2,14,26,28,10500,110,110,0,107},
 {"Roomy Kick Ambience","Drum Reverbs",1,0,1,3,17,28,31,12500,125,115,0,111},
 {"Crushed Chamber","Drum Reverbs",1,27,29,4,20,30,34,12100,140,120,0,115},
 {"Bright Snare Plate","Drum Reverbs",1,37,40,5,8,24,22,11700,95,100,0,119},
 {"Live Kit Space","Drum Reverbs",1,11,12,6,11,26,25,11300,110,105,0,95},
 {"Garage Drums","Drum Reverbs",1,59,61,7,14,28,28,10900,125,110,0,99},
 {"Gated Drum Room","Drum Reverbs",1,7,10,8,17,30,31,10500,140,115,0,103},
 {"Cinematic Percussion","Drum Reverbs",1,19,20,9,20,24,34,12500,95,120,0,107},
 {"Acoustic Guitar Space","Guitar Reverbs",2,6,7,0,18,24,28,10100,115,115,0,111},
 {"Electric Guitar Spring","Guitar Reverbs",2,43,46,1,21,26,31,9700,130,120,0,115},
 {"Surf Guitar Tank","Guitar Reverbs",2,46,47,2,24,28,34,9300,145,125,0,119},
 {"Warm Fingerstyle Room","Guitar Reverbs",2,9,10,3,27,22,37,8900,100,130,0,95},
 {"Wide Stereo Guitar","Guitar Reverbs",2,44,47,4,30,24,40,8500,115,135,0,99},
 {"Vintage Guitar Plate","Guitar Reverbs",2,36,37,5,18,26,28,10500,130,115,0,103},
 {"Dark Amp Spring","Guitar Reverbs",2,45,47,6,21,28,31,10100,145,120,0,107},
 {"Indie Chamber","Guitar Reverbs",2,24,26,7,24,22,34,9700,100,125,0,111},
 {"Ambient Guitar Cloud","Guitar Reverbs",2,48,49,8,27,24,37,9300,115,130,0,115},
 {"Metal Guitar Room","Guitar Reverbs",2,7,8,9,30,26,40,8900,130,135,0,119},
 {"Grand Piano Concert Hall","Piano & Keys",3,18,19,0,24,29,30,9500,125,120,0,95},
 {"Intimate Upright","Piano & Keys",3,8,10,1,27,23,33,11500,80,125,0,99},
 {"Velvet Rhodes Plate","Piano & Keys",3,38,40,2,30,25,36,11100,95,130,0,103},
 {"Dream Keys","Piano & Keys",3,48,51,3,33,27,39,10700,110,135,0,107},
 {"Classical Recital","Piano & Keys",3,22,24,4,36,29,42,10300,125,140,0,111},
 {"Warm Piano Studio","Piano & Keys",3,13,16,5,24,23,30,9900,80,120,0,115},
 {"Bright Electric Piano","Piano & Keys",3,40,43,6,27,25,33,9500,95,125,0,119},
 {"Wide Synth Keys","Piano & Keys",3,50,51,7,30,27,36,11500,110,130,0,95},
 {"Vintage Organ Room","Piano & Keys",3,6,9,8,33,29,39,11100,125,135,0,99},
 {"Late Night Piano","Piano & Keys",3,25,26,9,36,23,42,10700,80,140,0,103},
 {"Symphonic Majesty","Orchestral & Cinematic",4,19,20,0,35,31,36,11800,90,140,0,122},
 {"Hollywood Scoring Stage","Orchestral & Cinematic",4,20,22,1,38,33,39,11400,105,145,0,126},
 {"Grand Opera","Orchestral & Cinematic",4,21,24,2,41,35,42,11000,120,150,0,130},
 {"Chamber Strings","Orchestral & Cinematic",4,24,25,3,44,29,45,13000,75,155,0,134},
 {"Epic Brass Space","Orchestral & Cinematic",4,23,25,4,47,31,48,12600,90,160,0,110},
 {"Sacred Choir","Orchestral & Cinematic",4,35,38,5,35,33,36,12200,105,140,0,114},
 {"Film Score Depth","Orchestral & Cinematic",4,53,54,6,38,35,39,11800,120,145,0,118},
 {"Cinematic Infinity","Orchestral & Cinematic",4,47,49,7,41,29,42,11400,75,150,0,122},
 {"Orchestral Woodwinds","Orchestral & Cinematic",4,16,19,8,44,31,45,11000,90,155,0,126},
 {"Wide Screen Orchestra","Orchestral & Cinematic",4,22,23,9,47,33,48,13000,105,160,0,130},
 {"Modern Mix Room","Rooms & Studios",5,0,1,0,10,24,15,13600,140,100,0,116},
 {"Dry Recording Booth","Rooms & Studios",5,3,5,1,13,18,18,13200,95,105,0,92},
 {"Wooden Warmth","Rooms & Studios",5,6,9,2,16,20,21,12800,110,110,0,96},
 {"Concrete Reflections","Rooms & Studios",5,7,8,3,19,22,24,12400,125,115,0,100},
 {"Natural Living Room","Rooms & Studios",5,8,10,4,22,24,27,12000,140,120,0,104},
 {"Bedroom Ambience","Rooms & Studios",5,9,12,5,10,18,15,14000,95,100,0,108},
 {"Studio Control","Rooms & Studios",5,5,6,6,13,20,18,13600,110,105,0,112},
 {"Live Session Room","Rooms & Studios",5,11,13,7,16,22,21,13200,125,110,0,116},
 {"Vintage Studio Air","Rooms & Studios",5,14,17,8,19,24,24,12800,140,115,0,92},
 {"Modern Tracking Space","Rooms & Studios",5,15,16,9,22,18,27,12400,95,120,0,96},
 {"Small Recital Space","Concert Halls",6,16,17,0,26,30,32,10000,100,130,0,116},
 {"Medium Concert Stage","Concert Halls",6,17,19,1,29,32,35,12000,115,135,0,120},
 {"Grand Concert Space","Concert Halls",6,18,21,2,32,34,38,11600,130,140,0,124},
 {"Symphony Depth","Concert Halls",6,19,20,3,35,28,41,11200,85,145,0,128},
 {"Orchestral Balcony","Concert Halls",6,20,22,4,38,30,44,10800,100,150,0,132},
 {"Opera Reflections","Concert Halls",6,21,24,5,26,32,32,10400,115,130,0,108},
 {"Recital Clarity","Concert Halls",6,22,23,6,29,34,35,10000,130,135,0,112},
 {"Grand Auditorium Air","Concert Halls",6,23,25,7,32,28,38,12000,85,140,0,116},
 {"Wide Hall Panorama","Concert Halls",6,18,21,8,35,30,41,11600,100,145,0,120},
 {"Dark Concert Tail","Concert Halls",6,20,21,9,38,32,44,11200,115,150,0,124},
 {"Retro Studio Plate","Plates & Springs",7,36,37,0,15,31,28,9300,165,115,0,118},
 {"Bright Metal Plate","Plates & Springs",7,37,39,1,18,25,31,8900,120,120,0,122},
 {"Dark Velvet Plate","Plates & Springs",7,38,41,2,21,27,34,8500,135,125,0,98},
 {"Warm Analog Chamber","Plates & Springs",7,26,27,3,24,29,37,10500,150,130,0,102},
 {"Long Vintage Plate","Plates & Springs",7,41,43,4,27,31,40,10100,165,135,0,106},
 {"Classic Spring Tank","Plates & Springs",7,42,45,5,15,25,28,9700,120,115,0,110},
 {"Amplifier Spring","Plates & Springs",7,43,44,6,18,27,31,9300,135,120,0,114},
 {"Dual Spring Motion","Plates & Springs",7,44,46,7,21,29,34,8900,150,125,0,118},
 {"Dark Spring Echo","Plates & Springs",7,45,48,8,24,31,37,8500,165,130,0,122},
 {"Surf Plate Blend","Plates & Springs",7,46,47,9,27,25,40,10500,120,135,0,98},
 {"Infinite Cathedral","Ambient & Experimental",8,31,33,0,42,45,50,8100,115,155,0,124},
 {"Celestial Dreamscape","Ambient & Experimental",8,48,51,1,45,47,53,7700,130,160,0,128},
 {"Deep Space Atmosphere","Ambient & Experimental",8,52,53,2,48,49,56,7300,145,165,0,132},
 {"Ethereal Atmosphere Texture","Ambient & Experimental",8,50,52,3,51,43,59,6900,100,170,0,136},
 {"Dark Underground Tunnel","Ambient & Experimental",8,55,58,4,54,45,62,6500,115,175,0,140},
 {"Reverse Horizon","Ambient & Experimental",8,63,64,5,42,47,50,8500,130,155,0,144},
 {"Spectral Mist","Ambient & Experimental",8,64,66,6,45,49,53,8100,145,160,0,120},
 {"Granular Reflections","Ambient & Experimental",8,65,68,7,48,43,56,7700,100,165,0,124},
 {"Metallic Orbit","Ambient & Experimental",8,66,67,8,51,45,59,7300,115,170,0,128},
 {"Impossible Universe","Ambient & Experimental",8,69,0,9,54,47,62,6900,130,175,0,132},
 {"Mastering Ambience","Mixing & Mastering",9,0,1,0,8,15,15,13000,185,105,0,106},
 {"Transparent Mix Depth","Mixing & Mastering",9,5,7,1,11,9,18,15000,140,110,0,110},
 {"Stereo Glue Room","Mixing & Mastering",9,15,18,2,14,11,21,14600,155,115,0,114},
 {"Subtle Studio Air","Mixing & Mastering",9,10,11,3,17,13,24,14200,170,120,0,90},
 {"Final Mix Polish","Mixing & Mastering",9,6,8,4,20,15,27,13800,185,125,0,94}
};
inline constexpr size_t presetCount=sizeof(presets)/sizeof(presets[0]);
static_assert(presetCount==100);
inline constexpr const char* provenance="Original procedural IR / Liberty Music Software / generator v1 / not measured";
inline IR factoryIR(size_t id,double sr){
 if(id>=spaceCount||!std::isfinite(sr)||sr<8000||sr>192000)throw std::invalid_argument("Invalid factory space or sample rate");
 const auto& s=spaces[id];const size_t n=std::max(size_t(2),size_t(std::ceil(sr*s.seconds)));IR ir;constexpr double pi=3.14159265358979323846;
 uint32_t rng=0x9e3779b9u^uint32_t((id+1)*7919);
 auto random=[&](){rng=1664525u*rng+1013904223u;return double(rng>>8)/16777216.;};
 const float cross=s.family==8?.20f:(s.family==6?.11f:.31f);
 for(size_t p=0;p<4;++p){auto& v=ir[p];v.assign(n,0);const bool diagonal=p==0||p==3;double amp=diagonal?1:cross;
  // Deterministic early image-source-like arrivals and statistically spaced late reflections.
  const double room=0.003+0.0015*s.variant+0.003*s.family;
  for(int j=0;j<20;++j){double seconds=room*(1+j*.67)+random()*room*.4+p*.0004;size_t k=size_t(seconds*sr);if(k<n)v[k]+=float(amp*(random()<.5?-1:1)*.15*std::exp(-j*.13));}
  int taps=220+int(s.seconds*150)+s.family*13;
  for(int j=0;j<taps;++j){double u=(j+random())/taps;u=std::pow(u,s.family==0?1.4:1.12);size_t k=std::min(n-1,size_t((.025+.975*u)*(n-1)));double envelope=std::exp(-(4.6+.23*s.variant)*u);if(id==63)envelope=std::exp(-4.8*(1-u));
   double sign=random()<.5?-1:1;double color=1;if(s.family==5||s.family==6||s.family==9)color=.65+.35*std::cos(2*pi*(3+s.variant)*u);
   float a=float(amp*sign*envelope*color*.037);
   v[k]+=a;
   if(s.family==5||s.family==6||s.family==9){int len=s.family==6?8:4;for(int q=1;q<=len;++q){size_t j2=k+size_t(std::max(1.,sr*.00024)*q);if(j2<n)v[j2]+=a*float(std::sin(q*(.8+.2*s.variant))*std::exp(-q*.32));}}
  }
 }
 double energy=0;for(auto& v:ir)for(float x:v)energy+=double(x)*x;
 const float gain=float(.85/std::sqrt(std::max(energy,1e-12)));for(auto& v:ir)for(float& x:v)x*=gain;return ir;
}
}
