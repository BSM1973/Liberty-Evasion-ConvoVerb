#include "Editor.hpp"
#include "VisualMath.hpp"
#include "Localization.hpp"
namespace ec {
namespace {
const juce::Colour bg(0xff0c151d),panel(0xff141f29),edge(0xff2c414f),cyan(0xff72d7e8),muted(0xff8ca7b7),white(0xffd6e6ee),violet(0xffbaa8ef);
struct Skin final:juce::LookAndFeel_V4{
 Skin(){setColour(juce::Slider::textBoxTextColourId,white);setColour(juce::Slider::textBoxBackgroundColourId,bg);setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);setColour(juce::Slider::trackColourId,cyan);setColour(juce::Slider::thumbColourId,white);setColour(juce::TextButton::buttonColourId,panel);setColour(juce::TextButton::buttonOnColourId,edge);setColour(juce::TextButton::textColourOffId,white);setColour(juce::TextButton::textColourOnId,cyan);setColour(juce::ToggleButton::textColourId,white);setColour(juce::ToggleButton::tickColourId,cyan);setColour(juce::ToggleButton::tickDisabledColourId,muted);setColour(juce::PopupMenu::backgroundColourId,panel);setColour(juce::PopupMenu::textColourId,white);}
 void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float start,float end,juce::Slider&)override{
  auto r=juce::Rectangle<float>(float(x),float(y),float(w),float(h)).reduced(9);float rad=std::min(r.getWidth(),r.getHeight())*.5f;auto c=r.getCentre();auto circle=juce::Rectangle<float>(rad*2,rad*2).withCentre(c);g.setColour(juce::Colour(0xff101920));g.fillEllipse(circle.expanded(3));g.setColour(edge);g.drawEllipse(circle,2);g.setGradientFill(juce::ColourGradient(juce::Colour(0xff34434c),c.x,c.y-rad,juce::Colour(0xff131b23),c.x,c.y+rad,false));g.fillEllipse(circle.reduced(7));g.setGradientFill(juce::ColourGradient(juce::Colour(0xff53616a),c.x,c.y-rad,juce::Colour(0xff202c35),c.x,c.y+rad,false));g.drawEllipse(circle.reduced(9),1.5f);g.setColour(juce::Colour(0xff495965));g.drawEllipse(circle.reduced(7),1);juce::Path track;track.addCentredArc(c.x,c.y,rad-2,rad-2,0,start,end,true);g.setColour(edge);g.strokePath(track,juce::PathStrokeType(3));juce::Path active;active.addCentredArc(c.x,c.y,rad-2,rad-2,0,start,start+pos*(end-start),true);g.setColour(cyan);g.strokePath(active,juce::PathStrokeType(3));for(int tick=0;tick<=10;++tick){float angle=start+(end-start)*tick/10.f;auto v=juce::Point<float>(std::sin(angle),-std::cos(angle));g.setColour(muted.withAlpha(.28f));g.drawLine(c.x+v.x*(rad+1),c.y+v.y*(rad+1),c.x+v.x*(rad+4),c.y+v.y*(rad+4),1);}
  g.setColour(cyan);float a=start+pos*(end-start);auto p=c+juce::Point<float>(std::sin(a),-std::cos(a))*(rad-13);g.drawLine(c.x+(p.x-c.x)*.68f,c.y+(p.y-c.y)*.68f,p.x,p.y,2);
 }
};
template<class Base> class LearnControl final:public Base{
 Processor& p;size_t ix;
public:
 LearnControl(Processor& processor,size_t index):p(processor),ix(index){}
 void mouseDown(const juce::MouseEvent& e)override{
  if(e.mods.isPopupMenu()){juce::PopupMenu menu;menu.addSectionHeader(localized(juce::String(specs[ix].name),p.english.load()));menu.addItem(1,localized("MIDI Learn",p.english.load()));menu.addItem(2,localized("Remove MIDI assignment",p.english.load()));menu.addItem(3,localized("Cancel MIDI Learn",p.english.load()));menu.addSeparator();menu.addItem(4,localized("Reset parameter",p.english.load()));auto safe=juce::Component::SafePointer<LearnControl<Base>>(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),[safe](int result){if(auto* self=safe.getComponent()){if(result==1)self->p.midi.arm(self->ix);if(result==2)self->p.midi.clear(self->ix);if(result==3)self->p.midi.cancel();if(result==4)if(auto* q=self->p.state.getParameter(specs[self->ix].id)){q->beginChangeGesture();q->setValueNotifyingHost(q->getDefaultValue());q->endChangeGesture();}}});return;}Base::mouseDown(e);
 }
};
void drawLabel(juce::Graphics& g,const juce::String& s,juce::Rectangle<int> r,float size=13,juce::Colour c=muted,juce::Justification j=juce::Justification::centredLeft){g.setColour(c);g.setFont(juce::Font(juce::FontOptions(size)));g.drawFittedText(s,r,j,1);}
void frame(juce::Graphics& g,juce::Rectangle<int> r,juce::Colour fill=panel){g.setColour(fill);g.fillRoundedRectangle(r.toFloat(),7);g.setColour(edge);g.drawRoundedRectangle(r.toFloat(),7,1.3f);}
}
class Editor::Surface final:public juce::Component,public juce::FileDragAndDropTarget,private juce::Timer{
 Processor& p;Skin skin;
 juce::ComboBox language;
 juce::String tr(const juce::String& s)const{return localized(s,p.english.load());}
 void label(juce::Graphics& g,const juce::String& s,juce::Rectangle<int> r,float size=13,juce::Colour col=muted,juce::Justification j=juce::Justification::centredLeft){drawLabel(g,tr(s),r,size,col,j);}
 void applyLanguage(){for(auto& b:nav)if(b.get()!=presetButton&&b.get()!=waveSwitch&&b->getName().isNotEmpty())b->setButtonText(tr(b->getName()));if(waveSwitch)waveSwitch->setButtonText(tr(showEdited?"EDITED":"SOURCE"));updatePresetName(presetName);search.setTextToShowWhenEmpty(tr("Search names or categories"),muted);spaceSearch.setTextToShowWhenEmpty(tr("Search spaces"),muted);onlyFav.setButtonText(tr("Favorites only"));int selectedCategory=spaceCategory.getSelectedId();spaceCategory.clear(juce::dontSendNotification);spaceCategory.addItem(tr("All spaces"),1);juce::StringArray cats;for(auto& item:evasion::spaces)cats.addIfNotAlreadyThere(item.category);for(int i=0;i<cats.size();++i)spaceCategory.addItem(tr(cats[i]),i+2);spaceCategory.setSelectedId(std::max(1,selectedCategory),juce::dontSendNotification);rebuild();updateSpaces();}
 std::vector<std::unique_ptr<juce::Slider>> sliders;
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderLinks;
 std::vector<std::unique_ptr<juce::ToggleButton>> switches;
 std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> switchLinks;
 std::vector<std::unique_ptr<juce::TextButton>> nav,modalButtons;
 std::vector<std::pair<juce::Rectangle<int>,juce::String>> captions;
 int engine=0,tab=0,modal=0,compare=0,creativePage=0;
 std::array<juce::TextButton*,3> creativeNav{};
 juce::ValueTree compareStates[2];
 juce::String presetName="Custom settings";
 IRView preview[2];AnalysisView measured;std::unique_ptr<juce::FileChooser> chooser;
 juce::TextEditor search,spaceSearch;
 juce::ComboBox spaceCategory;
 std::array<juce::TextButton*,5> spaceRows{};
 std::vector<int> spaceFiltered;
 int spacePage=0;bool showEdited=false;
 juce::TextButton* waveSwitch=nullptr;juce::TextButton* eqGraphButton=nullptr;
 juce::String lastSpacePath;
 juce::RangedAudioParameter* eqFreq=nullptr;juce::RangedAudioParameter* eqGain=nullptr;
 float visualTime=0;
 void updateSpaces(bool reset=false){if(reset)spacePage=0;spaceFiltered.clear();auto q=spaceSearch.getText().trim();for(int i=0;i<int(evasion::spaceCount);++i){auto& v=evasion::spaces[i];if(spaceCategory.getSelectedId()>1&&spaceCategory.getText()!=tr(v.category))continue;if(q.isNotEmpty()&&!juce::String(v.name).containsIgnoreCase(q)&&!tr(v.category).containsIgnoreCase(q)&&!juce::String(v.category).containsIgnoreCase(q))continue;spaceFiltered.push_back(i);}spacePage=juce::jlimit(0,std::max(0,(int(spaceFiltered.size())-1)/5),spacePage);for(int j=0;j<5;++j)if(auto* row=spaceRows[size_t(j)]){int k=spacePage*5+j;bool valid=k<int(spaceFiltered.size());row->setEnabled(valid);row->setVisible(valid&&!modal);if(valid){int id=spaceFiltered[size_t(k)];row->setButtonText(juce::String(evasion::spaces[id].name));row->setToggleState(p.irPath(engine)=="factory:"+juce::String(id),juce::dontSendNotification);}}repaint();}

 juce::ComboBox category;
 juce::ToggleButton onlyFav{"Favorites only"};
 std::array<juce::TextButton*,8> rows{};
 std::vector<int> filtered;
 int page=0,selected=-1;
 juce::TextButton* pageLabel=nullptr;
 juce::TextButton* favoriteButton=nullptr;
 juce::String fileStatus;
 int shownProgram=-2;
 bool isLibraryModal()const{return modal==1||modal==3;}
 juce::String entryName(int id)const{return modal==1?juce::String(evasion::presets[id].name):juce::String(evasion::spaces[id].name);}
 juce::String entryCategory(int id)const{return modal==1?juce::String(evasion::presets[id].category):juce::String(evasion::spaces[id].category);}
 juce::String entryKey(int id)const{return juce::String(modal==1?"preset:":"factory:")+juce::String(id);}
 void refreshLibrary(bool resetPage=false){
  if(!isLibraryModal())return;if(resetPage)page=0;filtered.clear();
  auto query=search.getText().trim();auto cat=category.getText();
  int total=modal==1?int(evasion::presetCount):int(evasion::spaceCount);
  for(int i=0;i<total;++i){if(category.getSelectedId()>1&&tr(entryCategory(i))!=cat)continue;if(query.isNotEmpty()&&!entryName(i).containsIgnoreCase(query)&&!entryCategory(i).containsIgnoreCase(query)&&!tr(entryCategory(i)).containsIgnoreCase(query))continue;if(onlyFav.getToggleState()&&!p.isFavourite(entryKey(i)))continue;filtered.push_back(i);}
  page=juce::jlimit(0,std::max(0,(int(filtered.size())-1)/8),page);
  for(int i=0;i<8;++i){int pos=page*8+i;auto* b=rows[size_t(i)];if(!b)continue;bool valid=pos<int(filtered.size());b->setEnabled(valid);b->setVisible(valid);if(valid){int id=filtered[size_t(pos)];b->setButtonText((p.isFavourite(entryKey(id))?"Fav  ":"    ")+entryName(id)+"   /   "+tr(entryCategory(id)));b->setToggleState(id==selected,juce::dontSendNotification);}}
  if(pageLabel)pageLabel->setButtonText(juce::String(int(filtered.size()))+tr(" results  |  ")+juce::String(page+1)+"/"+juce::String(std::max(1,(int(filtered.size())+7)/8)));
  if(favoriteButton){favoriteButton->setEnabled(selected>=0);favoriteButton->setButtonText(tr(selected>=0&&p.isFavourite(entryKey(selected))?"Remove favorite":"Add favorite"));}
  repaint();
 }
 void loadEntry(int id){selected=id;if(modal==1){p.applyFactoryPreset(id);updatePresetName(evasion::presets[id].name);shownProgram=id;}else{p.selectSpace(engine,id);}refreshLibrary();}
 void presetStep(int delta){int current=p.selectedFactory();int next=current<0?(delta>0?0:99):(current+delta+100)%100;p.applyFactoryPreset(next);updatePresetName(evasion::presets[next].name);shownProgram=next;}
 void presetFile(bool save){
  chooser=std::make_unique<juce::FileChooser>(tr(save?"Export Evasion preset":"Import Evasion preset"),juce::File{},"*.evpreset");
  juce::Component::SafePointer<Surface> safe(this);
  chooser->launchAsync((save?juce::FileBrowserComponent::saveMode:juce::FileBrowserComponent::openMode)|juce::FileBrowserComponent::canSelectFiles|(save?juce::FileBrowserComponent::warnAboutOverwriting:0),[safe,save](const juce::FileChooser& fc){
   if(!safe)return;auto f=fc.getResult();if(f==juce::File{})return;
   if(save){f=f.withFileExtension(".evpreset");juce::MemoryBlock data;safe->p.getStateInformation(data);safe->fileStatus=f.replaceWithData(data.getData(),data.getSize())?"Preset exported":"Preset export failed";}
   else{juce::MemoryBlock data;if(f.getSize()>16*1024*1024||!f.loadFileAsData(data)){safe->fileStatus="Cannot read preset";return;}if(!safe->p.importPresetData(data)){safe->fileStatus="Invalid Evasion preset";return;}safe->shownProgram=-2;safe->fileStatus="Preset imported (linked IRs must exist)";}
   safe->repaint();
  });
 }
 void exportIR(){int e=engine;chooser=std::make_unique<juce::FileChooser>(tr("Export edited IR (4-channel WAV)"),juce::File{},"*.wav");juce::Component::SafePointer<Surface> safe(this);chooser->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,[safe,e](const juce::FileChooser& fc){if(safe&&fc.getResult()!=juce::File{}){safe->p.requestIRExport(e,fc.getResult().withFileExtension(".wav").getFullPathName());safe->fileStatus="Export requested";}});}
 int dragMarker=-1;
 juce::RangedAudioParameter* markerParameter=nullptr;
 void chooseIR(){int selected=engine;chooser=std::make_unique<juce::FileChooser>(tr("Import impulse response"),juce::File{},"*.wav;*.aif;*.aiff");juce::Component::SafePointer<Surface> safe(this);chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[safe,selected](const juce::FileChooser& fc){if(safe&&fc.getResult().existsAsFile())safe->p.requestIR(selected,fc.getResult().getFullPathName());});}
 void browseIR(){juce::PopupMenu menu;menu.addItem(1,localized("Import / relink WAV or AIFF...",p.english.load()));menu.addItem(2,localized("Original procedural space",p.english.load()));auto paths=p.library();for(int i=0;i<paths.size();++i)menu.addItem(100+i,juce::File(paths[i]).getFileName());int selected=engine;juce::Component::SafePointer<Surface> safe(this);menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),[safe,selected,paths](int result){if(!safe)return;if(result==1){safe->chooseIR();}else if(result==2)safe->p.requestIR(selected,{});else if(result>=100&&result-100<paths.size())safe->p.requestIR(selected,paths[result-100]);});}
 void updateMarker(int x){if(!markerParameter)return;float percent=juce::jlimit(0.f,100.f,(x-366)*100.f/704.f);auto prefix=engine==0?"a_":"b_";if(dragMarker==0)percent=std::min(percent,p.value(juce::String(prefix)+"end")-.1f);else percent=std::max(percent,p.value(juce::String(prefix)+"start")+.1f);markerParameter->setValueNotifyingHost(juce::jlimit(0.f,1.f,markerParameter->convertTo0to1(percent)));}
 float peak[2]{};
 juce::TextButton* presetButton=nullptr;
 juce::TextButton* addButton(std::vector<std::unique_ptr<juce::TextButton>>& list,const juce::String& name,juce::Rectangle<int> r,std::function<void()> callback){
  auto b=std::make_unique<juce::TextButton>(tr(name));b->setName(name);b->setBounds(r);b->onClick=std::move(callback);auto* raw=b.get();addAndMakeVisible(*b);list.push_back(std::move(b));return raw;
 }
 void slider(int i,juce::Rectangle<int> r,bool rotary=false,const juce::String& alias={}){
  auto s=std::make_unique<LearnControl<juce::Slider>>(p,size_t(i));auto& sp=specs[i];
  s->setSliderStyle(rotary?juce::Slider::RotaryHorizontalVerticalDrag:juce::Slider::LinearHorizontal);
  s->setTextBoxStyle(rotary?juce::Slider::TextBoxBelow:juce::Slider::TextBoxRight,false,(i==45||i==83||i==85||i==87||i==89)?130:78,22);
  if(i==45){s->textFromValueFunction=[this](double v){const char* names[]={"Parallel","Serial","Stereo Split","Mid/Side","Frequency Split"};return tr(names[juce::jlimit(0,4,int(std::round(v)))]);};s->valueFromTextFunction=[this](const juce::String& v){const char* names[]={"Parallel","Serial","Stereo Split","Mid/Side","Frequency Split"};for(int j=0;j<5;++j)if(v.equalsIgnoreCase(names[j])||v.equalsIgnoreCase(tr(names[j])))return double(j);return double(juce::jlimit(0,4,v.getIntValue()));}; }
  if(i==83||i==85||i==87||i==89){const bool shape=i==83;
   auto display=[this,shape](int v)->juce::String{if(shape){const char* n[]={"Sine","Triangle","Saw","Square"};return tr(n[juce::jlimit(0,3,v)]);}const char* n[]={"1/1","1/2","1/4","1/8","1/16","1/32"};v=juce::jlimit(0,17,v);return juce::String(n[v/3])+tr(v%3==1?" Dotted":v%3==2?" Triplet":"");};
   s->textFromValueFunction=[display](double v){return display(int(std::round(v)));};s->valueFromTextFunction=[display,shape](const juce::String& v){for(int j=0;j<(shape?4:18);++j)if(v.equalsIgnoreCase(display(j)))return double(j);return double(juce::jlimit(0,shape?3:17,v.getIntValue()));};
  }
  s->setTextValueSuffix(sp.unit[0]?juce::String(" ")+sp.unit:juce::String());s->setDoubleClickReturnValue(true,sp.def);
  s->setBounds(r.withTrimmedTop(24).reduced(5,0));s->setTooltip(tr(sp.name)+tr(" | Right-click for MIDI Learn"));
  captions.emplace_back(r.removeFromTop(22),alias.isNotEmpty()?alias:juce::String(sp.name));addAndMakeVisible(*s);auto toText=s->textFromValueFunction;auto fromText=s->valueFromTextFunction;sliderLinks.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.state,sp.id,*s));if(i==45||i==83||i==85||i==87||i==89){s->textFromValueFunction=std::move(toText);s->valueFromTextFunction=std::move(fromText);s->updateText();}sliders.push_back(std::move(s));
 }
 void toggle(int i,juce::Rectangle<int> r,const juce::String& text){auto b=std::make_unique<LearnControl<juce::ToggleButton>>(p,size_t(i));b->setButtonText(tr(text));b->setBounds(r);addAndMakeVisible(*b);switchLinks.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.state,specs[i].id,*b));switches.push_back(std::move(b));}
 void setEngine(int e){engine=e;rebuild();updateSpaces();}
 void setTab(int t){tab=t;rebuild();}
 void rebuild(){
  if(eqGraphButton)eqGraphButton->setVisible(tab==1&&!modal);
  for(size_t i=0;i<creativeNav.size();++i)if(auto* b=creativeNav[i]){b->setVisible(tab==4&&!modal);b->setToggleState(int(i)==creativePage,juce::dontSendNotification);}
  sliderLinks.clear();switchLinks.clear();sliders.clear();switches.clear();captions.clear();const int e=engine*6;
  const int ir=27+engine*9;slider(ir+1,{1303,215,145,130},true,"DECAY");slider(ir,{1153,355,145,130},true,"SIZE");slider(e,{1153,215,145,130},true,"PRE-DELAY");slider(e+1,{1303,355,145,130},true,"DAMPING");slider(e+2,{1153,495,145,130},true,"WIDTH");slider(13,{1303,495,145,130},true,"MIX");slider(12,{475,589,490,55},false,"MORPH A / B");
  toggle(17,{1300,40,112,43},"Bypass");toggle(16,{1300,686,145,31},"Wet solo");
  if(tab==0){for(int i=0;i<4;++i)slider(ir+2+i,{42+i*356,740,338,90});slider(ir+6,{42,840,338,90});toggle(ir+7,{410,850,308,32},"Reverse impulse");toggle(ir+8,{410,889,308,32},"Normalize IR");}
  if(tab==1){int q=51+engine*11;for(int j=0;j<9;++j)slider(q+j,{42+(j%5)*284,740+(j/5)*100,266,90});slider(18,{1178,840,266,90},false,"Global low cut");}
  if(tab==2){for(int i=0;i<5;++i)slider(19+i,{42+i*284,740,266,90});slider(25,{42,840,266,90});slider(49,{326,840,266,90});slider(50,{610,840,266,90});slider(26,{894,840,266,90});toggle(24,{1183,846,260,32},"Reverb gate");toggle(48,{1183,881,260,32},"External sidechain");}
  if(tab==3){for(int i=0;i<2;++i){int start=i*6;slider(start+3,{42+i*711,740,220,90});slider(start+4,{279+i*711,740,220,90});slider(start+2,{516+i*711,740,220,90});int x=600+i*174;toggle(start+5,{x,839,168,28},i==0?"Mute A":"Mute B");toggle(60+i*11,{x,868,168,28},i==0?"Solo A":"Solo B");toggle(61+i*11,{x,897,168,28},i==0?"Polarity A":"Polarity B");}slider(45,{42,840,310,90},false,"Routing");slider(46,{362,840,226,90},false,"Split frequency");toggle(47,{940,840,245,32},"Phase-aware morph");slider(14,{940,876,245,62},false,"Input gain");slider(15,{1198,840,246,90},false,"Output gain");}
  if(tab==4){
   if(creativePage==0){toggle(73,{49,755,250,42},"Reverb Freeze");slider(74,{326,740,266,90});slider(75,{610,740,266,90});slider(76,{894,740,266,90});slider(77,{1178,740,266,90});slider(78,{42,840,266,90});slider(79,{326,840,266,90});slider(90,{610,840,266,90});slider(91,{894,840,266,90});slider(92,{1178,840,266,90});}
   if(creativePage==1){slider(80,{42,740,266,90});slider(81,{326,740,266,90});slider(82,{610,740,266,90});slider(83,{894,740,266,90});toggle(84,{1185,755,255,42},"Modulation sync");slider(85,{42,840,266,90});toggle(86,{332,854,250,42},"A Pre-delay sync");slider(87,{610,840,266,90});toggle(88,{900,854,250,42},"B Pre-delay sync");slider(89,{1178,840,266,90});}
   if(creativePage==2){slider(93,{42,740,338,90});slider(94,{398,740,338,90});slider(95,{754,740,338,90});slider(96,{1110,740,338,90});}
  }
  repaint();
 }
 void changeCompare(int to){if(to==compare)return;compareStates[compare]=p.state.copyState();if(compareStates[to].isValid())p.state.replaceState(compareStates[to].createCopy());else compareStates[to]=p.state.copyState();compare=to;repaint();}
 void updatePresetName(const juce::String& name){presetName=name;if(presetButton)presetButton->setButtonText(tr(name));}
 void closeModal(){search.setVisible(false);category.setVisible(false);onlyFav.setVisible(false);rows.fill(nullptr);pageLabel=nullptr;favoriteButton=nullptr;modalButtons.clear();modal=0;language.setVisible(true);spaceSearch.setVisible(true);spaceCategory.setVisible(true);for(auto& b:nav)b->setVisible(true);updateSpaces();for(auto& s:sliders)s->setVisible(true);for(auto& b:switches)b->setVisible(true);for(auto* b:creativeNav)if(b)b->setVisible(tab==4);if(eqGraphButton)eqGraphButton->setVisible(tab==1);repaint();}
 void openModal(int m){
  if(modal)closeModal();modal=m;language.setVisible(false);spaceSearch.setVisible(false);spaceCategory.setVisible(false);for(auto& b:nav)b->setVisible(false);for(auto& s:sliders)s->setVisible(false);for(auto& b:switches)b->setVisible(false);
  addButton(modalButtons,"Close",{1073,203,64,40},[this]{juce::Component::SafePointer<Surface> safe(this);juce::MessageManager::callAsync([safe]{if(safe)safe->closeModal();});});
  if(m==1||m==3){
   selected=m==1?p.selectedFactory():-1;page=0;fileStatus.clear();category.clear(juce::dontSendNotification);category.addItem(tr("All categories"),1);juce::StringArray cats;int total=m==1?int(evasion::presetCount):int(evasion::spaceCount);for(int i=0;i<total;++i)cats.addIfNotAlreadyThere(entryCategory(i));for(int i=0;i<cats.size();++i)category.addItem(tr(cats[i]),i+2);category.setSelectedId(1,juce::dontSendNotification);search.setText({},false);onlyFav.setToggleState(false,juce::dontSendNotification);search.setVisible(true);category.setVisible(true);onlyFav.setVisible(true);
   for(int i=0;i<8;++i){rows[size_t(i)]=addButton(modalButtons,"",{355,351+i*39,778,35},[this,i]{int pos=page*8+i;if(pos<int(filtered.size()))loadEntry(filtered[size_t(pos)]);});}
   addButton(modalButtons,"<",{355,670,47,36},[this]{--page;refreshLibrary();});
   pageLabel=addButton(modalButtons,"",{408,670,270,36},[]{});pageLabel->setEnabled(false);
   addButton(modalButtons,">",{684,670,47,36},[this]{++page;refreshLibrary();});
   favoriteButton=addButton(modalButtons,"Add favorite",{741,670,180,36},[this]{if(selected>=0){p.toggleFavourite(entryKey(selected));refreshLibrary();}});
   addButton(modalButtons,"Preview IR",{931,670,202,36},[this]{p.requestAudition(engine);fileStatus="Preview selected engine through host audio";repaint();});
   if(m==1){addButton(modalButtons,"Import preset",{355,716,180,36},[this]{presetFile(false);});addButton(modalButtons,"Export preset",{545,716,180,36},[this]{presetFile(true);});addButton(modalButtons,"Init",{735,716,110,36},[this]{p.resetParameters();p.requestIR(0,{});p.requestIR(1,{});updatePresetName("Init");selected=-1;refreshLibrary();});}
   else{addButton(modalButtons,"Export edited IR",{355,716,220,36},[this]{exportIR();});addButton(modalButtons,"Import user IR",{585,716,220,36},[this]{chooseIR();});}
   refreshLibrary();
  }
  else if(m==2){auto* a=addButton(modalButtons,"Reduced animation",{355,296,170,42},[this]{p.reduced.store(!p.reduced.load());startTimerHz(p.reduced.load()?8:30);});a->setClickingTogglesState(true);a->setToggleState(p.reduced.load(),juce::dontSendNotification);auto* b=addButton(modalButtons,"Lighter space view",{537,296,170,42},[this]{p.lighter.store(!p.lighter.load());repaint();});b->setClickingTogglesState(true);b->setToggleState(p.lighter.load(),juce::dontSendNotification);}
  repaint();
 }
 void timerCallback()override{if(!isShowing())return;auto activePath=p.irPath(engine);if(activePath!=lastSpacePath){lastSpacePath=activePath;updateSpaces();}visualTime+=p.reduced.load()?.125f:1.f/30.f;if(modal==4)measured=p.analysisView();auto idx=p.selectedFactory();if(idx!=shownProgram){shownProgram=idx;updatePresetName(idx>=0&&idx<int(evasion::presetCount)?juce::String(evasion::presets[idx].name):juce::String("Custom settings"));}preview[0]=p.irView(0);preview[1]=p.irView(1);peak[0]=std::max(p.outputL.load(),peak[0]*.87f);peak[1]=std::max(p.outputR.load(),peak[1]*.87f);repaint();}
 void waveform(juce::Graphics& g,juce::Rectangle<int> r){
  const auto& ir=showEdited?preview[engine].editedPeaks:preview[engine].peaks;g.setColour(edge);g.drawHorizontalLine(r.getCentreY(),float(r.getX()),float(r.getRight()));
  for(int t=0;t<=4;++t){float x=float(r.getX())+r.getWidth()*float(t)/4;g.setColour(edge.withAlpha(.55f));g.drawVerticalLine(int(x),float(r.getY()),float(r.getBottom()));}
  float maxV=.001f;for(float v:ir)maxV=std::max(maxV,std::abs(v));g.setColour(engine==0?cyan:violet);
  for(size_t i=0;i<ir.size();++i)if(ir[i]!=0){float x=r.getX()+r.getWidth()*float(i)/float(ir.size()-1),y=r.getCentreY()-ir[i]/maxV*r.getHeight()*.46f;g.drawLine(x,float(r.getCentreY()),x,y,1.5f);}
 }
public:
 void qualityLanguage(bool en){if(modal)closeModal();p.english.store(en);language.setSelectedId(en?2:1,juce::dontSendNotification);applyLanguage();}
 bool markerTargetClear(){return waveSwitch&&!waveSwitch->getBounds().intersects(juce::Rectangle<int>(350,472,738,64))&&getComponentAt(1070,480)==this&&getComponentAt(366,480)==this;}
 void selectQualityView(int view){preview[0]=p.irView(0);preview[1]=p.irView(1);if(modal)closeModal();if(view<4)setTab(view);else openModal(view==4?1:2);}
 bool isInterestedInFileDrag(const juce::StringArray& files)override{if(files.isEmpty()||modal)return false;auto ext=juce::File(files[0]).getFileExtension().toLowerCase();return ext==".wav"||ext==".aif"||ext==".aiff";}
 void filesDropped(const juce::StringArray& files,int,int)override{if(isInterestedInFileDrag(files))p.requestIR(engine,files[0]);}
 void mouseDown(const juce::MouseEvent& e)override{if(modal==5&&juce::Rectangle<int>(385,330,712,360).contains(e.getPosition())){int base=51+engine*11;float hz=float(20*std::pow(1000.,(e.x-385)/712.));int offsets[]={0,2,5,7};int k=0;double nearest=100;for(int i:offsets){double distance=std::abs(std::log(hz/std::max(20.f,p.value(specs[base+i].id))));if(distance<nearest){nearest=distance;k=i;}}eqFreq=p.state.getParameter(specs[base+k].id);eqGain=p.state.getParameter(specs[base+k+1].id);if(eqFreq)eqFreq->beginChangeGesture();if(eqGain)eqGain->beginChangeGesture();mouseDrag(e);return;}if(showEdited||modal||!juce::Rectangle<int>(350,472,738,64).contains(e.getPosition()))return;auto prefix=engine==0?"a_":"b_";float x=(e.x-366)*100.f/704.f;dragMarker=std::abs(x-p.value(juce::String(prefix)+"start"))<=std::abs(x-p.value(juce::String(prefix)+"end"))?0:1;markerParameter=p.state.getParameter(juce::String(prefix)+(dragMarker==0?"start":"end"));if(markerParameter){markerParameter->beginChangeGesture();updateMarker(e.x);}}
 void mouseDrag(const juce::MouseEvent& e)override{if(eqFreq&&eqGain){float hz=float(20*std::pow(1000.,juce::jlimit(0.,1.,(e.x-385)/712.)));float gain=juce::jlimit(-18.f,18.f,18.f-(e.y-330)*.1f);eqFreq->setValueNotifyingHost(juce::jlimit(0.f,1.f,eqFreq->convertTo0to1(hz)));eqGain->setValueNotifyingHost(juce::jlimit(0.f,1.f,eqGain->convertTo0to1(gain)));repaint();return;}updateMarker(e.x);}
 void mouseUp(const juce::MouseEvent&)override{if(eqFreq)eqFreq->endChangeGesture();if(eqGain)eqGain->endChangeGesture();eqFreq=eqGain=nullptr;if(markerParameter)markerParameter->endChangeGesture();markerParameter=nullptr;dragMarker=-1;}
 explicit Surface(Processor& processor):p(processor){
  setLookAndFeel(&skin);setSize(1492,991);
  language.setBounds(978,109,135,30);language.addItem(juce::String::fromUTF8("Fran\xc3\xa7" "ais"),1);language.addItem("English",2);language.setSelectedId(p.english.load()?2:1,juce::dontSendNotification);language.onChange=[this]{p.setLanguage(language.getSelectedId()==2);applyLanguage();};addAndMakeVisible(language);preview[0]=p.irView(0);preview[1]=p.irView(1);
  search.setBounds(355,290,308,42);search.setTextToShowWhenEmpty("Search names or categories",muted);search.setColour(juce::TextEditor::backgroundColourId,bg);search.setColour(juce::TextEditor::textColourId,white);search.onTextChange=[this]{refreshLibrary(true);};addChildComponent(search);
  category.setBounds(674,290,260,42);category.setColour(juce::ComboBox::backgroundColourId,bg);category.setColour(juce::ComboBox::textColourId,white);category.onChange=[this]{refreshLibrary(true);};addChildComponent(category);
  onlyFav.setBounds(944,290,184,42);onlyFav.onClick=[this]{refreshLibrary(true);};addChildComponent(onlyFav);
  presetButton=addButton(nav,"Custom settings   ",{445,44,584,41},[this]{openModal(1);});
  addButton(nav,"<",{1035,44,33,41},[this]{presetStep(-1);});
  addButton(nav,">",{1075,44,33,41},[this]{presetStep(1);});
  addButton(nav,"SAVE",{1115,44,65,41},[this]{presetFile(true);});
  addButton(nav,"A",{1213,41,36,40},[this]{changeCompare(0);});addButton(nav,"B",{1250,41,36,40},[this]{changeCompare(1);});
  addButton(nav,"SET",{1424,40,40,42},[this]{openModal(2);});
  addButton(nav,"A",{1355,172,46,33},[this]{setEngine(0);});addButton(nav,"B",{1402,172,46,33},[this]{setEngine(1);});
  spaceSearch.setBounds(39,235,251,37);spaceSearch.setTextToShowWhenEmpty("Search spaces",muted);spaceSearch.setColour(juce::TextEditor::backgroundColourId,bg);spaceSearch.setColour(juce::TextEditor::textColourId,white);spaceSearch.onTextChange=[this]{updateSpaces(true);};addAndMakeVisible(spaceSearch);
  spaceCategory.setBounds(39,281,251,32);spaceCategory.addItem("All spaces",1);juce::StringArray spaceCats;for(auto& item:evasion::spaces)spaceCats.addIfNotAlreadyThere(item.category);for(int i=0;i<spaceCats.size();++i)spaceCategory.addItem(spaceCats[i],i+2);spaceCategory.setSelectedId(1,juce::dontSendNotification);spaceCategory.onChange=[this]{updateSpaces(true);};addAndMakeVisible(spaceCategory);
  for(int j=0;j<5;++j)spaceRows[size_t(j)]=addButton(nav,"",{39,326+j*49,251,44},[this,j]{int k=spacePage*5+j;if(k<int(spaceFiltered.size())){p.selectSpace(engine,spaceFiltered[size_t(k)]);updateSpaces();}});
  addButton(nav,"<",{39,575,35,30},[this]{--spacePage;updateSpaces();});addButton(nav,"Catalog",{80,575,169,30},[this]{openModal(3);});addButton(nav,">",{255,575,35,30},[this]{++spacePage;updateSpaces();});
  addButton(nav,"User IR",{39,614,78,33},[this]{browseIR();});addButton(nav,"Import",{123,614,78,33},[this]{chooseIR();});addButton(nav,"Preview",{207,614,83,33},[this]{p.requestAudition(engine);});updateSpaces();
  waveSwitch=addButton(nav,"SOURCE",{645,536,160,22},[this]{showEdited=!showEdited;waveSwitch->setButtonText(tr(showEdited?"EDITED":"SOURCE"));repaint();});
  eqGraphButton=addButton(nav,"EQ GRAPH",{835,685,137,36},[this]{openModal(5);});
  for(int i=0;i<4;++i){const char* names[]={"IR EDIT","TONE","DYNAMICS","DUAL ENGINE"};addButton(nav,names[i],{42+i*115,680,113,46},[this,i]{setTab(i);});}
  addButton(nav,"ANALYZER",{519,680,155,46},[this]{openModal(4);});
  addButton(nav,"CREATIVE",{686,680,137,46},[this]{setTab(4);});
  const char* creativeNames[]={"SPACE","MOTION","ENVELOPE"};for(int j=0;j<3;++j)creativeNav[size_t(j)]=addButton(nav,creativeNames[j],{835+j*145,685,137,36},[this,j]{creativePage=j;rebuild();});
  applyLanguage();startTimerHz(p.reduced.load()?8:30);
 }
 ~Surface()override{stopTimer();sliderLinks.clear();switchLinks.clear();setLookAndFeel(nullptr);}
 void paint(juce::Graphics& g)override{
  g.fillAll(bg);g.setGradientFill(juce::ColourGradient(juce::Colour(0xff202b34),0,0,bg,0,108,false));g.fillRect(0,0,1492,106);
  label(g,"LIBERTY MUSIC SOFTWARE",{26,17,390,20},15,cyan);label(g,"EVASION",{25,40,188,49},36,white);label(g,"CONVOVERB",{210,50,220,38},21,muted);
  label(g,"PRESET",{445,13,250,24},13);label(g,"100 FACTORY PROGRAMS",{990,13,250,24},12);
  g.setColour(edge);g.drawHorizontalLine(105,0,1492);g.drawHorizontalLine(142,0,1492);
  label(g,"PARTITIONED FFT  |  TRUE-STEREO MATRIX",{25,108,950,32},12);label(g,"Beyond Space. Beyond Reality.",{1120,108,344,32},13,muted,juce::Justification::centredRight);
  frame(g,{25,158,279,506});frame(g,{322,158,795,282});frame(g,{322,450,795,114});frame(g,{322,575,795,84});frame(g,{1135,158,329,506});frame(g,{25,680,1439,268});
  label(g,"SPACE LIBRARY",{42,174,205,25},15,white);label(g,"ORIGINAL PROCEDURAL IRs",{42,202,245,22},11,cyan);
  label(g,"70",{255,174,30,25},13,cyan,juce::Justification::centred);
  const auto space=juce::Rectangle<int>(333,164,773,264);g.saveState();g.reduceClipRegion(space);
  auto center=juce::Point<float>(719,312);float intensity=juce::jlimit(.12f,.8f,.15f+(peak[0]+peak[1])*.35f+(p.lighter.load()?.15f:0.f));g.setColour((engine==0?cyan:violet).withAlpha(intensity*.24f));
  int family=-1;auto path=p.irPath(engine);if(path.startsWith("factory:")){int k=path.substring(8).getIntValue();if(k>=0&&k<int(evasion::spaceCount))family=evasion::spaces[k].family;}
  int spaceId=path.startsWith("factory:")?path.substring(8).getIntValue():-1;
  float variant=float((spaceId>=0?spaceId:2)%9),depth=.82f+variant*.025f;
  auto tint=engine==0?cyan:violet;
  g.setGradientFill(juce::ColourGradient(juce::Colour(0xff142b39),719,180,juce::Colour(0xff0b151e),719,427,false));g.fillRect(space);
  auto floor=juce::Point<float>(719,294);
  for(int j=0;j<13;++j){g.setColour(tint.withAlpha(.10f));g.drawLine(floor.x,floor.y,333+j*64.f,428,1);}
  for(int j=0;j<9;++j){float f=float(j)/8;g.drawHorizontalLine(int(294+134*f*f),333,1106);}
  if(family==4||family==2||family==3){for(int i=0;i<9;++i){float z=float(i)/9,ww=760*(1-z*depth),hh=255*(1-z*depth);juce::Path arch;arch.startNewSubPath(center.x-ww*.5f,center.y+hh*.5f);arch.lineTo(center.x-ww*.5f,center.y-hh*.12f);arch.quadraticTo(center.x-ww*.38f,center.y-hh*.72f,center.x,center.y-hh*.78f);arch.quadraticTo(center.x+ww*.38f,center.y-hh*.72f,center.x+ww*.5f,center.y-hh*.12f);arch.lineTo(center.x+ww*.5f,center.y+hh*.5f);g.setColour(tint.withAlpha(.09f+intensity*.14f));g.strokePath(arch,juce::PathStrokeType(4-z*2));}}
  else if(family==5||family==6||family==7||family==9){for(int i=0;i<13;++i){float z=float(i)/13;auto rect=juce::Rectangle<float>(740*(1-z*depth)+15,245*(1-z*depth)+8).withCentre(center);g.setColour(tint.withAlpha(.08f+intensity*.15f));g.drawEllipse(rect,2.2f);if(family==6)g.drawLine(rect.getX(),rect.getCentreY(),rect.getRight(),rect.getCentreY(),1);}}
  else {for(int i=0;i<8;++i){float z=float(i)/8;auto rect=juce::Rectangle<float>(760*(1-z*depth),260*(1-z*depth)).withCentre(center);g.setColour(tint.withAlpha(.06f+intensity*.13f));g.fillRect(rect.removeFromLeft(7+variant));g.drawRect(juce::Rectangle<float>(760*(1-z*depth),260*(1-z*depth)).withCentre(center),1.5f);}for(int i=0;i<12;++i){g.setColour(tint.withAlpha(.10f));g.fillRect(565+i*25.f,201.f,10.f+variant*.5f,118.f);}}
  if(!p.reduced.load()){for(int j=0;j<4;++j){float f=float(evasion::wrap01(visualTime*.4+j*.25));g.setColour(tint.withAlpha((1-f)*intensity*.36f));g.drawEllipse(juce::Rectangle<float>(30+720*f,12+190*f).withCentre(floor),1.4f);}}
  g.setGradientFill(juce::ColourGradient(juce::Colours::transparentBlack,0,294,juce::Colour(0xee0a141c),0,428,false));g.fillRect(333,294,773,134);
  g.restoreState();
  label(g,engine==0?"ENGINE A | FOUR-PATH FFT":"ENGINE B | FOUR-PATH FFT",{339,173,400,27},13,cyan);
  label(g,"ARTISTIC SPACE VIEW",{868,174,231,25},11,muted,juce::Justification::centredRight);
  auto& view=preview[engine];label(g,(p.irPath(engine).isEmpty()||p.irPath(engine).startsWith("factory:"))?"ORIGINAL PROCEDURAL COLLECTION":"MY IMPULSE RESPONSES",{344,331,590,25},12);label(g,view.name.isEmpty()?"Preparing response":view.name,{344,358,540,43},32,white);label(g,view.status,{344,402,730,24},13);label(g,juce::String(view.editedSeconds,2)+" s",{945,359,145,42},32,white,juce::Justification::centredRight);
  label(g,showEdited?"IMPULSE RESPONSE / EDITED":"IMPULSE RESPONSE / SOURCE WINDOW",{342,454,530,24},12,white);waveform(g,{366,483,704,51});label(g,"0 ms",{366,535,100,22},11);label(g,juce::String((showEdited?view.editedSeconds:view.sourceSeconds)*1000,0)+" ms",{970,535,100,22},11,muted,juce::Justification::centredRight);
  auto prefix=engine==0?"a_":"b_";if(!showEdited)for(int i=0;i<2;++i){float x=366+704*p.value(juce::String(prefix)+(i==0?"start":"end"))*.01f;g.setColour(i==0?cyan:violet);g.drawLine(x,476,x,534,2.0f);juce::Path handle;handle.addTriangle(x-9,476,x+9,476,x,489);g.fillPath(handle);}
  g.setGradientFill(juce::ColourGradient(cyan.withAlpha(.07f),322,575,violet.withAlpha(.13f),1117,659,false));g.fillRoundedRectangle(322,575,795,84,7);label(g,"A  "+preview[0].name,{339,595,135,40},15,cyan);label(g,preview[1].name+"  B",{974,595,130,40},15,violet,juce::Justification::centredRight);
  label(g,"EDIT ENGINE",{1152,173,150,29},12);
  if(tab!=4||creativePage!=1)label(g,"RIGHT CLICK FOR MIDI LEARN",{1150,631,298,27},12,muted,juce::Justification::centred);
  g.setColour(cyan);g.fillRect(tab==4?686:42+tab*115,723,tab==4?137:113,3);
  if(tab==0){for(int row=0;row<2;++row)for(int col=0;col<4;++col)frame(g,{42+col*356,740+row*100,338,90},bg);label(g,"EDITED RESPONSE",{770,850,300,23},13);label(g,juce::String(view.editedSeconds*1000,0)+" ms",{770,878,300,40},28,white);label(g,"SOURCE-WINDOW EDITOR",{1124,850,300,25},13);label(g,"Drag markers to trim the source.",{1124,881,300,35},13);}
  if(tab==1){for(int j=0;j<10;++j)frame(g,{42+(j%5)*284,740+(j/5)*100,266,90},bg);}
  if(tab==2){for(int i=0;i<5;++i){frame(g,{42+i*284,740,266,90},bg);frame(g,{42+i*284,840,266,90},bg);}label(g,p.externalAvailable.load()?"Sidechain bus active":"Internal detector fallback",{1183,912,260,18},11,muted);}
  if(tab==3){for(int i=0;i<6;++i)frame(g,{42+i*237,740,220,90},bg);}
  if(tab==4){if(creativePage<2){for(int j=0;j<10;++j)frame(g,{42+(j%5)*284,740+(j/5)*100,266,90},bg);}else{for(int j=0;j<4;++j)frame(g,{42+j*356,740,338,90},bg);label(g,"DYNAMIC ENVELOPE",{55,850,500,30},18,cyan);label(g,"Positive amount opens the wet envelope with input level; negative amount ducks it.",{55,886,1370,30},14);}
   if(creativePage==1){float phase=p.visualLfo.load();g.setColour(cyan);g.fillEllipse(851+30*evasion::wave(phase,int(p.value("modShape"))),648.f,6.f,6.f);label(g,juce::String(p.hostBpm.load(),1)+" BPM  /  "+tr(p.tempoAvailable.load()?"HOST":"FALLBACK"),{1152,631,298,26},11,cyan,juce::Justification::centred);}
  }
  for(auto& c:captions)label(g,c.second,c.first.reduced(5,0),13,white,c.first.getY()<650?juce::Justification::centred:juce::Justification::centredLeft);
  g.setColour(edge);g.drawHorizontalLine(949,0,1492);label(g,"USER IR SUPPORT  |  FFT 256 SAMPLES LATENCY  |  2 x 4 PATHS",{25,955,850,33},12);
  label(g,"OUTPUT",{1010,955,75,33},12);for(int c=0;c<2;++c){g.setColour(edge);g.fillRect(1090,963+c*10,175,6);float f=juce::jlimit(0.f,1.f,(juce::Decibels::gainToDecibels(peak[c],-60.f)+60.f)/60.f);g.setColour(peak[c]>1?juce::Colours::orange:cyan);g.fillRect(1090,963+c*10,int(f*175),6);}label(g,"LIBERTY / 0.9.2",{1330,955,136,33},11,muted,juce::Justification::centredRight);
  if(modal){g.fillAll(juce::Colours::black.withAlpha(.65f));frame(g,{327,180,835,631},juce::Colour(0xff172632));label(g,isLibraryModal()?"LIBERTY SOUND LIBRARY":"EVASION CONVOVERB",{355,207,720,25},13,cyan);label(g,modal==1?"Find your space.":(modal==3?"Acoustic spaces  /  70":(modal==4?"Real-time analysis":(modal==5?"Engine EQ response":"Engine & display"))),{355,235,720,48},30,white);
   if(isLibraryModal()){label(g,fileStatus.isNotEmpty()?fileStatus:"Original procedural IRs | not measured acoustic recordings",{355,760,778,27},13);}
   else if(modal==4){
    auto spectrum=juce::Rectangle<int>(355,306,778,205);frame(g,spectrum,bg);label(g,"OUTPUT FFT / 4096 SAMPLES / L + R",{366,312,650,20},13,cyan);
    for(int i=0;i<5;++i){float y=340+i*37;g.setColour(edge);g.drawHorizontalLine(int(y),370,1120);label(g,juce::String(6-i*24)+" dB",{372,int(y),65,15},10,muted);}
    juce::Path trace;for(size_t i=0;i<measured.spectrum.size();++i){float x=370+750*float(i)/255.f,y=340+148*(6-juce::jlimit(-90.f,6.f,measured.spectrum[i]))/96.f;if(i==0)trace.startNewSubPath(x,y);else trace.lineTo(x,y);}g.setColour(cyan);g.strokePath(trace,juce::PathStrokeType(1.6f));juce::Path rightTrace;for(size_t i=0;i<measured.spectrumRight.size();++i){float x=370+750*float(i)/255.f,y=340+148*(6-juce::jlimit(-90.f,6.f,measured.spectrumRight[i]))/96.f;if(i==0)rightTrace.startNewSubPath(x,y);else rightTrace.lineTo(x,y);}g.setColour(violet);g.strokePath(rightTrace,juce::PathStrokeType(1.2f));
    label(g,"20 Hz",{370,490,150,18},10);label(g,juce::String(measured.sampleRate*.5,0)+" Hz",{970,490,150,18},10,muted,juce::Justification::centredRight);
    auto field=juce::Rectangle<int>(355,527,370,244);frame(g,field,bg);label(g,"STEREO GONIOMETER",{366,533,340,24},13,cyan);
    auto center=juce::Point<float>(540,656);g.setColour(edge);g.drawLine(455,571,625,741,1);g.drawLine(455,741,625,571,1);g.drawVerticalLine(540,571,741);g.drawHorizontalLine(656,455,625);
    g.setColour(violet);for(auto point:measured.field){float side=(point[0]-point[1])*.5f,mid=(point[0]+point[1])*.5f;float x=center.x+85*juce::jlimit(-1.f,1.f,side),y=center.y-85*juce::jlimit(-1.f,1.f,mid);g.fillEllipse(x-1,y-1,2,2);}
    frame(g,{741,527,392,244},bg);label(g,"STEREO CORRELATION",{756,541,360,30},13,cyan);label(g,juce::String(measured.correlation,2),{756,580,360,68},36,white,juce::Justification::centred);
    g.setColour(edge);g.fillRoundedRectangle(766,672,342,8,4);g.setColour(cyan);float marker=937+171*juce::jlimit(-1.f,1.f,measured.correlation);g.fillEllipse(marker-5,669,10,14);label(g,"-1                   0                   +1",{766,693,342,30},13,muted,juce::Justification::centred);
    label(g,"Measured post-mix output / updates off audio thread",{756,731,362,25},11);
   }
   else if(modal==5){
    frame(g,{365,305,752,420},bg);auto sr=p.visualSampleRate.load();int b=51+engine*11;
    std::array<evasion::Biquad::Coeff,4> q{evasion::Biquad::make(evasion::Biquad::lowShelf,sr,p.value(specs[b].id),p.value(specs[b+1].id)),evasion::Biquad::make(evasion::Biquad::bell,sr,p.value(specs[b+2].id),p.value(specs[b+3].id),p.value(specs[b+4].id)),evasion::Biquad::make(evasion::Biquad::highShelf,sr,p.value(specs[b+5].id),p.value(specs[b+6].id)),evasion::Biquad::make(evasion::Biquad::highShelf,sr,p.value(specs[b+7].id),p.value(specs[b+8].id))};
    for(int d=-18;d<=18;d+=6){int y=510-d*10;g.setColour(edge);g.drawHorizontalLine(y,385,1097);label(g,juce::String(d)+" dB",{387,y-17,60,17},11);}
    for(int hz:{20,50,100,200,500,1000,2000,5000,10000,20000}){float x=385+712*float(std::log10(hz/20.)/3);g.setColour(edge);g.drawVerticalLine(int(x),330,690);label(g,juce::String(hz),{int(x)-18,691,36,20},10,muted,juce::Justification::centred);}
    juce::Path curve;for(int i=0;i<=360;++i){double f=std::min(sr*.45,20*std::pow(1000.,i/360.));float y=510-10*float(std::clamp(evasion::eqDb(q,f,sr),-18.,18.)),x=385+712*i/360.f;if(i==0)curve.startNewSubPath(x,y);else curve.lineTo(x,y);}g.setColour(cyan);g.strokePath(curve,juce::PathStrokeType(2.4f));
    for(int j:{0,2,5,7}){float x=385+712*float(std::log10(p.value(specs[b+j].id)/20.)/3),y=510-10*p.value(specs[b+j+1].id);g.setColour(j==7?violet:cyan);g.fillEllipse(x-6,y-6,12,12);}
    label(g,"Drag a band to change frequency and gain. Q remains in TONE.",{365,744,752,32},14);label(g,engine==0?"ENGINE A":"ENGINE B",{365,280,400,24},13,cyan);
   }
   else{label(g,"Real partitioned FFT convolution",{355,360,770,38},18,white);label(g,"Two independent four-path engines with editable user IRs.",{355,403,770,32},15);label(g,"MIDI Learn: right-click a parameter and move a MIDI CC.",{355,440,770,32},15);label(g,"256 samples fixed host latency. Stereo and mono-to-stereo.",{355,477,770,32},15);label(g,"Scope of this version",{355,536,770,38},18,white);label(g,"Source <= 8 s; edited IR <= 4 s. Independent engine EQ.",{355,575,770,32},15);label(g,"Space visualization is artistic; source and edited IR peaks are available.",{355,612,770,32},15);}
  }
 }
};
Editor::Editor(Processor& p):AudioProcessorEditor(&p),surface(std::make_unique<Surface>(p)){
 addAndMakeVisible(*surface);setResizable(true,true);setResizeLimits(895,595,2048,1360);if(auto* c=getConstrainer())c->setFixedAspectRatio(1492.0/991.0);setSize(1119,743);
}
Editor::~Editor()=default;
bool Editor::captureQualityViews(const juce::File& directory){
 if(!directory.createDirectory().wasOk())return false;
 const char* names[]={"01-IR-EDIT","02-TONE","03-DYNAMICS","04-DUAL-ENGINE","05-PRESET-BROWSER","06-SETTINGS"};
 const int widths[]={895,1119,2048},heights[]={595,743,1360};
 setVisible(true);juce::PNGImageFormat png;
 for(int lang=0;lang<2;++lang){surface->qualityLanguage(lang==1);surface->selectQualityView(0);if(!surface->markerTargetClear())return false;
 for(int size=0;size<3;++size){setSize(widths[size],heights[size]);for(int i=0;i<6;++i){surface->selectQualityView(i);auto image=createComponentSnapshot(getLocalBounds(),true,1.f);if(!image.isValid()||image.getWidth()!=widths[size]||image.getHeight()!=heights[size])return false;
  auto file=directory.getChildFile(juce::String(lang==0?"FR-":"EN-")+juce::String(widths[size])+"-"+names[i]+".png");file.deleteFile();auto stream=file.createOutputStream();if(!stream||!png.writeImageToStream(image,*stream))return false;
 }}}
 return true;
}
void Editor::resized(){if(surface){float scale=std::min(getWidth()/1492.f,getHeight()/991.f);surface->setTransform(juce::AffineTransform::scale(scale).translated((getWidth()-1492*scale)*.5f,(getHeight()-991*scale)*.5f));}}
}
