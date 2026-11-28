#include "Processor.hpp"
#include "Editor.hpp"
namespace ec {
juce::AudioProcessorValueTreeState::ParameterLayout Processor::layout(){
 juce::AudioProcessorValueTreeState::ParameterLayout l;
 for(auto& s:specs){juce::ParameterID id{s.id,1};if(s.step==1&&s.min==0&&s.max==1)l.add(std::make_unique<juce::AudioParameterBool>(id,s.name,s.def!=0));else l.add(std::make_unique<juce::AudioParameterFloat>(id,s.name,juce::NormalisableRange<float>(s.min,s.max,s.step),s.def));}
 return l;
}
Processor::Processor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"EVASION",layout()){
 for(size_t i=0;i<count;++i){values[i]=state.getRawParameterValue(specs[i].id);parameters[i]=state.getParameter(specs[i].id);}
}
bool Processor::isBusesLayoutSupported(const BusesLayout& l)const{
 auto in=l.getMainInputChannelSet(),out=l.getMainOutputChannelSet();return out==juce::AudioChannelSet::stereo()&&(in==out||in==juce::AudioChannelSet::mono());
}
void Processor::Path::prepare(double sr,int id){clearQueues();conv=std::make_unique<evasion::TrueStereoConvolver>();conv->prepare(makeIR(sr,id),128);fadeSamples=std::max(1,int(sr*.05));delay.assign(size_t(std::ceil(sr*.5))+3,{0,0});pos=0;delaySmooth=0;lp={};}
std::array<float,2> Processor::Path::run(float l,float r,float ds,float damping,float width,float gain,float pan,float mute,float smooth){
 delaySmooth+=smooth*(ds-delaySmooth);
 delay[pos]={l,r};
 float rd=float(pos)-juce::jlimit(0.f,float(delay.size()-2),delaySmooth);if(rd<0)rd+=float(delay.size());
 auto i=size_t(rd),j=(i+1)%delay.size();float f=rd-float(i);
 float dl=delay[i][0]+f*(delay[j][0]-delay[i][0]),dr=delay[i][1]+f*(delay[j][1]-delay[i][1]);
 if(!incoming&&retired.load(std::memory_order_acquire)==nullptr){if(auto* next=pending.exchange(nullptr,std::memory_order_acq_rel)){incoming.reset(next);warmup=128;transition=0;}}
 auto wet=conv->process(dl,dr);
 if(incoming){auto nw=incoming->process(dl,dr);if(warmup>0)--warmup;else{float t=float(++transition)/float(fadeSamples);for(size_t ch=0;ch<2;++ch)wet[ch]+=t*(nw[ch]-wet[ch]);if(transition>=fadeSamples){retired.store(conv.release(),std::memory_order_release);conv=std::move(incoming);transition=0;}}}
 pos=(pos+1)%delay.size();
 for(size_t c=0;c<2;++c){lp[c]+=damping*(wet[c]-lp[c]);wet[c]=lp[c];}
 float mid=(wet[0]+wet[1])*.5f,side=(wet[0]-wet[1])*.5f*width;
 return {(mid+side)*gain*(1-std::max(0.f,pan))*(1-mute),(mid-side)*gain*(1+std::min(0.f,pan))*(1-mute)};
}
void Processor::prepareToPlay(double sr,int){ready=false;stopIRWorker();rate=sr;for(int i=0;i<2;++i)engines[size_t(i)].prepare(sr,i);dry={};cursor=0;low={};envelope=0;gateGain=1;smooth=float(1-std::exp(-1/(.02*sr)));for(size_t i=0;i<count;++i)smoothed[i]=values[i]->load();for(size_t e=0;e<2;++e)engines[e].delaySmooth=smoothed[e*6]*float(sr*.001);setLatencySamples(128);for(int e=0;e<2;++e){try{auto source=sourceFor(e,irPath(e),sr);auto edited=evasion::transformIR(source.ir,source.rate,sr,editFor(e));engines[size_t(e)].conv->prepare(edited,128);std::lock_guard<std::mutex> lock(irMutex);irViews[size_t(e)]=makeView(source,edited,sr);}catch(const std::exception& ex){auto source=sourceFor(e,{},sr);std::lock_guard<std::mutex> lock(irMutex);irViews[size_t(e)]=makeView(source,source.ir,sr);irViews[size_t(e)].status=ex.what();}}ready=true;stopWorker.store(false);irWorker=std::thread([this]{runIRWorker();});}
void Processor::process(juce::AudioBuffer<float>& b,juce::MidiBuffer& messages,bool bypassed){
 juce::ScopedNoDenormals noDenormals;
 if(!ready||b.getNumChannels()<2)return;
 for(const auto metadata:messages){auto m=metadata.getMessage();if(m.isController())midi.onCC(m.getChannel(),m.getControllerNumber(),m.getControllerValue(),[this](size_t i,float v)noexcept{parameters[i]->setValueNotifyingHost(v);});}
 messages.clear();
 std::array<float,count> target{};for(size_t i=0;i<count;++i)target[i]=values[i]->load();if(bypassed)target[17]=1;
 auto* left=b.getWritePointer(0);auto* right=b.getWritePointer(1);bool mono=getTotalNumInputChannels()==1;float peakL=0,peakR=0;
 const auto coef=[this](float hz){return float(1-std::exp(-juce::MathConstants<double>::twoPi*std::min(double(hz),rate*.45)/rate));};
 const auto timeCoef=[this](float ms){return float(1-std::exp(-1/(rate*.001*std::max(1.f,ms))));};
 float dampA=coef(target[1]),dampB=coef(target[7]),hp=coef(target[18]),att=timeCoef(target[22]),rel=timeCoef(target[23]),gateRel=timeCoef(target[26]),duckThreshold=db(target[20]),gateThreshold=db(target[25]);
 for(int n=0;n<b.getNumSamples();++n){
  for(size_t i=0;i<count;++i)smoothed[i]+=smooth*(target[i]-smoothed[i]);
  auto& s=smoothed;float rawL=left[n],rawR=mono?rawL:right[n];
  auto drySignal=dry[cursor];dry[cursor]={rawL,rawR};cursor=(cursor+1)%dry.size();
  float l=rawL*db(s[14]),r=rawR*db(s[14]);
  auto a=engines[0].run(l,r,s[0]*float(rate*.001),dampA,s[2]*.01f,db(s[3]),s[4]*.01f,s[5],smooth);
  auto z=engines[1].run(l,r,s[6]*float(rate*.001),dampB,s[8]*.01f,db(s[9]),s[10]*.01f,s[11],smooth);
  float detector=std::max(std::abs(l),std::abs(r));envelope+=(detector>envelope?att:rel)*(detector-envelope);
  float comp=std::pow(std::max(1.f,envelope/std::max(duckThreshold,1e-9f)),1.f/std::max(1.f,s[21])-1.f);
  float duckGain=1-s[19]*.01f*(1-comp);float gateTarget=envelope>=gateThreshold?1.f:0.f;gateGain+=(gateTarget>gateGain?att:gateRel)*(gateTarget-gateGain);
  float dynamic=duckGain*(1-s[24]*(1-gateGain)),m=s[12]*.01f,mix=s[13]*.01f,wetSolo=s[16],outGain=db(s[15]),inGain=db(s[14]);
  std::array<float,2> out{};
  for(size_t c=0;c<2;++c){float wet=(a[c]*(1-m)+z[c]*m);low[c]+=hp*(wet-low[c]);wet=(wet-low[c])*dynamic;float active=((1-wetSolo)*(1-mix)*drySignal[c]*inGain+(mix+(1-mix)*wetSolo)*wet)*outGain;out[c]=active*(1-s[17])+drySignal[c]*s[17];}
  left[n]=out[0];right[n]=out[1];peakL=std::max(peakL,std::abs(out[0]));peakR=std::max(peakR,std::abs(out[1]));
 }
 outputL.store(peakL);outputR.store(peakR);
}
Processor::~Processor(){stopIRWorker();}
void Processor::releaseResources(){ready=false;stopIRWorker();}
void Processor::stopIRWorker(){stopWorker.store(true);if(irWorker.joinable())irWorker.join();}
juce::String Processor::irPath(int e)const{std::lock_guard<std::mutex> lock(irMutex);return irPaths[size_t(e)];}
IRView Processor::irView(int e)const{std::lock_guard<std::mutex> lock(irMutex);return irViews[size_t(e)];}
juce::StringArray Processor::library()const{std::lock_guard<std::mutex> lock(irMutex);return irLibrary;}
void Processor::requestIR(int e,const juce::String& path){std::lock_guard<std::mutex> lock(irMutex);irPaths[size_t(e)]=path;irRevision[size_t(e)].fetch_add(1);if(path.isNotEmpty())irLibrary.addIfNotAlreadyThere(path);irViews[size_t(e)].status="Loading / preparing";}
IRSource Processor::sourceFor(int e,const juce::String& path,double sr)const{if(path.isNotEmpty())return loadIR(path);return {makeIR(sr,e),sr,e==0?"Modern Room":"Glass Hall"};}
evasion::IREdit Processor::editFor(int e)const{size_t i=27+size_t(e)*9;evasion::IREdit x;x.size=values[i]->load();x.decay=values[i+1]->load();x.start=values[i+2]->load();x.end=values[i+3]->load();x.fadeIn=values[i+4]->load();x.fadeOut=values[i+5]->load();x.earlyLate=values[i+6]->load();x.reverse=values[i+7]->load()>.5f;x.normalize=values[i+8]->load()>.5f;return x;}
void Processor::runIRWorker(){
 std::array<juce::String,2> lastPath;std::array<std::array<float,9>,2> last{};for(auto& v:last)v.fill(-9999);
 std::array<IRSource,2> sources;std::array<bool,2> cached{};std::array<unsigned,2> revision{};
 while(!stopWorker.load()){
  for(int e=0;e<2&&!stopWorker.load();++e){size_t k=size_t(e);auto& engine=engines[k];delete engine.retired.exchange(nullptr,std::memory_order_acq_rel);
   auto path=irPath(e);std::array<float,9> edit{};for(size_t j=0;j<9;++j)edit[j]=values[27+k*9+j]->load();
   auto rev=irRevision[k].load();if(last[k]==edit&&lastPath[k]==path&&revision[k]==rev)continue;
   bool changed=path!=lastPath[k]||revision[k]!=rev;last[k]=edit;lastPath[k]=path;revision[k]=rev;
   if(changed)cached[k]=false;
   try{if(!cached[k]){sources[k]=sourceFor(e,path,rate);cached[k]=true;}
    evasion::IREdit x{edit[0],edit[1],edit[2],edit[3],edit[4],edit[5],edit[6],edit[7]>.5f,edit[8]>.5f};
    auto edited=evasion::transformIR(sources[k].ir,sources[k].rate,rate,x);
    auto next=std::make_unique<evasion::TrueStereoConvolver>();next->prepare(edited,128);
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
 auto root=state.copyState();{std::lock_guard<std::mutex> lock(irMutex);juce::ValueTree assets("IR_ASSETS");assets.setProperty("a",irPaths[0],nullptr);assets.setProperty("b",irPaths[1],nullptr);for(auto& path:irLibrary){juce::ValueTree item("FILE");item.setProperty("path",path,nullptr);assets.appendChild(item,nullptr);}root.appendChild(assets,nullptr);}root.setProperty("reduced",reduced.load(),nullptr);root.setProperty("lighter",lighter.load(),nullptr);juce::ValueTree maps("MIDI");auto snap=midi.snapshot();for(size_t i=0;i<count;++i)maps.setProperty(juce::Identifier(specs[i].id),juce::String::toHexString(juce::int64(snap[i])),nullptr);
 root.appendChild(maps,nullptr);if(savedPreset.isValid()){juce::ValueTree p("USER_PRESET");p.appendChild(savedPreset.createCopy(),nullptr);root.appendChild(p,nullptr);}if(auto xml=root.createXml())copyXmlToBinary(*xml,dest);
}
void Processor::setStateInformation(const void* data,int size){
 if(auto xml=getXmlFromBinary(data,size)){auto root=juce::ValueTree::fromXml(*xml);if(!root.hasType("EVASION"))return;auto assets=root.getChildWithName("IR_ASSETS");{std::lock_guard<std::mutex> lock(irMutex);irPaths[0]=assets.getProperty("a",juce::String()).toString();irPaths[1]=assets.getProperty("b",juce::String()).toString();for(auto& rev:irRevision)rev.fetch_add(1);irLibrary.clear();for(int i=0;i<assets.getNumChildren();++i)irLibrary.addIfNotAlreadyThere(assets.getChild(i).getProperty("path").toString());}if(assets.isValid())root.removeChild(assets,nullptr);reduced.store(bool(root.getProperty("reduced",false)));lighter.store(bool(root.getProperty("lighter",false)));auto maps=root.getChildWithName("MIDI");evasion::MidiLearn<count>::Snapshot snap{};if(maps.isValid()){for(size_t i=0;i<count;++i)snap[i]=uint64_t(maps.getProperty(juce::Identifier(specs[i].id)).toString().getHexValue64());root.removeChild(maps,nullptr);}midi.restore(snap);auto user=root.getChildWithName("USER_PRESET");savedPreset=user.isValid()&&user.getNumChildren()>0?user.getChild(0).createCopy():juce::ValueTree{};if(user.isValid())root.removeChild(user,nullptr);root.removeProperty("reduced",nullptr);root.removeProperty("lighter",nullptr);state.replaceState(root);}
}
juce::AudioProcessorEditor* Processor::createEditor(){return new Editor(*this);}
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new ec::Processor();}
