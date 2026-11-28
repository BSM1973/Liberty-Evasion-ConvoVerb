#pragma once
#include <juce_audio_formats/juce_audio_formats.h>
#include "IRTransform.hpp"
#include <mutex>
#include <thread>
#include <chrono>
namespace ec {
struct IRView {juce::String name,status;std::array<float,512> peaks{},editedPeaks{};double sourceSeconds=0,editedSeconds=0;};
struct IRSource {evasion::IR ir;double rate=48000;juce::String name;};
inline IRSource loadIR(const juce::String& path){
 juce::AudioFormatManager formats;formats.registerBasicFormats();
 auto file=juce::File(path);std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
 if(!reader)throw std::invalid_argument("Cannot open WAV/AIFF; relink the source file");
 auto channels=reader->numChannels;
 if(channels!=1&&channels!=2&&channels!=4)throw std::invalid_argument("Expected mono, stereo or four-channel true stereo");
 if(!std::isfinite(reader->sampleRate)||reader->sampleRate<8000||reader->sampleRate>384000||reader->lengthInSamples<1||reader->lengthInSamples>reader->sampleRate*8)throw std::invalid_argument("Source must be 8 seconds or shorter, 8–384 kHz");
 int n=int(reader->lengthInSamples);juce::AudioBuffer<float> data(int(channels),n);
 if(!reader->read(data.getArrayOfWritePointers(),int(channels),0,n))throw std::invalid_argument("IR decoding failed");
 IRSource result;result.rate=reader->sampleRate;result.name=file.getFileNameWithoutExtension();
 // Four-channel file order LL, LR, RL, RR. Stereo uses diagonal paths.
 for(size_t p=0;p<4;++p){int ch=channels==4?int(p):(p==0?0:(p==3?int(channels)-1:-1));auto& dst=result.ir[p];dst.assign(size_t(n),0);if(ch>=0){auto* ptr=data.getReadPointer(ch);std::copy(ptr,ptr+n,dst.begin());for(auto v:dst)if(!std::isfinite(v))throw std::invalid_argument("Non-finite IR sample");}}
 return result;
}
inline IRView makeView(const IRSource& source,const evasion::IR& edited,double sr){
 IRView v;v.name=source.name;v.status="Ready / prepared";size_t n=source.ir[0].size();v.sourceSeconds=n/source.rate;v.editedSeconds=edited[0].size()/sr;
 for(size_t p=0;p<4;++p)for(size_t i=0;i<source.ir[p].size();++i){size_t bin=std::min(size_t(511),i*512/std::max(size_t(1),n));float x=source.ir[p][i];if(std::abs(x)>std::abs(v.peaks[bin]))v.peaks[bin]=x;}size_t m=edited[0].size();for(size_t p=0;p<4;++p)for(size_t i=0;i<edited[p].size();++i){size_t bin=std::min(size_t(511),i*512/std::max(size_t(1),m));float x=edited[p][i];if(std::abs(x)>std::abs(v.editedPeaks[bin]))v.editedPeaks[bin]=x;}return v;
}
}
