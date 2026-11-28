#include "Processor.hpp"
#include "Editor.hpp"
namespace ec {
namespace {
juce::File favouriteFile(){return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Liberty Music Software").getChildFile("Evasion ConvoVerb").getChildFile("favorites.txt");}
juce::StringArray readGlobalFavourites(){juce::StringArray keys;keys.addLines(favouriteFile().loadFileAsString());keys.removeEmptyStrings();keys.removeDuplicates(false);return keys;}
}

juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 for(auto& s:specs){juce::ParameterID id{s.id,1};if(s.step==1&&s.min==0&&s.max==1)l.add(std::make_unique<juce::AudioParameterBool>(id,s.name,s.def!=0));else l.add(std::make_unique<juce::AudioParameterFloat>(id,s.name,juce::NormalisableRange<float>(s.min,s.max,s.step),s.def));}
 return l;
}
Processor::Processor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withInput("Sidechain",juce::AudioChannelSet::stereo(),false).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"EVASION",layout()){
 for(size_t i=0;i<count;++i){values[i]=state.getRawParameterValue(specs[i].id);parameters[i]=state.getParameter(specs[i].id);}
 favouriteKeys=readGlobalFavourites();
 english.store(favouriteFile().getSiblingFile("language.txt").loadFileAsString().trim()=="EN");
}
void Processor::setLanguage(bool useEnglish){english.store(useEnglish);auto file=favouriteFile().getSiblingFile("language.txt");if(file.getParentDirectory().createDirectory().wasOk())file.replaceWithText(useEnglish?"EN":"FR");}
bool Processor::isBusesLayoutSupported(const BusesLayout& l)const{
 auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();auto side=l.getChannelSet(true,1);return out==juce::AudioChannelSet::stereo()&&(in==out||in==juce::AudioChannelSet::mono())&&(side.isDisabled()||side==juce::AudioChannelSet::mono()||side==juce::AudioChannelSet::stereo());
}
void Processor::Path::prepare(double sr,int id){clearQueues();stagger=size_t(id)*32;conv=std::make_unique<evasion::NonUniformConvolver>();conv->prepare(makeIR(sr,id),128,true,stagger);fadeSamples=std::max(1,int(sr*.05));delay.assign(size_t(std::ceil(sr*4.0))+3,{0,0});pos=0;delaySmooth=0;lp={};}
std::array<float,2> Processor::Path::run(float l,float r,float ds,float damping,float width,float gain,float pan,float mute,float smooth,bool allowAdopt){
 delaySmooth+=smooth*(ds-delaySmooth);
 delay[pos]={l,r};
 float rd=float(pos)-juce::jlimit(0.f,float(delay.size()-2),delaySmooth);if(rd<0)rd+=float(delay.size());
 auto i=size_t(rd),j=(i+1)%delay.size();float f=rd-float(i);
 float dl=delay[i][0]+f*(delay[j][0]-delay[i][0]),dr=delay[i][1]+f*(delay[j][1]-delay[i][1]);
 if(allowAdopt&&!incoming&&retired.load(std::memory_order_acquire)==nullptr){if(auto* next=pending.exchange(nullptr,std::memory_order_acq_rel)){incoming.reset(next);warmup=128;transition=0;}}
 auto wet=conv->process(dl,dr);
 if(incoming){auto nw=incoming->process(dl,dr);if(warmup>0)--warmup;else{float t=float(++transition)/float(fadeSamples);for(size_t ch=0;ch<2;++ch)wet[ch]+=t*(nw[ch]-wet[ch]);if(transition>=fadeSamples){retired.store(conv.release(),std::memory_order_release);conv=std::move(incoming);transition=0;}}}
 pos=(pos+1)%delay.size();
 for(size_t c=0;c<2;++c){lp[c]+=damping*(wet[c]-lp[c]);wet[c]=lp[c];}
 float mid=(wet[0]+wet[1])*.5f,side=(wet[0]-wet[1])*.5f*width;
 return {(mid+side)*gain*(1-std::max(0.f,pan))*(1-mute),(mid-side)*gain*(1+std::min(0.f,pan))*(1-mute)};
}
void Processor::prepareToPlay(double sr,int){ready=false;stopIRWorker();clearAudition();rate=sr;align={};alignCursor=0;eq={};crossover={};phaseBlend={};gateControl={};analyzer.reset(sr);creative.prepare(sr);visualSampleRate.store(sr);visualLfo.store(0);hostBpm.store(120);tempoAvailable.store(false);routeMode=requestedRoute=int(values[45]->load());routeGain=1;for(int i=0;i<2;++i)engines[size_t(i)].prepare(sr,i);dry={};cursor=0;low={};envelope=0;gateGain=1;smooth=float(1-std::exp(-1/(.02*sr)));for(size_t i=0;i<count;++i)smoothed[i]=values[i]->load();for(size_t e=0;e<2;++e)engines[e].delaySmooth=smoothed[e*6]*float(sr*.001);setLatencySamples(256);for(int e=0;e<2;++e){try{auto source=sourceFor(e,irPath(e),sr);auto edited=evasion::transformIR(source.ir,source.rate,sr,editFor(e));engines[size_t(e)].conv->prepare(edited,128,true,size_t(e)*32);std::lock_guard<std::mutex> lock(irMutex);irViews[size_t(e)]=makeView(source,edited,sr);}catch(const std::exception& ex){auto source=sourceFor(e,{},sr);std::lock_guard<std::mutex> lock(irMutex);irViews[size_t(e)]=makeView(source,source.ir,sr);irViews[size_t(e)].status=ex.what();}}ready=true;stopWorker.store(false);irWorker=std::thread([this]{runIRWorker();});}
void Processor::process(juce::AudioBuffer<float>& b,juce::MidiBuffer& messages,bool bypassed){
 juce::ScopedNoDenormals noDenormals;
 if(!ready)return;
 auto input=getBusBuffer(b,true,0);auto output=getBusBuffer(b,false,0);auto sidechain=getBusBuffer(b,true,1);if(output.getNumChannels()<2||input.getNumChannels()<1)return;externalAvailable.store(sidechain.getNumChannels()>0);
 for(const auto metadata:messages){auto m=metadata.getMessage();if(m.isController())midi.onCC(m.getChannel(),m.getControllerNumber(),m.getControllerValue(),[this](size_t i,float v)noexcept{parameters[i]->setValueNotifyingHost(v);});}
 messages.clear();
 std::array<float,count> target{};for(size_t i=0;i<count;++i)target[i]=values[i]->load();if(bypassed)target[17]=1;
 if(auditionRetired.load(std::memory_order_acquire)==nullptr){if(auto* next=auditionPending.exchange(nullptr,std::memory_order_acq_rel)){auditionRetired.store(auditionActive.release(),std::memory_order_release);auditionActive.reset(next);auditionPos=0;}}
 auto* left=output.getWritePointer(0);auto* right=output.getWritePointer(1);auto* inL=input.getReadPointer(0);auto* inR=input.getReadPointer(input.getNumChannels()>1?1:0);float peakL=0,peakR=0;
 const auto coef=[this](float hz){return float(1-std::exp(-juce::MathConstants<double>::twoPi*std::min(double(hz),rate*.45)/rate));};
 const auto timeCoef=[this](float ms){return float(1-std::exp(-1/(rate*.001*std::max(1.f,ms))));};
 float dampA=coef(target[1]),dampB=coef(target[7]),hp=coef(target[18]),att=timeCoef(target[22]),rel=timeCoef(target[23]),gateRel=timeCoef(target[26]),duckThreshold=db(target[20]),gateThreshold=db(target[25]);
 double bpm=120;bool tempoKnown=false;if(auto* playhead=getPlayHead()){if(auto position=playhead->getPosition()){if(auto tempo=position->getBpm()){if(std::isfinite(*tempo)&&*tempo>0){bpm=std::clamp(*tempo,20.,400.);tempoKnown=true;}}}}
 hostBpm.store(bpm);tempoAvailable.store(tempoKnown);
 float syncA=float(std::min(4.,evasion::noteSeconds(bpm,int(target[87])))*rate),syncB=float(std::min(4.,evasion::noteSeconds(bpm,int(target[89])))*rate);
 evasion::CreativeSettings cs;cs.decay=target[75];cs.dampHz=target[76];cs.interval=target[78];cs.threshold=target[94];cs.attack=target[95];cs.release=target[96];creative.configure(cs);
 requestedRoute=std::clamp(int(target[45]),0,4);
 float splitCoef=coef(target[46]),gateAtt=timeCoef(target[49]);int hold=int(rate*.001*target[50]);
 for(size_t e=0;e<2;++e){size_t i=51+e*11;auto& q=eq[e];q[0].set(evasion::Biquad::make(evasion::Biquad::lowShelf,rate,target[i],target[i+1]));q[1].set(evasion::Biquad::make(evasion::Biquad::bell,rate,target[i+2],target[i+3],target[i+4]));q[2].set(evasion::Biquad::make(evasion::Biquad::highShelf,rate,target[i+5],target[i+6]));q[3].set(evasion::Biquad::make(evasion::Biquad::highShelf,rate,target[i+7],target[i+8]));}
 for(int n=0;n<b.getNumSamples();++n){
  for(size_t i=0;i<count;++i)smoothed[i]+=smooth*(target[i]-smoothed[i]);
  auto& s=smoothed;float rawL=inL[n],rawR=inR[n];float ext=0;for(int ch=0;ch<sidechain.getNumChannels();++ch)ext=std::max(ext,std::abs(sidechain.getSample(ch,n)));
  auto drySignal=dry[cursor];dry[cursor]={rawL,rawR};cursor=(cursor+1)%dry.size();
  float l=rawL*db(s[14]),r=rawR*db(s[14]);
  // All routes use a fixed 256-sample host latency. Serial cascades two 128-sample kernels.
  float step=float(1/(rate*.015));if(requestedRoute!=routeMode){routeGain=std::max(0.f,routeGain-step);if(routeGain<=0){routeMode=requestedRoute;align={};}}else routeGain=std::min(1.f,routeGain+step);
  auto mode=static_cast<evasion::Route>(routeMode);
  crossover[0]+=splitCoef*(l-crossover[0]);crossover[1]+=splitCoef*(r-crossover[1]);auto ins=evasion::routeInput(mode,{l,r},crossover);
  auto a=engines[0].run(ins.a[0],ins.a[1],(s[0]*float(rate*.001)*(1-s[86])+syncA*s[86]),dampA,s[2]*.01f,db(s[3]),s[4]*.01f,s[5],smooth,!engines[1].transitioning());
  for(auto& q:eq[0])a=q.run(a,smooth);
  float polA=1-2*s[61],polB=1-2*s[72];for(auto& x:a)x*=polA;
  if(mode==evasion::Route::serial)ins.b=a;
  auto z=engines[1].run(ins.b[0],ins.b[1],(s[6]*float(rate*.001)*(1-s[88])+syncB*s[88]),dampB,s[8]*.01f,db(s[9]),s[10]*.01f,s[11],smooth,!engines[0].transitioning());
  for(auto& q:eq[1])z=q.run(z,smooth);for(auto& x:z)x*=polB;
  auto da=align[0][alignCursor],dz=align[1][alignCursor];align[0][alignCursor]=a;align[1][alignCursor]=z;alignCursor=(alignCursor+1)%128;
  a=da;if(mode!=evasion::Route::serial)z=dz;
  float soloA=s[60],soloB=s[71];for(auto& x:a)x*=1-soloB*(1-soloA);for(auto& x:z)x*=1-soloA*(1-soloB);
  float detector=(target[48]>.5f&&sidechain.getNumChannels()>0)?ext:std::max(std::abs(l),std::abs(r));envelope+=(detector>envelope?att:rel)*(detector-envelope);
  float comp=std::pow(std::max(1.f,envelope/std::max(duckThreshold,1e-9f)),1.f/std::max(1.f,s[21])-1.f);
  float duckGain=1-s[19]*.01f*(1-comp);gateGain=gateControl.run(std::max(std::abs(l),std::abs(r)),gateThreshold,hold,gateAtt,gateRel);
  float dynamic=duckGain*(1-s[24]*(1-gateGain)),m=s[12]*.01f,mix=s[13]*.01f,wetSolo=s[16],outGain=db(s[15]),inGain=db(s[14]);
  evasion::Stereo combined{};
  if(mode==evasion::Route::parallel||mode==evasion::Route::serial)combined=phaseBlend.run(a,z,m,s[47],smooth);
  else{for(auto& v:a)v*=2*(1-m);for(auto& v:z)v*=2*m;combined=evasion::routeOutput(mode,a,z);}
  cs.freeze=s[73];cs.hybrid=s[74]*.01f;cs.shimmer=s[77]*.01f;cs.feedback=s[79]*.01f;cs.modDepth=s[80];cs.modRate=float(s[81]*(1-s[84])+s[84]/evasion::noteSeconds(bpm,int(target[85])));cs.modPhase=s[82];cs.shape=int(target[83]);cs.reverse=s[90]*.01f;cs.reverseMs=s[91];cs.reverseCurve=s[92];cs.dynamic=s[93]*.01f;
  for(auto& v:combined)v*=routeGain;
  combined=creative.run(combined,{drySignal[0]*inGain,drySignal[1]*inGain},std::max(std::abs(l),std::abs(r)),cs);
  std::array<float,2> out{};
  for(size_t c=0;c<2;++c){float wet=combined[c];low[c]+=hp*(wet-low[c]);wet=(wet-low[c])*dynamic;float active=((1-wetSolo)*(1-mix)*drySignal[c]*inGain+(mix+(1-mix)*wetSolo)*wet)*outGain;out[c]=active*(1-s[17])+drySignal[c]*s[17];}
  if(auditionActive&&auditionPos<auditionActive->samples.size()){auto sample=auditionActive->samples[auditionPos++];if(!bypassed&&s[17]<.5f&&!isNonRealtime()){out[0]+=sample[0];out[1]+=sample[1];}}left[n]=out[0];right[n]=out[1];analyzer.push(out[0],out[1]);peakL=std::max(peakL,std::abs(out[0]));peakR=std::max(peakR,std::abs(out[1]));
 }
 outputL.store(peakL);outputR.store(peakR);visualLfo.store(float(creative.visualPhase()),std::memory_order_relaxed);
}
Processor::~Processor(){stopIRWorker();clearAudition();}
void Processor::releaseResources(){ready=false;stopIRWorker();clearAudition();}
void Processor::stopIRWorker(){stopWorker.store(true);if(irWorker.joinable())irWorker.join();}
juce::String Processor::irPath(int e)const{std::lock_guard<std::mutex> lock(irMutex);return irPaths[size_t(e)];}
IRView Processor::irView(int e)const{std::lock_guard<std::mutex> lock(irMutex);return irViews[size_t(e)];}
juce::StringArray Processor::library()const{std::lock_guard<std::mutex> lock(irMutex);return irLibrary;}
void Processor::requestIR(int e,const juce::String& path){factoryProgram.store(-1);std::lock_guard<std::mutex> lock(irMutex);irPaths[size_t(e)]=path;irRevision[size_t(e)].fetch_add(1);if(path.isNotEmpty()&&!path.startsWith("factory:"))irLibrary.addIfNotAlreadyThere(path);irViews[size_t(e)].status="Loading / preparing";}
IRSource Processor::sourceFor(int e,const juce::String& path,double sr)const{if(path.startsWith("factory:")){int i=path.substring(8).getIntValue();if(i<0||i>=int(evasion::spaceCount)||path!="factory:"+juce::String(i))throw std::invalid_argument("Invalid factory ID");return {evasion::factoryIR(size_t(i),sr),sr,evasion::spaces[i].name};}if(path.isNotEmpty())return loadIR(path);return {makeIR(sr,e),sr,e==0?"Modern Room":"Glass Hall"};}
evasion::IREdit Processor::editFor(int e)const{size_t i=27+size_t(e)*9;evasion::IREdit x;x.size=values[i]->load();x.decay=values[i+1]->load();x.start=values[i+2]->load();x.end=values[i+3]->load();x.fadeIn=values[i+4]->load();x.fadeOut=values[i+5]->load();x.earlyLate=values[i+6]->load();x.reverse=values[i+7]->load()>.5f;x.normalize=values[i+8]->load()>.5f;return x;}
void Processor::selectSpace(int e,int i){if(e<0||e>1||i<0||i>=int(evasion::spaceCount))return;factoryProgram.store(-1);requestIR(e,"factory:"+juce::String(i));}
void Processor::applyFactoryPreset(int i){
 if(i<0||i>=int(evasion::presetCount))return;
 const auto& v=evasion::presets[i];
 std::array<float,count> settings{};for(size_t j=0;j<count;++j)settings[j]=specs[j].def;
 settings[0]=v.pre;settings[6]=v.pre*.6f;settings[1]=v.damp;settings[7]=v.damp*.85f;
 settings[2]=v.width;settings[8]=v.width*.9f;settings[12]=v.morph;settings[13]=v.mix;settings[18]=v.lowcut;settings[19]=v.duck;settings[28]=v.decay;settings[37]=v.decay*.92f;
 if(v.family==1&&v.variant==8){settings[24]=1;settings[25]=-36;settings[26]=150;}
 // Update both source IDs as one request. Worker rejects superseded transforms.
 {std::lock_guard<std::mutex> lock(irMutex);irPaths[0]="factory:"+juce::String(v.a);irPaths[1]="factory:"+juce::String(v.b);for(size_t j=0;j<2;++j){irRevision[j].fetch_add(1);irViews[j].status="Loading factory space";}}
 for(size_t j=0;j<count;++j){auto* q=parameters[j];q->beginChangeGesture();q->setValueNotifyingHost(q->convertTo0to1(settings[j]));q->endChangeGesture();}
 factoryProgram.store(i);
}
bool Processor::isFavourite(const juce::String& key)const{std::lock_guard<std::mutex> lock(irMutex);return favouriteKeys.contains(key)||readGlobalFavourites().contains(key);}
void Processor::toggleFavourite(const juce::String& key){std::lock_guard<std::mutex> lock(irMutex);juce::InterProcessLock diskLock("LibertyEvasionFavorites");if(!diskLock.enter(1000))return;auto global=readGlobalFavourites();bool was=global.contains(key)||favouriteKeys.contains(key);if(was){global.removeString(key);favouriteKeys.removeString(key);}else{global.addIfNotAlreadyThere(key);favouriteKeys.addIfNotAlreadyThere(key);}auto file=favouriteFile();file.getParentDirectory().createDirectory();file.replaceWithText(global.joinIntoString("\n"));diskLock.exit();}
void Processor::requestIRExport(int e,const juce::String& path){std::lock_guard<std::mutex> lock(irMutex);exportEngine=e;exportPath=path;}
void Processor::clearAudition(){delete auditionPending.exchange(nullptr);delete auditionRetired.exchange(nullptr);auditionActive.reset();auditionPos=0;auditionRequest.store(-1);}
void Processor::processLibraryJobs(){
 delete auditionRetired.exchange(nullptr,std::memory_order_acq_rel);
 int listen=auditionRequest.exchange(-1),save=-1;juce::String destination;{std::lock_guard<std::mutex> lock(irMutex);save=exportEngine;destination=exportPath;exportEngine=-1;exportPath.clear();}
 for(int job=0;job<2;++job){int e=job==0?listen:save;if(e<0||e>1)continue;try{
  auto source=sourceFor(e,irPath(e),rate);auto edited=evasion::transformIR(source.ir,source.rate,rate,editFor(e));size_t n=edited[0].size();
  if(job==0){auto a=std::make_unique<Audition>();a->samples.resize(n);float peak=0;for(size_t k=0;k<n;++k){a->samples[k]={edited[0][k]+edited[2][k],edited[1][k]+edited[3][k]};peak=std::max({peak,std::abs(a->samples[k][0]),std::abs(a->samples[k][1])});}for(auto& frame:a->samples)for(auto& x:frame)x*=.25f/std::max(.25f,peak);delete auditionPending.exchange(a.release(),std::memory_order_acq_rel);}
  else{for(auto& channel:edited)for(float x:channel)if(std::abs(x)>1.f)throw std::invalid_argument("IR exceeds PCM full scale; enable Normalize before export");juce::File file(destination);if(file.existsAsFile())throw std::invalid_argument("Choose a new filename for IR export");auto stream=file.createOutputStream();if(!stream)throw std::invalid_argument("Cannot create WAV");juce::WavAudioFormat wav;std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(),rate,4,24,{},0));if(!writer)throw std::invalid_argument("Cannot create four-channel WAV");stream.release();juce::AudioBuffer<float> b(4,int(n));for(int ch=0;ch<4;++ch)b.copyFrom(ch,0,edited[size_t(ch)].data(),int(n));if(!writer->writeFromAudioSampleBuffer(b,0,int(n)))throw std::invalid_argument("WAV write failed");writer.reset();std::lock_guard<std::mutex> lock(irMutex);irViews[size_t(e)].status="Edited four-channel WAV exported";}
 }catch(const std::exception& ex){std::lock_guard<std::mutex> lock(irMutex);irViews[size_t(e)].status=ex.what();}}
}
void Processor::runIRWorker(){
 std::array<juce::String,2> lastPath;std::array<std::array<float,9>,2> last{};for(auto& v:last)v.fill(-9999);
 std::array<IRSource,2> sources;std::array<bool,2> cached{};std::array<unsigned,2> revision{};
 while(!stopWorker.load()){
  analyzer.update();processLibraryJobs();
  for(int e=0;e<2&&!stopWorker.load();++e){size_t k=size_t(e);auto& engine=engines[k];delete engine.retired.exchange(nullptr,std::memory_order_acq_rel);
   auto path=irPath(e);std::array<float,9> edit{};for(size_t j=0;j<9;++j)edit[j]=values[27+k*9+j]->load();
   auto rev=irRevision[k].load();if(last[k]==edit&&lastPath[k]==path&&revision[k]==rev)continue;
   bool changed=path!=lastPath[k]||revision[k]!=rev;last[k]=edit;lastPath[k]=path;revision[k]=rev;
   if(changed)cached[k]=false;
   try{if(!cached[k]){sources[k]=sourceFor(e,path,rate);cached[k]=true;}
    evasion::IREdit x{edit[0],edit[1],edit[2],edit[3],edit[4],edit[5],edit[6],edit[7]>.5f,edit[8]>.5f};
    auto edited=evasion::transformIR(sources[k].ir,sources[k].rate,rate,x);
    auto next=std::make_unique<evasion::NonUniformConvolver>();next->prepare(edited,128,true,size_t(e)*32);
    if(stopWorker.load())break;
    bool stale=irPath(e)!=path||irRevision[k].load()!=rev;for(size_t j=0;j<9;++j)stale|=values[27+k*9+j]->load()!=edit[j];if(stale){last[k].fill(-9999);continue;}
    auto view=makeView(sources[k],edited,rate);
    delete engine.pending.exchange(next.release(),std::memory_order_acq_rel);
    {std::lock_guard<std::mutex> lock(irMutex);irViews[k]=std::move(view);}
   }catch(const std::exception& ex){std::lock_guard<std::mutex> lock(irMutex);irViews[k].status=juce::String(ex.what())+" / previous IR retained";}
  }
  std::this_thread::sleep_for(std::chrono::milliseconds(80));
 }
}
void Processor::resetParameters(){for(auto* p:parameters){p->beginChangeGesture();p->setValueNotifyingHost(p->getDefaultValue());p->endChangeGesture();}}
void Processor::getStateInformation(juce::MemoryBlock& dest){
 auto root=state.copyState();{std::lock_guard<std::mutex> lock(irMutex);juce::ValueTree assets("IR_ASSETS");assets.setProperty("a",irPaths[0],nullptr);assets.setProperty("b",irPaths[1],nullptr);for(auto& path:irLibrary){juce::ValueTree item("FILE");item.setProperty("path",path,nullptr);assets.appendChild(item,nullptr);}juce::ValueTree fav("FAVOURITES");for(auto& key:favouriteKeys){juce::ValueTree item("FAV");item.setProperty("key",key,nullptr);fav.appendChild(item,nullptr);}root.appendChild(fav,nullptr);root.appendChild(assets,nullptr);root.setProperty("factoryProgram",factoryProgram.load(),nullptr);}root.setProperty("reduced",reduced.load(),nullptr);root.setProperty("lighter",lighter.load(),nullptr);juce::ValueTree maps("MIDI");auto snap=midi.snapshot();for(size_t i=0;i<count;++i)maps.setProperty(juce::Identifier(specs[i].id),juce::String::toHexString(juce::int64(snap[i])),nullptr);
 root.appendChild(maps,nullptr);if(savedPreset.isValid()){juce::ValueTree p("USER_PRESET");p.appendChild(savedPreset.createCopy(),nullptr);root.appendChild(p,nullptr);}if(auto xml=root.createXml())copyXmlToBinary(*xml,dest);
}
bool Processor::importPresetData(const juce::MemoryBlock& data){if(data.getSize()>16*1024*1024)return false;auto xml=getXmlFromBinary(data.getData(),int(data.getSize()));if(!xml||!xml->hasTagName("EVASION"))return false;setStateInformation(data.getData(),int(data.getSize()));return true;}
void Processor::setStateInformation(const void* data,int size){
 if(auto xml=getXmlFromBinary(data,size)){auto root=juce::ValueTree::fromXml(*xml);if(!root.hasType("EVASION"))return;factoryProgram.store(int(root.getProperty("factoryProgram",-1)));root.removeProperty("factoryProgram",nullptr);auto fav=root.getChildWithName("FAVOURITES");auto assets=root.getChildWithName("IR_ASSETS");{std::lock_guard<std::mutex> lock(irMutex);irPaths[0]=assets.getProperty("a",juce::String()).toString();irPaths[1]=assets.getProperty("b",juce::String()).toString();for(auto& rev:irRevision)rev.fetch_add(1);favouriteKeys=readGlobalFavourites();for(int i=0;i<fav.getNumChildren();++i)favouriteKeys.addIfNotAlreadyThere(fav.getChild(i).getProperty("key").toString());irLibrary.clear();for(int i=0;i<assets.getNumChildren();++i)irLibrary.addIfNotAlreadyThere(assets.getChild(i).getProperty("path").toString());}if(fav.isValid())root.removeChild(fav,nullptr);if(assets.isValid())root.removeChild(assets,nullptr);reduced.store(bool(root.getProperty("reduced",false)));lighter.store(bool(root.getProperty("lighter",false)));auto maps=root.getChildWithName("MIDI");evasion::MidiLearn<count>::Snapshot snap{};if(maps.isValid()){for(size_t i=0;i<count;++i)snap[i]=uint64_t(maps.getProperty(juce::Identifier(specs[i].id)).toString().getHexValue64());root.removeChild(maps,nullptr);}midi.restore(snap);auto user=root.getChildWithName("USER_PRESET");savedPreset=user.isValid()&&user.getNumChildren()>0?user.getChild(0).createCopy():juce::ValueTree{};if(user.isValid())root.removeChild(user,nullptr);root.removeProperty("reduced",nullptr);root.removeProperty("lighter",nullptr);state.replaceState(root);}
}
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ec::Processor();}
