#include "Processor.hpp"
#include "Editor.hpp"
#include <juce_gui_basics/juce_gui_basics.h>
#include <cassert>
#include <iostream>
#include <cmath>
int main(){
 juce::ScopedJuceInitialiser_GUI gui;
 ec::Processor p;
 assert(ec::count==97);
 auto set=[&](const char* id,float v){auto* q=p.state.getParameter(id);assert(q);q->setValueNotifyingHost(q->convertTo0to1(v));};
 p.prepareToPlay(48000,128);
 set("mix",34);p.midi.arm(size_t(ec::indexOf("mix")));
 juce::AudioBuffer<float> buf(2,128);buf.clear();juce::MidiBuffer midi;
 midi.addEvent(juce::MidiMessage::controllerEvent(1,21,100),0);p.processBlock(buf,midi);assert(std::abs(p.value("mix")-100.f*100.f/127.f)<.2f);
 juce::MemoryBlock saved;p.getStateInformation(saved);set("mix",0);p.midi.clear(size_t(ec::indexOf("mix")));p.setStateInformation(saved.getData(),int(saved.getSize()));assert(std::abs(p.value("mix")-100.f*100.f/127.f)<.2f);
 midi.addEvent(juce::MidiMessage::controllerEvent(1,21,20),0);p.processBlock(buf,midi);assert(std::abs(p.value("mix")-100.f*20.f/127.f)<.2f);
 p.releaseResources();
 for(double sr:{44100.,48000.,88200.,96000.,176400.,192000.}){
  p.prepareToPlay(sr,2048);p.setNonRealtime(true);for(int block:{32,64,128,256,512,1024,2048}){juce::AudioBuffer<float> audio(2,block);audio.clear();audio.setSample(0,0,.1f);audio.setSample(1,0,.1f);set("mix",25);p.processBlock(audio,midi);for(int i=0;i<block;++i)for(int c=0;c<2;++c)assert(std::isfinite(audio.getSample(c,i)));}p.releaseResources();
 }
 p.setNonRealtime(false);p.prepareToPlay(48000,128);
 {ec::Editor editor(p);auto dir=juce::File::getCurrentWorkingDirectory().getChildFile("visual-qa");assert(editor.captureQualityViews(dir));}
 p.releaseResources();std::cout<<"PASS 18 native UI snapshots (six pages, three sizes); visual inspection still required\n";
 std::cout<<"PASS native processor MIDI, parameter automation, state round trip, offline flag and rate/buffer matrix\n";
}
