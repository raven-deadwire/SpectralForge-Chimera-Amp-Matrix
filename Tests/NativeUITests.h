#include "EditorSurface.h"
#pragma once
#include "AmpDisplayNames.h"
#include "GateUITests.h"
#include "PluginEditor.h"
#include "RigViewTestHelpers.h"
#include "AmpNativeParameters.h"
#include "PostNativeCatalog.h"
#include "PostRackSurface.h"
#include "RackEffectDetailPanel.h"
#include "NativeMessageLoop.h"
#include "PublicNameTests.h"
#include <iostream>
#include <stdexcept>

namespace nativeUITests {
inline void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}
inline void settle(int ms=55){require(chimeraTest::dispatchFor(ms),"Native UI loop exited");}
// Returns as soon as ready() holds; the deadline only bounds a real failure.
// macOS runners can stall the main run loop for ~1 s per dispatch, so 2 s
// was not enough for a posted click (as in #208 for the CAB waits).
template<class Ready> void waitForNativeSpectrum(Ready&& ready,const char* failure) {
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+10000.;
    while(!ready()) {
        require(juce::Time::getMillisecondCounterHiRes()<deadline,failure);
        settle(10);
    }
}
// The same wait without a verdict: the caller's own checks name what is wrong
// if the deadline passes.
template<class Ready> bool dispatchUntilNative(Ready&& ready) {
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+10000.;
    while(!ready()) {
        if(juce::Time::getMillisecondCounterHiRes()>=deadline)return false;
        settle(10);
    }
    return true;
}
// A native event dispatch can return before a JUCE timer runs (notably while
// AppKit is creating a peer). Synchronize the actual callback/UI handshake;
// do not assume a fixed sleep armed capture before an offline audio burst.
inline void prepareDynamicsCapture(ChimeraProcessor& processor) {
    auto& analysis=processor.dynamicsAnalysis();
    auto* view=static_cast<spectralforge::DynamicsSpectrumPanel*>(analysis.uiConsumer);
    if(view==nullptr)return;
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+2000.;
    juce::AudioBuffer<float> silence(2,256);juce::MidiBuffer midi;
    for(;;) {
        require(analysis.uiConsumer==view,"Dynamics capture changed owner while awaiting its callback boundary");
        if(!view->isShowing() || view->isSnapshotFrozen()
           || view->selectedStage()==spectralforge::DynamicsStage::none)return;
        if(!view->isWaitingForFreshCapture() && analysis.fifo.enabled.load())return;
        if(juce::Time::getMillisecondCounterHiRes()>=deadline) {
            std::cerr<<"Dynamics capture timeout stage="<<int(view->selectedStage())
                     <<" drain="<<view->isWaitingForFreshCapture()<<" enabled="<<analysis.fifo.enabled.load()
                     <<" pending="<<analysis.fifo.pendingSamples()<<" frames="<<view->fftFrames()<<'\n';
            require(false,"Native dynamics capture did not acknowledge its real audio callback");
        }
        silence.clear();processor.processBlock(silence,midi);settle(10);
    }
}
inline void consumeSpectrumAudio(spectralforge::EQAnalyzerFIFO& fifo) {
    if(!fifo.enabled.load())return;
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+2000.;
    while(fifo.pendingSamples()>0) {
        if(juce::Time::getMillisecondCounterHiRes()>=deadline) {
            std::cerr<<"Spectrum consumption timeout enabled="<<fifo.enabled.load()<<" pending="<<fifo.pendingSamples()<<'\n';
            require(false,"Native spectrum timer did not consume the supplied production audio");
        }
        settle(10);
    }
}
template<class T=juce::Component> T* find(juce::Component& root,const juce::String& id){
    if(root.getComponentID()==id)if(auto* typed=dynamic_cast<T*>(&root))return typed;
    for(auto* child:root.getChildren())if(auto* result=find<T>(*child,id))return result;return nullptr;
}
inline void set(ChimeraProcessor& processor,const juce::String& id,float value){auto* p=processor.parameters().getParameter(id);require(p!=nullptr,"Native UI parameter missing");p->setValueNotifyingHost(p->convertTo0to1(value));}
inline void tab(juce::Component& root,const char* name){
    const juce::String label(name);const auto id=label=="RIGS"?"head":label=="PRE"?"pre":label=="POST"?"post":"tone.eq";
    auto* button=find<juce::TextButton>(root,"path."+juce::String(id));require(button && button->isVisible(),"Signal navigation stage missing");
    struct Receipt final:juce::Button::Listener {
        int clicks{};
        void buttonClicked(juce::Button*) override {++clicks;}
    } receipt;
    button->addListener(&receipt);button->triggerClick();settle();
    // triggerClick() posts the click. A native backlog (or a stalled AppKit
    // poll) can outlast one fixed settle, so wait boundedly for delivery.
    if(receipt.clicks!=1)
        std::cerr<<"NATIVE NAVIGATION pending command id="<<button->getComponentID()
                 <<" clicks="<<receipt.clicks<<" selected="<<button->getToggleState()<<'\n';
    waitForNativeSpectrum([&]{return receipt.clicks>0;},"Signal navigation click was never delivered");
    button->removeListener(&receipt);
    require(receipt.clicks==1,"Signal navigation click was delivered more than once");
}

inline void snapshot(juce::Component& root,const juce::File& directory,const char* name){auto stream=directory.getChildFile(juce::String(name)+".png").createOutputStream();juce::PNGImageFormat png;require(stream && png.writeImageToStream(root.createComponentSnapshot(root.getLocalBounds()),*stream),"Native UI screenshot failed");}
inline void views(juce::Component& root,std::vector<NativeControlView*>& result) {
    if(auto* view=dynamic_cast<NativeControlView*>(&root))result.push_back(view);
    for(auto* child:root.getChildren())views(*child,result);
}
inline juce::DialogWindow* dialog(const juce::String& contentID) {
    for(int i=0;i<juce::TopLevelWindow::getNumTopLevelWindows();++i)
        if(auto* window=dynamic_cast<juce::DialogWindow*>(juce::TopLevelWindow::getTopLevelWindow(i)))
            if(auto* content=spectralforge::ui::dialogContent(*window);content && content->getComponentID()==contentID)return window;
    return nullptr;
}
inline juce::Component::SafePointer<juce::DialogWindow> open(juce::Component& root,const juce::String& buttonID,const juce::String& contentID) {
    auto* button=find<juce::TextButton>(root,buttonID);
    require(button && button->isVisible() && button->isEnabled(),"ALL button is inaccessible");
    button->triggerClick();settle(90);
    auto* result=dialog(contentID);require(result!=nullptr,"ALL button failed to open the full control panel");return result;
}
inline void close(juce::Component::SafePointer<juce::DialogWindow> window) {
    require(window!=nullptr,"Expanded panel disappeared before closing");window->exitModalState(0);
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+2000;
    while(window && juce::Time::getMillisecondCounterHiRes()<deadline)settle(10);
    require(window==nullptr,"Closing ALL left a live dialog or dangling panel");
}
inline void inside(juce::Component& root,juce::Component& control,const char* message) {
    require(editorBoundsReachable(root,control),message);
}
inline void postModelPresentation(PostNativePanel& panel,int section,int selected) {
    auto* model=find<juce::ComboBox>(panel,spectralforge::postNativeModelID(section));
    require(model && model->getRootMenu(),"POST model menu missing");
    std::array<int,spectralforge::postNativeModelsPerSection> found{};int items=0;
    for(juce::PopupMenu::MenuItemIterator it(*model->getRootMenu(),false);it.next();) {
        const auto& item=it.getItem();
        require(item.subMenu==nullptr && !item.isSectionHeader && !item.isSeparator,"Single-family POST menu has an unnecessary category step");
        require(item.itemID>=1 && item.itemID<=spectralforge::postNativeModelsPerSection && item.isEnabled,"POST model menu contains an invalid or unavailable model");
        require(item.text==juce::String::fromUTF8(spectralforge::postNativeModel(section,item.itemID-1).name),"POST dropdown must contain only product aliases");
        ++found[(size_t)item.itemID-1];++items;
    }
    require(items==spectralforge::postNativeModelsPerSection && std::all_of(found.begin(),found.end(),[](int n){return n==1;}),"Flat POST menu omits or duplicates a model");
    auto* reference=find<juce::Label>(panel,"postNativeReference"+juce::String(section));
    require(reference && reference->isVisible() && reference->getText()==spectralforge::postNativeDescription(section,selected),"POST caption must describe the selected sound");
    publicNameTests::componentText(panel,"POST panel");
    inside(panel,*reference,"POST model caption is outside its rack panel");
    juce::GlyphArrangement glyphs;glyphs.addLineOfText(reference->getFont(),reference->getText(),0,0);
    require(glyphs.getBoundingBox(0,-1,true).getWidth()<=reference->getWidth()-10,"Short POST model caption still clips in the rack row");
    for(auto* child:panel.getChildren())if(child!=reference && child->isVisible())
        require(!reference->getBounds().intersects(child->getBounds()),"POST model caption overlaps another visible control");
}
inline void lowOverview(ChimeraProcessor& processor,ChimeraEditor& editor,juce::Component& canvas,const juce::File& directory) {
    set(processor,"mode",2);settle();for(int lane=0;lane<3;++lane)processor.setAmpModel(lane,lane==0?4:lane==1?15:22);settle();
    rigViewTests::showControls(canvas);
    for(int scale=0;scale<2;++scale) {
        editor.setSize(scale?885:1180,scale?585:780);settle();
        auto* panel=find<AmpNativePanel>(canvas,"ampNativePanel1");require(panel!=nullptr,"Matrix LOW panel missing");
        std::vector<NativeControlView*> controls;views(*panel,controls);std::vector<NativeControlView*> shown;
        for(auto* view:controls)if(view->isVisible())shown.push_back(view);
        const std::array<const char*,3> ids{"bandtone1","lowcomp","lowampmix"};
        require(shown.size()>ids.size(),"Matrix LOW overview must retain amplifier controls below the shared knobs");
        for(size_t i=0;i<ids.size();++i) {
            auto* view=find<NativeControlView>(*panel,juce::String(ids[i])+"_control");
            require(view && view->isVisible(),"Matrix LOW shared control missing");
            inside(*panel,*view,"Matrix LOW priority control is clipped");inside(editor,*view,"Matrix LOW priority control exceeds scaled editor");
            auto* slider=find<juce::Slider>(*view,ids[i]);require(slider!=nullptr,"Matrix LOW priority knob missing");
            const double value=i==0?(scale?-3.5:4.5):(scale?.31:.64);slider->setValue(value,juce::sendNotificationSync);
            require(std::abs(processor.parameters().getRawParameterValue(ids[i])->load()-value)<.002,"Matrix LOW priority knob did not reach its host parameter");
        }
        require(find(*panel,"matrixLowCompressor.open")==nullptr || !find(*panel,"matrixLowCompressor.open")->isVisible(),
                "Matrix LOW overview must keep compression on its own knob");
        const auto& overviewSpec=spectralforge::ampNativePanel(processor.selectedAmpModel(0));
        auto* overviewChannel=find<juce::ComboBox>(*panel,"ampChannel1");
        require(overviewChannel && overviewChannel->isVisible()==(overviewSpec.channels.size()>1),"Matrix LOW overview lost its amplifier channel selector");
        auto* overviewInput=find<juce::ComboBox>(*panel,"ampInput1");
        require(overviewInput && overviewInput->isVisible()==(overviewSpec.routes.size()>1),"Matrix LOW overview lost its amplifier input selector");
        for(size_t i=0;i<ids.size();++i) {
            auto* view=find<NativeControlView>(*panel,juce::String(ids[i])+"_control");
            require(view->getY()==0 && (i==0 || view->getX()>find<NativeControlView>(*panel,juce::String(ids[i-1])+"_control")->getX()),"LOW shared knobs must occupy the first row in tone/comp/blend order");
        }
        snapshot(editor,directory,scale?"Native-Amp-Matrix-75pct":"Native-Amp-Matrix");
        auto window=open(*panel,"ampExpand1","ampNativePanel1");auto* full=dynamic_cast<AmpNativePanel*>(spectralforge::ui::dialogContent(*window));
        require(full && &full->getLookAndFeel()==&editor.getLookAndFeel(),"Matrix LOW ALL lost the native amplifier panel/style");
        const int model=processor.selectedAmpModel(0),context=spectralforge::ampNativeContext(2,0);const auto& spec=spectralforge::ampNativePanel(model);
        auto* channel=find<juce::ComboBox>(*full,"ampChannel1");require(channel && channel->isVisible()==(spec.channels.size()>1),"Matrix LOW ALL did not restore the original channel selector");
        for(int ch=0;ch<(int)spec.channels.size();++ch) {
            channel->setSelectedId(ch+1,juce::sendNotificationSync);settle(40);
            require(processor.selectedAmpChannel(0)==ch,"Matrix LOW ALL channel callback is disconnected");
            for(int control=0;control<(int)spec.controls.size();++control) {
                auto* view=find<NativeControlView>(*full,spectralforge::ampNativeControlID(context,model,control,ch)+"_control");
                require(view && view->isVisible()==spectralforge::ampNativeControlVisible(model,control,ch),"Matrix LOW ALL omitted an original amplifier control");
            }
        }
        bool edited=false;
        for(int control=0;control<(int)spec.controls.size() && !edited;++control)if(spec.controls[(size_t)control].kind==spectralforge::AmpNativeControlKind::knob && spectralforge::ampNativeControlVisible(model,control,processor.selectedAmpChannel(0))) {
            const auto id=spectralforge::ampNativeControlID(context,model,control,processor.selectedAmpChannel(0));auto* slider=find<juce::Slider>(*full,id);
            const auto& range=processor.parameters().getParameter(id)->getNormalisableRange();slider->setValue(range.start+(range.end-range.start)*.57,juce::sendNotificationSync);
            require(std::abs(processor.parameters().getRawParameterValue(id)->load()-slider->getValue())<.002,"Matrix LOW ALL native knob did not reach the selected bank");edited=true;
        }
        require(edited,"Matrix LOW ALL provided no editable original knob");
        for(const auto* id:ids)require(find<NativeControlView>(*full,juce::String(id)+"_control")->isVisible(),"Matrix LOW shared controls missing from ALL");
        require(find<juce::TextButton>(*full,"matrixLowCompressor.open") && find<juce::TextButton>(*full,"matrixLowCompressor.open")->isVisible(),
                "Expanded LOW panel lost its compressor spectrum entry");
        auto compWindow=open(*full,"matrixLowCompressor.open","matrixLowCompressor.panel");
        auto* compSpectrum=find<spectralforge::DynamicsSpectrumPanel>(*spectralforge::ui::dialogContent(*compWindow),"matrixLowCompressor.spectrum");
        require(compSpectrum && compSpectrum->isShowing(),"Expanded LOW panel cannot open its compressor spectrum");close(compWindow);
        snapshot(*full,directory,scale?"Native-Amp-Matrix-ALL-75pct":"Native-Amp-Matrix-ALL");close(window);
    }
    editor.setSize(1180,780);settle();
}
// Check the faceplate plans independently of the viewport and active slot.
// The two ALL editor types have different canvases, each with fixed mounts.
inline void checkPostLogoInk() {
    using namespace spectralforge;
    struct Sample { int section,model; juce::uint32 compact,expanded; };
    constexpr Sample samples[] {
        {0,0,0xff183c62,0xff244365}, // Console VCA
        {1,3,0xfff2ac62,0xffe89659}, // Discrete Lift
        {2,0,0xffe3e0d7,0xffe0dfd6}  // Console Four
    };
    for(const auto& s:samples) {
        const auto face=outboard::layout(s.section,s.model);
        const auto name=juce::String::fromUTF8(postNativeModel(s.section,s.model).name);
        for(bool expanded:{false,true}) {
            const auto area=(expanded?face.title:postHardware::stripFor(s.section+7,s.model).title).withZeroOrigin();
            const auto bounds=area.toFloat();
            juce::Image actual(juce::Image::ARGB,area.getWidth(),area.getHeight(),true);
            auto expected=actual.createCopy();
            {
                juce::Graphics g(actual),reference(expected);
                if(expanded)outboard::nameplate({g,bounds,name,face.ink},face.meterType);
                else postHardware::silkscreen::logo(g,s.section+7,s.model,bounds,face.ink);
                const juce::Colour ink(expanded?s.expanded:s.compact);
                require(effectLettering::draw(reference,bounds.reduced(3,1),name,ink),"POST logo outline missing");
            }
            // The panel must show through every gap, including the counters inside letters.
            for(int y=0;y<area.getHeight();++y)for(int x=0;x<area.getWidth();++x)
                require(actual.getPixelAt(x,y)==expected.getPixelAt(x,y),"POST logo ink or transparency changed");
        }
    }
}

inline void checkPostRackGeometry() {
    checkPostLogoInk();
    using namespace spectralforge;
    using Rect=juce::Rectangle<int>;
    const auto check=[](const juce::String& name,Rect body,const std::vector<Rect>& parts) {
        if(body.isEmpty() || body.getWidth()<2*body.getHeight())
            throw std::runtime_error(name.toStdString()+" needs a horizontal rack face");
        for(size_t i=0;i<parts.size();++i) {
            const auto area=parts[i];
            if(area.isEmpty() || !body.contains(area))
                throw std::runtime_error(name.toStdString()+" has a missing or clipped rack control or readout");
            for(size_t j=0;j<i;++j)if(area.intersects(parts[j]))
                throw std::runtime_error(name.toStdString()+" has overlapping rack controls or readouts at "
                                         +area.toString().toStdString()+" and "+parts[j].toString().toStdString());
        }
    };
    static_assert(postHardware::holesPerRail==4);
    const auto rackArea=[](Rect r) {
        const auto area=r.toFloat();
        const auto rail=postHardware::railWidth(area);
        auto bottom=area.getY();
        for(int index=0;index<postHardware::holesPerRail;++index) {
            const auto y=postHardware::mountingY(area,index);
            const auto radius=rail*.31f;
            require(y-radius>bottom && y+radius<area.getBottom(),"Rack fasteners collide or exceed the rail");
            bottom=y+radius;
        }
        return r.reduced(juce::roundToInt(std::ceil(rail)),0);
    };
    std::vector<std::array<Rect,5>> arrangements;
    const auto overview=[&](int family,int model,const char* name) {
        const auto strip=postHardware::stripFor(family,model);
        require((postHardware::outboardFamily(family)?(strip.count==4 || strip.count==5):strip.count==3)
                && strip.meter.contains(strip.readout()),"Rack controls or readout missing");
        const auto& positions=strip.cells;
        require(std::find(arrangements.begin(),arrangements.end(),positions)==arrangements.end(),
                "Two POST models share the same set of front control positions");
        arrangements.push_back(positions);
        std::vector<Rect> parts{strip.title,strip.meter};
        if(family==1)parts.push_back(strip.sync());
        for(int i=0;i<strip.count;++i)parts.push_back(positions[size_t(i)]);
        check(name,rackArea({0,0,864,postHardware::stripHeight}),parts);
        const auto pixels=[&](float value) {
            juce::Image image(juce::Image::ARGB,864,postHardware::stripHeight,true);
            juce::Graphics g(image);
            postHardware::rack(g,{0,0,864,postHardware::stripHeight},family,model,value);
            return image;
        };
        const auto lo=pixels(0.f),hi=pixels(1.f);
        int changed=0;
        for(int y=0;y<postHardware::stripHeight;++y)for(int x=0;x<864;++x)
            if(lo.getPixelAt(x,y)!=hi.getPixelAt(x,y)) {
                require(strip.meter.contains(x,y),"Meter activity leaked into panel artwork or controls");
                ++changed;
            }
        require(changed>10,"Changing the live meter signal did not change the display");
    };
    const auto reference=outboard::layout(0,0);
    for(int section=0;section<postNativeSectionCount;++section) {
        for(int model=0;model<postNativeModelsPerSection;++model) {
            const auto face=outboard::layout(section,model);
            const auto& spec=postNativeModel(section,model);
            require(face.body==reference.body,"Changing outboard models moved the rack ears");
            overview(section+7,model,spec.name);
            std::vector<Rect> parts{face.title,face.meter};
            if(!face.vu.isEmpty())parts.push_back(face.vu);
            for(int i=0;i<spec.controlCount;++i)parts.push_back(face.controls[size_t(i)]);
            check(spec.name,rackArea(face.body),parts);
        }
    }
    const auto motion=postMotion::plan(10,0);
    for(int family:{10,1,2})for(int model=0;model<effectSelectableCount(family);++model) {
        const auto face=postMotion::plan(family,model);
        require(face.body==motion.body,"Changing modulation, delay or reverb models moved the rack ears");
        overview(family,model,effectFamilyMenuName(family,model));
        std::vector<Rect> parts{face.title,face.power,face.lamp,face.meter};
        if(!face.display.isEmpty())parts.push_back(face.display);
        for(int i=0;i<face.count();++i)parts.push_back(face.cells[size_t(i)]);
        check(effectFamilyMenuName(family,model),rackArea(face.body),parts);
    }
}

inline void checkPostSurface(juce::Component& panel) {
    std::vector<NativeControlView*> controls;views(panel,controls);
    for(auto* a:controls)if(a->isVisible()) {
        const auto r=a->getBounds();
        require(!r.isEmpty() && a->getParentComponent()->getLocalBounds().contains(r),"POST control outside its hardware");
        for(auto* b:controls)if(a!=b && b->isVisible() && a->getParentComponent()==b->getParentComponent())
            require(!r.intersects(b->getBounds()),"Overlapping POST controls");
    }
}

inline void stepPostRack(juce::Component& canvas,int delta) {
    auto* button=find<juce::TextButton>(canvas,delta<0?"postRackUp":"postRackDown");
    require(button && button->isVisible() && button->isEnabled(),"POST row navigation disabled");
    button->triggerClick();settle(120);
}
inline void checkPostRoutingControls(ChimeraProcessor& processor,juce::Component& canvas) {
    auto* serial=find<juce::TextButton>(canvas,"postSerial");
    auto* parallel=find<juce::TextButton>(canvas,"postParallel");
    auto* caseA=find<juce::TextButton>(canvas,"postCaseA");
    auto* caseB=find<juce::TextButton>(canvas,"postCaseB");
    auto* kind=find<juce::ComboBox>(canvas,"postType0");
    auto* blend=find<juce::Slider>(canvas,"postBlend");
    auto* jump=find<juce::ComboBox>(canvas,"postJump");
    require(serial && parallel && caseA && caseB && kind && blend && jump && !find(canvas,"postSplit"),"Global POST controls missing");
    const auto value=[&](const char* id){return processor.parameters().getRawParameterValue(id)->load();};
    auto* rail=find<juce::ScrollBar>(canvas,"postRackScroll");
    require(rail && rail->isVisible() && rail->isVertical() && rail->getCurrentRangeSize()==4 && rail->getMaximumRangeLimit()==6,
            "POST needs a four-row vertical scrollbar");
    rail->setCurrentRangeStart(2,juce::sendNotificationSync);
    require(find(canvas,"postExpand5")->isVisible() && !find(canvas,"postNativePanel0")->isVisible(),
            "Scrollbar did not reveal the last row");
    stepPostRack(canvas,-1);require(rail->getCurrentRangeStart()==1,"Rack arrow left the scrollbar behind");
    rail->setCurrentRangeStart(0,juce::sendNotificationSync);
    const float initialBlend=value("postBlend");
    const auto initialOrder=processor.requestedOrder();
    const auto original=processor.requestedPostChains();
    const auto resetWord=[&](const char* id,float valueToSet){
        auto* param=processor.parameters().getParameter(id);
        param->setValueNotifyingHost(param->convertTo0to1(valueToSet));
    };
    const float lo=value("postChainLo"),hi=value("postChainHi");
    using namespace spectralforge;
    const auto shown=[&](int block){
        auto* type=find<juce::ComboBox>(canvas,"postType"+juce::String(block));
        if(!type || !canvas.isParentOf(type))return false;
        for(juce::Component* c=type;c!=&canvas;c=c->getParentComponent())if(!c->isVisible())return false;
        return true;
    };
    require(serial->getToggleState() && !blend->isVisible() && !caseA->isVisible() && !caseB->isVisible(),
            "A fresh rack must be serial");
    parallel->triggerClick();
    waitForNativeSpectrum([&]{return parallel->getToggleState() && caseA->isVisible() && caseB->isVisible() && blend->isVisible();},
                          "POST parallel controls did not open");
    require(value("postParallel")==1 && caseA->getToggleState() && !caseB->getToggleState()
            && jump->getNumItems()==4 && jump->indexOfItemId(postDelayModule+1)<0 && !rail->isEnabled(),
            "Parallel POST should open the four racks in case A");
    for(int block:postRack::rowModules){
        require(shown(block)==(block<4),"POST rack shows a panel from another case");
        require(!find(canvas,"postChainA"+juce::String(block)) && !find(canvas,"postChainB"+juce::String(block)),
                "Per-panel A/B switches remain in the rack");
    }
    blend->setValue(.375,juce::sendNotificationSync);
    const int delay=postBlock(postDelayModule,1);
    const bool power=processor.postBlockOn(0);
    require(kind->getNumItems()==7 && kind->indexOfItemId(delay+1)>=0 && kind->indexOfItemId(1000)>=0,
            "Rack type menu must include all six families and the move command");
    kind->setSelectedId(delay+1,juce::sendNotificationSync);
    auto* replacement=find<juce::ComboBox>(canvas,"postType"+juce::String(delay));
    require(replacement && shown(delay) && !processor.postBlockShown(0)
            && processor.postBlockOn(delay)==power && !processor.requestedPostChains().isB(delay)
            && processor.requestedOrder().post.position(delay)==0 && jump->indexOfItemId(delay+1)>=0,
            "Changing a rack type lost its place, bypass or case");
    replacement->setSelectedId(1,juce::sendNotificationSync);
    require(processor.requestedOrder()==initialOrder && processor.postBlockOn(0)==power && !processor.postBlockShown(delay)
            && shown(0) && !processor.requestedPostChains().isB(0),"Rack replacement could not return to its previous type");
    {
        struct Navigation final:juce::AudioProcessorListener {
            ChimeraProcessor& owner;int writes{};
            explicit Navigation(ChimeraProcessor& p):owner(p){owner.addListener(this);}
            ~Navigation() override {owner.removeListener(this);}
            void audioProcessorParameterChanged(juce::AudioProcessor*,int,float) override {++writes;}
            void audioProcessorChanged(juce::AudioProcessor*,const juce::AudioProcessorListener::ChangeDetails&) override {}
            void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*,int) override {++writes;}
            void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*,int) override {++writes;}
        } navigation(processor);
        const auto chains=processor.requestedPostChains();
        caseB->triggerClick();
        waitForNativeSpectrum([&]{return caseB->getToggleState() && !caseA->getToggleState() && shown(postDelayModule);},
                              "POST case B did not open");
        require(jump->getNumItems()==2 && jump->indexOfItemId(postDelayModule+1)>=0 && jump->indexOfItemId(postReverbModule+1)>=0
                && jump->indexOfItemId(postCreativeModule+1)<0 && !find(canvas,"creativeStrip")
                && !shown(0) && shown(postReverbModule) && !rail->isEnabled(),"POST case B should show only Delay and Reverb");
        jump->setSelectedId(postReverbModule+1,juce::sendNotificationSync);
        require(caseB->getToggleState() && shown(postReverbModule) && rail->getCurrentRangeStart()==0,
                "Jumping to Reverb left POST case B");
        caseA->triggerClick();
        waitForNativeSpectrum([&]{return caseA->getToggleState() && !caseB->getToggleState() && shown(0);},
                              "POST case A did not reopen");
        require(navigation.writes==0 && processor.requestedOrder()==initialOrder && processor.requestedPostChains()==chains
                && std::abs(value("postBlend")-.375f)<.001f && std::abs(blend->getValue()-.375)<.001,
                "Browsing POST cases wrote parameters or changed the blend, assignment or rack order");
    }
    blend->setValue(initialBlend,juce::sendNotificationSync);
    serial->triggerClick();
    waitForNativeSpectrum([&]{return serial->getToggleState() && !blend->isVisible() && !caseA->isVisible() && !caseB->isVisible();},
                          "POST did not return to series");
    require(rail->isEnabled() && rail->getCurrentRangeStart()==0 && rail->getMaximumRangeLimit()==6
            && jump->getNumItems()==6 && processor.requestedPostChains()==original,"Serial POST did not restore the full rack");
    resetWord("postChainLo",lo);resetWord("postChainHi",hi);
    require(processor.requestedPostChains()==original,"POST serial restore failed");
}
inline int postPanels(ChimeraProcessor& processor,ChimeraEditor& editor,juce::Component& canvas,const juce::File& directory) {
    checkPostRackGeometry();
    tab(canvas,"POST");int cases=0;
    checkPostRoutingControls(processor,canvas);
    for(int scale=0;scale<2;++scale) {
        editor.setSize(scale?885:1180,scale?585:780);settle();
        for(int first=0;first<=spectralforge::postRack::lastFirst;++first) {
            if(first)stepPostRack(canvas,1);
            int visible=0;
            for(int section=0;section<6;++section) {
                require(find(canvas,"postModule"+juce::String(section))==nullptr,"Obsolete POST module rail remains in the rack overview");
                auto* expand=find<juce::TextButton>(canvas,"postExpand"+juce::String(section));
                require(expand && canvas.isParentOf(expand),"POST row has no ALL button on the editor canvas");
                // Native rows hide their whole panel. The editor need not have a desktop peer here.
                bool shown=true;
                for(juce::Component* c=expand;c!=&canvas;c=c->getParentComponent())shown=shown && c->isVisible();
                require(shown==spectralforge::postRack::inWindow(section,first),"POST row outside selected window");
                if(shown){++visible;inside(editor,*expand,"Rack ALL button exceeds scaled editor bounds");}
            }
            require(visible==4,"POST must show four full-size rack faces");
        }
        snapshot(editor,directory,scale?"Native-Post-Rack-Lower-75pct":"Native-Post-Rack-Lower");
        for(int i=0;i<spectralforge::postRack::lastFirst;++i)stepPostRack(canvas,-1);
        snapshot(editor,directory,scale?"Native-Post-Rack-75pct":"Native-Post-Rack");
        for(int section=0;section<3;++section) {
            auto* compact=find<PostNativePanel>(canvas,"postNativePanel"+juce::String(section));require(compact && compact->isVisible(),"POST rack does not show all three native modules together");
            require(compact->getHeight()==spectralforge::postHardware::stripHeight,"POST rack row no longer matches the compact hardware layout");inside(editor,*compact,"Compact POST module exceeds scaled editor bounds");
            auto* compactModel=find<juce::ComboBox>(*compact,spectralforge::postNativeModelID(section));require(compactModel!=nullptr,"Compact POST model selector missing");
            for(int model=0;model<spectralforge::postNativeModelsPerSection;++model) {
                compactModel->setSelectedId(model+1,juce::sendNotificationSync);settle();const auto& spec=spectralforge::postNativeModel(section,model);
                require(compactModel->getText()==spec.name,"POST model list contains a hardware reference");
                postModelPresentation(*compact,section,model);
                require(spectralforge::postNativeSelectedModel(processor.parameters().getRawParameterValue(spectralforge::postNativeModelID(section))->load(),
                            processor.parameters().getRawParameterValue(spectralforge::postNativeModelExtensionID(section))->load())==model,"POST model did not reach audio state");
                std::vector<NativeControlView*> overview;views(*compact,overview);int shown=0;
                for(auto* view:overview)if(view->isVisible()){++shown;inside(*compact,*view,"Compact POST control is clipped");inside(editor,*view,"Compact POST control exceeds scaled editor bounds");}
                require(shown==spectralforge::postHardware::stripFor(section+7,model).count,"Rack control count differs from the active bank");
                auto window=open(*compact,"postExpand"+juce::String(section),compact->getComponentID());auto* panel=dynamic_cast<PostNativePanel*>(spectralforge::ui::dialogContent(*window));
                require(panel && &panel->getLookAndFeel()==&editor.getLookAndFeel(),"Expanded POST lost its original control panel/style");
                if(section==0) {
                    auto* spectrum=find<spectralforge::DynamicsSpectrumPanel>(*panel,"postCompressorSpectrum");
                    require(spectrum && spectrum->isShowing() && spectrum->selectedStage()==spectralforge::DynamicsStage::postCompressor,
                            "POST compressor controls opened without their own spectrum");
                    require(spectrum->graphBounds().getHeight()>=140.f,"POST compressor spectrum plot is too small");
                    inside(*panel,*spectrum,"POST compressor spectrum is clipped");
                }
                auto* modelBox=find<juce::ComboBox>(*panel,spectralforge::postNativeModelID(section));require(modelBox && modelBox->getSelectedId()==model+1,"POST ALL opened the wrong model");
                postModelPresentation(*panel,section,model);
                checkPostSurface(*compact);checkPostSurface(*panel);
                const auto face=spectralforge::outboard::layout(section,model);
                if(section==0 && model==1) {
                    auto* plate=find<spectralforge::outboard::Surface>(*panel,"postNativeControls0");
                    require(plate,"Missing outboard surface");
                    const auto glass=plate->box(face.vu).reduced(12);
                    const auto image=plate->createComponentSnapshot(glass);
                    const auto lit=image.getPixelAt(image.getWidth()/4,image.getHeight()*3/4);
                    require(lit.getBrightness()>.45f,"The shadow opacity has darkened the VU panel");
                }
                std::vector<NativeControlView*> all;views(*panel,all);require((int)all.size()==spec.controlCount+2,"POST ALL omitted original controls or software trim/level");
                // A small display shortens the window; each control must then
                // scroll completely into view.
                auto* rack=find<juce::Viewport>(*panel,"postNativeViewport"+juce::String(section));require(rack,"POST ALL lost its control viewport");
                inside(*panel,*rack,"POST ALL viewport exceeds the expanded panel");
                const auto scrolled=rack->getViewPosition();
                for(auto* view:all){
                    require(view->isVisible(),"POST ALL contains a hidden original control");
                    rack->setViewPosition(rack->getViewedComponent()->getLocalArea(view,view->getLocalBounds()).getPosition());
                    inside(*rack,*view,"POST ALL control exceeds the expanded panel");
                }
                rack->setViewPosition(scrolled);
                for(int c=0;c<spec.controlCount;++c) {
                    const auto id=spectralforge::postNativeControlID(section,model,c);auto* view=find<NativeControlView>(*panel,id+"_control");
                    require(view && view->isVisible(),"POST original control missing from ALL");require(view->label.getText()==juce::String::fromUTF8(spec.controls[(size_t)c].label),"POST control label has invalid UTF-8 decoding");
                    require(view->isEnabled()==spec.controls[(size_t)c].connected,"Physical-only POST control is falsely interactive");const auto& control=spec.controls[(size_t)c];
                    if(control.kind==spectralforge::PostNativeControlKind::choice) {
                        const auto options=juce::StringArray::fromTokens(juce::String::fromUTF8(control.options),"|",{});require(view->choice.getNumItems()==options.size(),"POST choice option count mismatch");
                        for(int option=0;option<options.size();++option)require(view->choice.getItemText(option)==options[option],"POST choice option has invalid UTF-8 decoding");
                    }
                    if(control.connected) {
                        float target=0;
                        if(control.kind==spectralforge::PostNativeControlKind::knob){target=control.minimum+(control.maximum-control.minimum)*.61f;auto* slider=find<juce::Slider>(*view,id);require(slider!=nullptr,"POST knob widget missing");slider->setValue(target,juce::sendNotificationSync);target=(float)slider->getValue();}
                        else if(control.kind==spectralforge::PostNativeControlKind::choice){auto* choice=find<juce::ComboBox>(*view,id);require(choice!=nullptr,"POST choice widget missing");target=(float)(choice->getSelectedId()%choice->getNumItems());choice->setSelectedId((int)target+1,juce::sendNotificationSync);}
                        else {auto* button=find<juce::TextButton>(*view,id);require(button!=nullptr,"POST switch widget missing");target=button->getToggleState()?0.f:1.f;button->triggerClick();}
                        // A click is delivered through the message loop; wait for it rather than a fixed time.
                        auto* value=processor.parameters().getRawParameterValue(id);
                        for(int waited=0;std::abs(value->load()-target)>=.02f && waited<2000;waited+=15)settle(15);
                        require(std::abs(value->load()-target)<.02f,"POST ALL original control callback did not reach audio state");
                    }
                    ++cases;
                }
                auto* bypass=find<juce::TextButton>(*panel,spectralforge::postNativeBypassID(section,model));require(bypass!=nullptr,"Native POST bypass missing");
                const float before=processor.parameters().getRawParameterValue(spectralforge::postNativeBypassID(section,model))->load();bypass->triggerClick();settle();
                require((processor.parameters().getRawParameterValue(spectralforge::postNativeBypassID(section,model))->load()>.5f)!=(before>.5f),"Native POST ALL bypass callback not connected");
                auto* compactBypass=find<juce::TextButton>(*compact,spectralforge::postNativeBypassID(section,model));require(compactBypass && compactBypass->getToggleState()==bypass->getToggleState(),"POST compact and ALL power states disagree");
                if(scale==0 && ((section==0 && model==1)||(section==1 && model==2)||(section==2 && model==0)))snapshot(*panel,directory,section==0?"Native-Post-Bus":section==1?"Native-Post-Preamp":"Native-Post-EQ");
                close(window);
            }
        }
        for(int i=0;i<spectralforge::postRack::lastFirst;++i)stepPostRack(canvas,1);
        for(int section=3;section<6;++section) {
            const int family=section==3?10:section==4?1:2;
            if(family==1)set(processor,"delaysync",0);
            auto window=open(canvas,"postExpand"+juce::String(section),"postEffectDetail"+juce::String(family));auto& panel=*spectralforge::ui::dialogContent(*window);
            require(&panel.getLookAndFeel()==&editor.getLookAndFeel(),"Time/modulation ALL lost the rack style");
            auto* model=find<juce::ComboBox>(panel,spectralforge::modelFamilies[(size_t)family].parameter);require(model!=nullptr,"Time/modulation ALL model selector missing");
            for(int choice=0;choice<spectralforge::effectSelectableCount(family);++choice) {
                model->setSelectedId(choice+1,juce::sendNotificationSync);settle(35);
                require(model->getText()==spectralforge::effectFamilyMenuName(family,choice),"Time/modulation ALL model list exposes a hardware name");
                publicNameTests::componentText(panel,"time/modulation detail panel");
                checkPostSurface(panel);
                std::array<bool,3> occupied{};
                for(int i=0;i<3;++i) {
                    const int column=spectralforge::postMotion::compactPosition(family,choice,i);
                    require(juce::isPositiveAndBelow(column,3) && !occupied[size_t(column)],"Invalid or overlapping POST overview column");
                    occupied[size_t(column)]=true;
                }
                require(spectralforge::effectSelectedModel(family,processor.parameters().getRawParameterValue(spectralforge::modelFamilies[(size_t)family].parameter)->load(),
                            processor.parameters().getRawParameterValue(spectralforge::effectExtensionID(family))->load())==choice,"Time/modulation ALL model callback is disconnected");
            }
            const std::array<const char*,3> ids=family==10?std::array<const char*,3>{"chorusrate","chorusdepth","chorusmix"}:family==1?std::array<const char*,3>{"delaytime","delayfeedback","delaymix"}:std::array<const char*,3>{"reverbsize","reverbdamping","reverbmix"};
            std::vector<NativeControlView*> controls;views(panel,controls);require(controls.size()==(family==1?4u:family==2?6u+size_t(spectralforge::postReverbKeyPerSlot+spectralforge::postReverbShimmerPerSlot+spectralforge::postReverbCharacterPerSlot+spectralforge::postReverbControlsPerSlot+spectralforge::postReverbShapePerSlot+spectralforge::postReverbShapeMorePerSlot):3u),"Time/modulation ALL omitted a processor control");
            for(auto* view:controls){require(view->isVisible() || family==2,"Time/modulation ALL hides a control");inside(panel,*view,"Time/modulation ALL control exceeds panel bounds");}
            for(const auto* id:ids){auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr,"Time/modulation ALL knob missing");const auto& range=processor.parameters().getParameter(id)->getNormalisableRange();slider->setValue(range.start+(range.end-range.start)*.62,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(id)->load()-slider->getValue())<.02,"Time/modulation ALL knob did not reach audio state");}
            const auto powerID=family==10?"choruson":family==1?"delayon":"reverbon";auto* power=find<juce::TextButton>(panel,powerID);require(power!=nullptr,"Time/modulation ALL power missing");
            const bool before=processor.parameters().getRawParameterValue(powerID)->load()>.5f;power->triggerClick();settle();require((processor.parameters().getRawParameterValue(powerID)->load()>.5f)!=before,"Time/modulation ALL power callback is disconnected");
            if(family==1){auto* sync=find<juce::TextButton>(panel,"delaysync");require(sync!=nullptr,"Delay ALL is missing tempo sync");const bool beforeSync=processor.parameters().getRawParameterValue("delaysync")->load()>.5f;sync->triggerClick();settle();require((processor.parameters().getRawParameterValue("delaysync")->load()>.5f)!=beforeSync,"Delay ALL tempo sync is disconnected");}
            if(family==2) {
                // The reverb's tabs (docs/POST_REVERB_TABS.md): DECAY to MIX and the five added controls are always shown; SHAPE, CHARACTER and KEY show their own controls, one tab at a time.
                auto* rack=dynamic_cast<RackEffectDetailPanel*>(&panel);require(rack!=nullptr,"Reverb ALL is not the rack effect panel");
                const auto tab=[&](int which){auto* button=find<juce::TextButton>(panel,"reverbTab"+juce::String(which));require(button!=nullptr && button->isShowing(),"Reverb ALL is missing a tab");button->triggerClick();settle(60);require(rack->shownTab()==which && button->getToggleState(),"A reverb tab does not show itself as chosen");};
                {const auto shown=[&](const juce::String& parameter){for(auto* view:controls)if(view->getComponentID()==parameter+"_control")return view->isShowing();require(false,"Reverb ALL is missing a control");return false;};
                 for(int which=0;which<RackEffectDetailPanel::reverbTabCount;++which){tab(which);
                    require(shown(spectralforge::reverbDecayID(0)) && shown("reverbmix") && shown(spectralforge::reverbControlID(0,0)) && shown(spectralforge::reverbControlID(0,4)),"A reverb tab hides the controls that are always there");
                    require(shown(spectralforge::reverbShapeID(0,0))==(which==RackEffectDetailPanel::shapeTab) && shown(spectralforge::reverbShapeMoreID(0,3))==(which==RackEffectDetailPanel::shapeTab)
                        && shown(spectralforge::reverbCharacterID(0,0))==(which==RackEffectDetailPanel::characterTab) && shown(spectralforge::reverbShimmerID(0,1))==(which==RackEffectDetailPanel::characterTab)
                        && shown(spectralforge::reverbKeyID(0,0))==(which==RackEffectDetailPanel::keyTab) && shown(spectralforge::reverbKeyID(0,4))==(which==RackEffectDetailPanel::keyTab),"A reverb tab shows another tab's controls or hides its own");
                    auto* display=panel.findChildWithID(spectralforge::postSlotID(0,"reverbShapeDisplay"));require(display!=nullptr && display->isShowing()==(which==RackEffectDetailPanel::shapeTab),"The shape display is not on the SHAPE tab only");
                    int showing=0;for(auto* a:controls){if(!a->isShowing())continue;++showing;for(auto* b:controls)if(b!=a && b->isShowing())require(!a->getBounds().intersects(b->getBounds()),"Controls of a reverb tab overlap");if(display->isShowing())require(!a->getBounds().intersects(display->getBounds()),"The shape display covers a control");}
                    require(showing==9+(which==RackEffectDetailPanel::shapeTab?7:which==RackEffectDetailPanel::keyTab?7:5),"A reverb tab does not show nine controls and its own");}
                 // A tab whose controls act on the sound is marked, whichever tab is shown.
                 auto* keyButton=find<juce::TextButton>(panel,"reverbTab"+juce::String(int(RackEffectDetailPanel::keyTab)));tab(RackEffectDetailPanel::shapeTab);
                 set(processor,spectralforge::reverbKeyID(0,0),0.f);settle(200);require(keyButton->getButtonText()=="KEY" && !rack->tabActive(RackEffectDetailPanel::keyTab),"The KEY tab is marked with no key");
                 set(processor,spectralforge::reverbKeyID(0,0),.5f);settle(200);require(keyButton->getButtonText()!="KEY" && keyButton->getButtonText().startsWith("KEY") && rack->tabActive(RackEffectDetailPanel::keyTab),"The KEY tab is not marked while the key is on");
                 set(processor,spectralforge::reverbKeyID(0,0),0.f);settle(200);}
                // The reverb's added controls (docs/POST_REVERB_CONTROLS.md): each knob writes its parameter, FREEZE toggles it, none overlaps another.
                for(int i=0;i<spectralforge::postReverbControlsPerSlot;++i) {
                    const auto id=spectralforge::reverbControlID(0,i);const auto& spec=spectralforge::reverbControlSpecs[(size_t)i];const auto raw=[&]{return processor.parameters().getRawParameterValue(id)->load();};
                    if(spec.toggle){auto* button=find<juce::TextButton>(panel,id);require(button!=nullptr && button->isShowing(),"Reverb ALL is missing FREEZE");const bool was=raw()>.5f;button->triggerClick();settle();require((raw()>.5f)!=was,"Reverb ALL FREEZE callback is disconnected");button->triggerClick();settle();require((raw()>.5f)==was,"Reverb ALL FREEZE does not switch back");}
                    else {auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing an added knob");const double target=spec.minimum+(spec.maximum-spec.minimum)*.62;slider->setValue(target,juce::sendNotificationSync);
                        require(std::abs(raw()-float(target))<(spec.maximum-spec.minimum)*.01f,"Reverb ALL added knob callback is disconnected");}
                }
                tab(RackEffectDetailPanel::shapeTab);
                // The tempo shape (docs/POST_REVERB_SHAPE.md): both menus list their choices and write their parameter; the depth knob writes its.
                for(const int menu:{0,2}) {
                    const auto id=spectralforge::reverbShapeID(0,menu);auto* box=find<juce::ComboBox>(panel,id);require(box!=nullptr && box->isShowing(),"Reverb ALL is missing a shape menu");
                    const auto choices=menu==0?spectralforge::reverbShapeChoices():spectralforge::reverbShapeLengthChoices();require(box->getNumItems()==choices.size(),"A reverb shape menu does not list its choices");
                    for(int choice=0;choice<choices.size();++choice){box->setSelectedId(choice+1,juce::sendNotificationSync);settle(20);require(box->getText()==choices[choice] && juce::roundToInt(processor.parameters().getRawParameterValue(id)->load())==choice,"A reverb shape menu callback is disconnected");}
                    box->setSelectedId(menu==0?1:spectralforge::reverbShapeDefaultLength+1,juce::sendNotificationSync);settle(20);
                }
                {const auto id=spectralforge::reverbShapeID(0,1);auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing the shape depth");slider->setValue(.62,juce::sendNotificationSync);
                 require(std::abs(processor.parameters().getRawParameterValue(id)->load()-.62f)<.01f,"Reverb ALL shape depth callback is disconnected");}
                tab(RackEffectDetailPanel::shapeTab);
                // More of the shape (docs/POST_REVERB_SHAPE_MORE.md): UNIT chooses bars or seconds and greys the length not in use; SECONDS, CURVE and MORPH write their parameters.
                {const auto unitID=spectralforge::reverbShapeMoreID(0,0);auto* unit=find<juce::ComboBox>(panel,unitID);auto* length=find<juce::ComboBox>(panel,spectralforge::reverbShapeID(0,2));auto* seconds=find<juce::Slider>(panel,spectralforge::reverbShapeMoreID(0,1));
                 require(unit!=nullptr && unit->isShowing() && unit->getNumItems()==2 && length!=nullptr && seconds!=nullptr && seconds->isShowing(),"Reverb ALL is missing the shape's unit or its length in seconds");
                 unit->setSelectedId(2,juce::sendNotificationSync);settle(200);require(juce::roundToInt(processor.parameters().getRawParameterValue(unitID)->load())==1 && seconds->isEnabled() && !length->isEnabled(),"Reverb ALL shape unit Seconds does not enable SECONDS and grey LENGTH");
                 seconds->setValue(2.5,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(spectralforge::reverbShapeMoreID(0,1))->load()-2.5f)<.01f,"Reverb ALL shape SECONDS callback is disconnected");
                 {auto* display=dynamic_cast<ReverbShapeDisplay*>(panel.findChildWithID(spectralforge::postSlotID(0,"reverbShapeDisplay")));require(display!=nullptr,"Reverb ALL is missing the shape display");display->refresh();
                  require(display->shownInSeconds() && std::abs(display->shownSeconds()-2.5f)<.01f && display->shownDivisions()==4,"The reverb shape display does not show a length in seconds");}
                 unit->setSelectedId(1,juce::sendNotificationSync);settle(200);require(!seconds->isEnabled() && length->isEnabled(),"Reverb ALL shape unit Bars does not enable LENGTH and grey SECONDS");
                 for(const int control:{2,3}){const auto id=spectralforge::reverbShapeMoreID(0,control);auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing CURVE or MORPH");
                    slider->setValue(.5,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(id)->load()-.5f)<.01f,"Reverb ALL CURVE or MORPH callback is disconnected");
                    require(slider->isDoubleClickReturnEnabled() && slider->getDoubleClickReturnValue()==0,"Reverb ALL CURVE or MORPH does not return to 0 on a double-click");}
                 {auto* display=dynamic_cast<ReverbShapeDisplay*>(panel.findChildWithID(spectralforge::postSlotID(0,"reverbShapeDisplay")));set(processor,spectralforge::reverbShapeID(0,0),float(spectralforge::reverbShapeRise));set(processor,spectralforge::reverbShapeID(0,1),1.f);settle(60);display->refresh();
                  require(std::abs(display->shownCurve()-.5f)<.01f && display->shownLevel(.25)<spectralforge::reverbShapeLevel(spectralforge::reverbShapeRise,.25)-.02f,"The reverb shape display does not draw the curve");
                  set(processor,spectralforge::reverbShapeMoreID(0,2),0.f);set(processor,spectralforge::reverbShapeID(0,0),0.f);settle(60);}}
                tab(RackEffectDetailPanel::characterTab);
                // Character (docs/POST_REVERB_CHARACTER.md): the converter menu lists its choices and writes its parameter; DIRT and DRIFT write theirs and return to 0.
                {const auto id=spectralforge::reverbCharacterID(0,0);auto* box=find<juce::ComboBox>(panel,id);require(box!=nullptr && box->isShowing() && box->getNumItems()==spectralforge::reverbConverterCount,"Reverb ALL is missing the converter menu or one of its choices");
                 for(int choice=0;choice<spectralforge::reverbConverterCount;++choice){box->setSelectedId(choice+1,juce::sendNotificationSync);settle(20);require(box->getText()==spectralforge::reverbConverterChoices()[choice] && juce::roundToInt(processor.parameters().getRawParameterValue(id)->load())==choice,"Reverb ALL converter callback is disconnected");}
                 box->setSelectedId(1,juce::sendNotificationSync);settle(20);
                 for(const int control:{1,2}){const auto knob=spectralforge::reverbCharacterID(0,control);auto* slider=find<juce::Slider>(panel,knob);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing DIRT or DRIFT");
                    slider->setValue(.62,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(knob)->load()-.62f)<.01f,"Reverb ALL DIRT or DRIFT callback is disconnected");
                    require(slider->isDoubleClickReturnEnabled() && slider->getDoubleClickReturnValue()==0,"Reverb ALL DIRT or DRIFT does not return to 0 on a double-click");}}
                tab(RackEffectDetailPanel::characterTab);
                // Shimmer (docs/POST_REVERB_SHIMMER.md): AMOUNT writes its parameter and returns to 0; INTERVAL lists its choices and writes its.
                {const auto id=spectralforge::reverbShimmerID(0,0);auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing the shimmer's AMOUNT");
                 slider->setValue(.62,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(id)->load()-.62f)<.01f,"Reverb ALL shimmer AMOUNT callback is disconnected");
                 require(slider->isDoubleClickReturnEnabled() && slider->getDoubleClickReturnValue()==0,"Reverb ALL shimmer AMOUNT does not return to 0 on a double-click");
                 const auto menu=spectralforge::reverbShimmerID(0,1);auto* box=find<juce::ComboBox>(panel,menu);require(box!=nullptr && box->isShowing() && box->getNumItems()==spectralforge::reverbShimmerIntervalCount,"Reverb ALL is missing the shimmer's INTERVAL or one of its choices");
                 for(int choice=0;choice<spectralforge::reverbShimmerIntervalCount;++choice){box->setSelectedId(choice+1,juce::sendNotificationSync);settle(20);require(box->getText()==spectralforge::reverbShimmerIntervalChoices()[choice] && juce::roundToInt(processor.parameters().getRawParameterValue(menu)->load())==choice,"Reverb ALL shimmer INTERVAL callback is disconnected");}
                 box->setSelectedId(1,juce::sendNotificationSync);settle(20);}
                tab(RackEffectDetailPanel::keyTab);
                // Key (docs/POST_REVERB_KEY.md): AMOUNT, TUNE and RING write their parameters and return to their defaults; ROOT and SCALE list their choices and write theirs.
                {for(const int control:{0,3,4}){const auto id=spectralforge::reverbKeyID(0,control);auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing a key knob");
                    const double target=control==3?25.0:.62;slider->setValue(target,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(id)->load()-float(target))<(control==3?1.f:.01f),"Reverb ALL key knob callback is disconnected");
                    require(slider->isDoubleClickReturnEnabled() && std::abs(slider->getDoubleClickReturnValue()-(control==4?.5:0.))<1e-9,"Reverb ALL key knob does not return to its default on a double-click");}
                 for(const int control:{1,2}){const auto id=spectralforge::reverbKeyID(0,control);auto* box=find<juce::ComboBox>(panel,id);const auto choices=control==1?spectralforge::reverbKeyRootChoices():spectralforge::reverbKeyScaleChoices();
                    require(box!=nullptr && box->isShowing() && box->getNumItems()==choices.size(),"Reverb ALL is missing the key's ROOT or SCALE or one of its choices");
                    for(int choice=0;choice<choices.size();++choice){box->setSelectedId(choice+1,juce::sendNotificationSync);settle(20);require(box->getText()==choices[choice] && juce::roundToInt(processor.parameters().getRawParameterValue(id)->load())==choice,"Reverb ALL key menu callback is disconnected");}
                    box->setSelectedId(1,juce::sendNotificationSync);settle(20);}}
                // The key from MIDI (docs/POST_REVERB_KEY_MIDI.md): FROM MIDI writes its parameter; ROOT and SCALE are greyed once it is on and a note has been played, and not before.
                tab(RackEffectDetailPanel::keyTab);
                {const auto id=spectralforge::reverbKeyMidiID(0);auto* button=find<juce::TextButton>(panel,id);auto* root=find<juce::ComboBox>(panel,spectralforge::reverbKeyID(0,1));auto* scaleBox=find<juce::ComboBox>(panel,spectralforge::reverbKeyID(0,2));
                 require(button!=nullptr && button->isShowing() && root!=nullptr && scaleBox!=nullptr,"Reverb ALL is missing the key's FROM MIDI switch");
                 const auto raw=[&]{return processor.parameters().getRawParameterValue(id)->load()>.5f;};const bool was=raw();
                 if(!was){button->triggerClick();settle(200);}require(raw(),"Reverb ALL key FROM MIDI callback is disconnected");
                 if(processor.reverbKeyNotesPlayed()==0)require(root->isEnabled() && scaleBox->isEnabled(),"ROOT and SCALE are greyed before any note was played");
                 // The notes reach the plugin in an audio block: this suite's processor has not been asked to play yet, so it is prepared for the one block.
                 {processor.setRateAndBufferSizeDetails(48000,64);processor.prepareToPlay(48000,64);juce::AudioBuffer<float> block(2,64);block.clear();juce::MidiBuffer notes;notes.addEvent(juce::MidiMessage::noteOn(1,57,.8f),0);notes.addEvent(juce::MidiMessage::noteOn(1,64,.8f),1);processor.processBlock(block,notes);}
                 settle(200);require(processor.reverbKeyNotesPlayed()==((1<<9)|(1<<4)) && !root->isEnabled() && !scaleBox->isEnabled() && root->getTooltip().contains("A") && root->getTooltip().contains("E"),"ROOT and SCALE are not greyed, or do not tell the notes, once the key comes from MIDI");
                 button->triggerClick();settle(200);require(!raw() && root->isEnabled() && scaleBox->isEnabled(),"Reverb ALL key FROM MIDI does not switch off again");}
                // The key found from the playing (docs/POST_REVERB_KEY_AUTO.md): AUTO writes its parameter; while no key is found the line under
                // the row says it is listening and ROOT and SCALE stay in use; with AUTO off the line is empty.
                {const auto id=spectralforge::reverbKeyAutoID(0);auto* button=find<juce::TextButton>(panel,id);auto* line=find<juce::Label>(panel,"reverbKeyFound");auto* root=find<juce::ComboBox>(panel,spectralforge::reverbKeyID(0,1));
                 require(button!=nullptr && button->isShowing() && line!=nullptr && line->isShowing() && root!=nullptr,"Reverb ALL is missing the key's AUTO switch or its line");
                 const auto raw=[&]{return processor.parameters().getRawParameterValue(id)->load()>.5f;};
                 if(raw()){button->triggerClick();settle(200);}require(!raw() && line->getText().isEmpty(),"Reverb ALL key AUTO line is not empty while AUTO is off");
                 button->triggerClick();settle(200);require(raw(),"Reverb ALL key AUTO callback is disconnected");
                 if(processor.reverbKeyFound(0)<0)require(line->getText().containsIgnoreCase("listening") && root->isEnabled(),"Reverb ALL key AUTO does not say it is listening, or greys ROOT before a key is found");
                 else require(line->getText().contains(spectralforge::reverbKeyFoundName(processor.reverbKeyFound(0))) && !root->isEnabled(),"Reverb ALL key AUTO does not show the key found");
                 button->triggerClick();settle(200);require(!raw() && line->getText().isEmpty() && root->isEnabled(),"Reverb ALL key AUTO does not switch off again");}
                tab(RackEffectDetailPanel::shapeTab);
                // A drawn shape (docs/POST_REVERB_DRAW.md): DRAW switches it on; a point in the display sets the step under it to the level at its height; TYPE is greyed meanwhile.
                {auto* display=dynamic_cast<ReverbShapeDisplay*>(panel.findChildWithID(spectralforge::postSlotID(0,"reverbShapeDisplay")));require(display!=nullptr,"Reverb ALL is missing the shape display");
                 const auto switchID=spectralforge::reverbDrawID(0,0);auto* button=find<juce::TextButton>(panel,switchID);auto* type=find<juce::ComboBox>(panel,spectralforge::reverbShapeID(0,0));
                 require(button!=nullptr && button->isShowing() && type!=nullptr && display->getLocalBounds().contains(button->getBounds()),"Reverb ALL is missing the DRAW switch");
                 const auto raw=[&](int step){return processor.parameters().getRawParameterValue(spectralforge::reverbDrawID(0,step))->load();};
                 const auto point=[&](int step,float level){const auto area=display->plot();return juce::Point<float>(area.getX()+area.getWidth()*(float(step-1)+.5f)/16.f,area.getBottom()-area.getHeight()*level);};
                 display->drawAt(point(3,.25f));display->endDraw();require(raw(3)==1,"The shape display draws while DRAW is off");
                 button->triggerClick();settle(200);display->refresh();require(raw(0)>.5f && display->shownDrawn() && !type->isEnabled(),"Reverb ALL DRAW does not switch the drawn shape on and grey TYPE");
                 display->drawAt(point(3,.25f));display->drawAt(point(4,.75f));display->drawAt(point(16,0.f));display->endDraw();settle(40);display->refresh();
                 require(std::abs(raw(3)-.25f)<.02f && std::abs(raw(4)-.75f)<.02f && raw(16)<.02f && raw(1)==1 && std::abs(display->shownStep(2)-.25f)<.02f,"Drawing in the shape display does not set the steps under the points");
                 set(processor,spectralforge::reverbShapeID(0,1),1.f);set(processor,spectralforge::reverbShapeMoreID(0,2),0.f);settle(60);display->refresh();
                 require(std::abs(display->shownLevel(2.5/16.)-.25f)<.02f && std::abs(display->shownLevel(3.5/16.)-.75f)<.02f,"The shape display does not show the drawn steps as the level");
                 if(scale==0)snapshot(panel,directory,"Native-Post-Reverb-ALL-Drawn");
                 for(int step=1;step<=16;++step)set(processor,spectralforge::reverbDrawID(0,step),1.f);
                 button->triggerClick();settle(200);display->refresh();require(raw(0)<.5f && !display->shownDrawn() && type->isEnabled(),"Reverb ALL DRAW does not switch the drawn shape off again");}
                // DECAY (docs/POST_REVERB_DECAY.md): at its lowest it reads SIZE, above it reads seconds and writes its parameter; a double-click returns it.
                {const auto id=spectralforge::reverbDecayID(0);auto* slider=find<juce::Slider>(panel,id);require(slider!=nullptr && slider->isShowing(),"Reverb ALL is missing DECAY");
                 const auto raw=[&]{return processor.parameters().getRawParameterValue(id)->load();};
                 slider->setValue(0,juce::sendNotificationSync);require(raw()==0 && slider->getTextFromValue(slider->getValue())=="SIZE","Reverb ALL DECAY at its lowest does not read SIZE");
                 slider->setValue(2.5,juce::sendNotificationSync);require(std::abs(raw()-2.5f)<.01f && slider->getTextFromValue(slider->getValue())=="2.50 s","Reverb ALL DECAY does not write and read seconds");
                 require(slider->isDoubleClickReturnEnabled() && slider->getDoubleClickReturnValue()==0,"Reverb ALL DECAY does not return to SIZE on a double-click");}
                tab(RackEffectDetailPanel::shapeTab);
                // The shape display draws what the three shape controls say, and follows them.
                {auto* display=dynamic_cast<ReverbShapeDisplay*>(panel.findChildWithID(spectralforge::postSlotID(0,"reverbShapeDisplay")));require(display!=nullptr && display->isShowing(),"Reverb ALL is missing the shape display");
                 const auto choose=[&](int shape,float depth,int length){set(processor,spectralforge::reverbShapeID(0,0),float(shape));set(processor,spectralforge::reverbShapeID(0,1),depth);set(processor,spectralforge::reverbShapeID(0,2),float(length));settle(60);display->refresh();};
                 choose(spectralforge::reverbShapeChop,1.f,3);
                 require(display->shownShape()==spectralforge::reverbShapeChop && display->shownLength()==3 && display->shownLevel(.25)==1.f && display->shownLevel(.75)==0.f,"The reverb shape display does not draw the chosen shape and length");
                 choose(spectralforge::reverbShapeChop,.5f,0);require(std::abs(display->shownLevel(.75)-.5f)<1e-4f && display->shownLength()==0,"The reverb shape display does not draw the depth");
                 choose(spectralforge::reverbShapeRise,.8f,spectralforge::reverbShapeDefaultLength);if(scale==0)snapshot(panel,directory,"Native-Post-Reverb-ALL-Shape");
                 choose(spectralforge::reverbShapeOff,.62f,spectralforge::reverbShapeDefaultLength);require(display->shownShape()==spectralforge::reverbShapeOff && display->shownLevel(.75)==1.f,"The reverb shape display does not show Off as level");
                 require(panel.getLocalBounds().contains(display->getBounds()) && display->plot().getWidth()>150.f && display->plot().getHeight()>80.f,"The reverb shape display is outside the panel or too small");
                 for(auto* view:controls)require(!view->isShowing() || !view->getBounds().intersects(display->getBounds()),"The reverb shape display covers a control");}
                for(size_t a=0;a<controls.size();++a)for(size_t b=a+1;b<controls.size();++b)require(!controls[a]->isShowing() || !controls[b]->isShowing() || !controls[a]->getBounds().intersects(controls[b]->getBounds()),"Reverb ALL controls overlap");
                // Every row is there: no control reaches past the panel, and the window shows the whole panel, without scrolling
                // where the display has room for it and in its scrolling frame where it has not.
                // A window manager may size the window a moment after it opens, so the check waits up to two seconds for it.
                const auto wholeWindow=[&]{
                    if(auto* frame=dynamic_cast<spectralforge::ui::AccessibleViewport*>(window->getContentComponent())) {
                        const auto* display=juce::Desktop::getInstance().getDisplays().getDisplayForRect(window->getScreenBounds());
                        if(frame->getViewedComponent()!=&panel || display==nullptr || display->userArea.getHeight()>=panel.getHeight()+56 || frame->getMaximumVisibleHeight()<150)return false;   // framed only where the display is too low, and with room to work in
                    } else if(window->getContentComponent()!=&panel || !window->getLocalBounds().contains(window->getLocalArea(&panel,panel.getLocalBounds())))return false;
                    for(auto* view:controls)if(!panel.getLocalBounds().contains(view->getBounds()))return false;
                    return true;};
                for(const auto deadline=juce::Time::getMillisecondCounterHiRes()+2000;!wholeWindow() && juce::Time::getMillisecondCounterHiRes()<deadline;)settle(50);
                int lowest=0;for(auto* view:controls)lowest=juce::jmax(lowest,view->getBottom());
                require(wholeWindow(),("Reverb ALL does not show every row: panel "+panel.getBounds().toString()+", window "+window->getBounds().toString()+", lowest control ends at "+juce::String(lowest)).toRawUTF8());
            }
            if(scale==0 && family==2)for(int which=RackEffectDetailPanel::reverbTabCount-1;which>=0;--which){if(auto* button=find<juce::TextButton>(panel,"reverbTab"+juce::String(which))){button->triggerClick();settle(120);}
                // The KEY tab is pictured with AUTO on, so that its line is in the picture.
                auto* keyAuto=which==RackEffectDetailPanel::keyTab?processor.parameters().getParameter(spectralforge::reverbKeyAutoID(0)):nullptr;if(keyAuto){keyAuto->setValueNotifyingHost(1.f);settle(250);}
                snapshot(panel,directory,which==0?"Native-Post-Reverb-Tab-Shape":which==1?"Native-Post-Reverb-Tab-Character":"Native-Post-Reverb-Tab-Key");
                if(keyAuto){keyAuto->setValueNotifyingHost(0.f);settle(120);}}
            if(scale==0)snapshot(panel,directory,section==3?"Native-Post-Modulation-ALL":section==4?"Native-Post-Delay-ALL":"Native-Post-Reverb-ALL");close(window);
        }
        for(int i=0;i<spectralforge::postRack::lastFirst;++i)stepPostRack(canvas,-1);
    }
    editor.setSize(1180,780);settle();return cases;
}
inline void dialogTeardown() {
    auto processor=std::make_unique<ChimeraProcessor>();auto editor=std::make_unique<ChimeraEditor>(*processor);auto* canvas=editorSurface(*editor);tab(*canvas,"POST");
    std::vector<juce::Component::SafePointer<juce::DialogWindow>> windows;
    for(int section=0;section<6;++section){if(section>=spectralforge::postRack::visibleRows)stepPostRack(*canvas,1);const int family=section==3?10:section==4?1:2;windows.push_back(open(*canvas,"postExpand"+juce::String(section),section<3?"postNativePanel"+juce::String(section):"postEffectDetail"+juce::String(family)));}
    editor.reset();settle();for(auto window:windows)require(window==nullptr,"Editor destruction left an ALL window or live parameter attachment");
}
inline void dynamicsEditors(const juce::File& directory,bool queueStress=false) {
    using namespace spectralforge;
    auto storage=std::make_unique<ChimeraProcessor>();auto& processor=*storage;
    constexpr std::array<int,5> models{6,7,8,9,10};
    for(int owner=0;owner<5;++owner)processor.setPedalModel(owner,models[(size_t)owner]);
    processor.movePedal(1,-1); // Display position zero now belongs to stable owner one.
    set(processor,"mode",0);set(processor,"oversampling",0);set(processor,"ampon1",0);
    processor.prepareToPlay(48000,256);
    auto editor=std::make_unique<ChimeraEditor>(processor);
    editor->addToDesktop(juce::ComponentPeer::windowIsTemporary);editor->setVisible(true);settle(90);
    auto* canvas=editorSurface(*editor);require(canvas,"Native dynamics canvas missing");
    auto* board=find<PedalBoardPanel>(*canvas,"universalPedalBoard");require(board,"Native dynamics PRE board missing");
    const auto values=[&]{std::vector<float> result;for(auto* p:processor.getParameters())result.push_back(p->getValue());return result;};
    struct Writes final:juce::AudioProcessorListener {
        ChimeraProcessor& processor;int changes{},gestures{};
        explicit Writes(ChimeraProcessor& p):processor(p){processor.addListener(this);}
        ~Writes() override {processor.removeListener(this);}
        void audioProcessorParameterChanged(juce::AudioProcessor*,int,float) override {++changes;}
        void audioProcessorChanged(juce::AudioProcessor*,const ChangeDetails&) override {}
        void audioProcessorParameterChangeGestureBegin(juce::AudioProcessor*,int) override {++gestures;}
        void audioProcessorParameterChangeGestureEnd(juce::AudioProcessor*,int) override {++gestures;}
    };
    const auto navigate=[&](auto&& action) {
        const auto before=values();Writes writes(processor);action();settle(60);
        require(values()==before && writes.changes==0 && writes.gestures==0,
                "Native dynamics navigation changed an audio parameter or sent a host gesture");
    };
    int64_t samplePosition=0;
    const auto audio=[&] {
        juce::AudioBuffer<float> block(2,256);juce::MidiBuffer midi;
        for(int chunk=0;chunk<32;++chunk) {
            if(chunk%8==0)prepareDynamicsCapture(processor);
            for(int i=0;i<256;++i,++samplePosition) {
                const double phase=juce::MathConstants<double>::twoPi*double(samplePosition)/48000.;
                const float value=.16f*float(std::sin(375.*phase))+.04f*float(std::sin(6000.*phase));
                block.setSample(0,i,value);block.setSample(1,i,-value*.8f);
            }
            processor.processBlock(block,midi);
            if((chunk+1)%8==0)settle(45);
        }
        consumeSpectrumAudio(processor.dynamicsAnalysis().fifo);
    };
    const auto spectrumIn=[&](juce::Component& panel,const char* id,DynamicsStage stage) {
        auto* spectrum=find<DynamicsSpectrumPanel>(panel,id);
        require(spectrum && spectrum->isShowing() && spectrum->selectedStage()==stage,
                "Native dynamics adjustment lacks the selected module's visible spectrum");
        require(spectrum->getLocalBounds().toFloat().contains(spectrum->graphBounds()) && spectrum->graphBounds().getHeight()>=120.f,
                "Native dynamics plot is clipped or too small");
        inside(panel,*spectrum,"Native dynamics spectrum exceeds its editor");
        for(const char* key:{"live","input","output","freeze","resolution","smoothing"}) {
            auto* control=find(*spectrum,"commonDynamics.spectrum."+juce::String(key));
            require(control && control->isShowing(),"Native dynamics spectrum display control is hidden");
            inside(*spectrum,*control,"Native dynamics spectrum toolbar is clipped");
        }
        return spectrum;
    };
    int preCases=0,postCases=0;
    for(int scale:{75,100,125,150}) {
        processor.setPedalBoardEnabled(false);settle();
        navigate([&]{
            editor->setSize(1180*scale/100,780*scale/100);
            if(queueStress && scale==75) {
                // A bounded native message backlog, without replacing the event
                // pump or calling a product timer/refresh/navigation callback.
                for(int i=0;i<32;++i)
                    require(juce::MessageManager::callAsync([]{juce::Thread::sleep(10);}),"Could not enqueue navigation backlog");
            }
            tab(*canvas,"PRE");board->navigateOwner(-1);
        });
        auto* entry=find<juce::TextButton>(*board,"boardDetailAt0");
        if(!entry || !entry->isShowing() || !entry->isEnabled()) {
            auto* selected=find<juce::TextButton>(*canvas,"path.pre");
            const auto state=processor.pedalBoardState();
            std::cerr<<"PRE ENTRY state scale="<<scale<<" stress="<<queueStress
                     <<" preSelected="<<(selected && selected->getToggleState())
                     <<" boardVisible="<<board->isVisible()<<" boardShowing="<<board->isShowing()
                     <<" entryVisible="<<(entry && entry->isVisible())
                     <<" entryShowing="<<(entry && entry->isShowing())
                     <<" entryEnabled="<<(entry && entry->isEnabled())
                     <<" ownerAt0="<<state.order[0]<<" modelAt0="<<state.instances[(size_t)state.order[0]].model<<'\n';
        }
        require(entry && entry->isShowing() && entry->isEnabled(),"Reordered PRE compressor has no visible spectrum entry");
        navigate([&]{entry->triggerClick();});
        require(processor.dynamicsAnalysis().preOwner.load()==1 && !processor.pedalBoardState().enabled,
                "PRE spectrum entry selected a display position as owner or activated the disabled board");
        auto* inactivePre=spectrumIn(*board,"boardCompressorSpectrum",DynamicsStage::preCompressor);audio();
        auto* preStatus=find<juce::Label>(*board,"boardCompressorStatus");
        require(!inactivePre->analyzerHasData() && preStatus && preStatus->isShowing() && preStatus->getText().contains("INACTIVE"),
                "Inactive native PRE compressor displayed the legacy path's audio or omitted its inactive state");
        navigate([&]{require(!board->openCompressorDetails(pedalBoardCapacity),"Invalid PRE compressor owner was accepted");});
        require(processor.dynamicsAnalysis().preOwner.load()==1,"Invalid owner navigation changed the displayed compressor");
        for(int owner=0;owner<5;++owner) {
            navigate([&]{require(board->openCompressorDetails(owner),"Existing PRE compressor editor is inaccessible");});
            auto* spectrum=spectrumIn(*board,"boardCompressorSpectrum",DynamicsStage::preCompressor);
            require(spectrum->preOwner()==owner && processor.dynamicsAnalysis().preOwner.load()==owner && processor.dynamicsAnalysis().uiConsumer==spectrum,
                    "PRE editor observes a different stable owner or shares its FIFO consumer");
            require(!spectrum->isSnapshotFrozen() && !spectrum->analyzerHasData(),"PRE owner switch retained another compressor's snapshot");
            auto* title=find<juce::Label>(*board,"boardDetailTitle");
            require(title && title->getText()==pedalMenuName(models[(size_t)owner]),"PRE owner editor shows the wrong model caption");
            auto* viewport=find<juce::Viewport>(*board,"boardDetailViewport");
            auto* content=find(*board,"boardDetailControls");require(viewport && content,"PRE spectrum editor lost its control viewport");
            require(viewport->getY()>=spectrum->getBottom(),"PRE controls overlap the spectrum");
            inside(*editor,*spectrum,"PRE spectrum exceeds the scaled editor");
            const auto& model=pedalModel(models[(size_t)owner]);
            for(int c=0;c<model.controlCount;++c) {
                const auto id=pedalControlID(owner,models[(size_t)owner],c);auto* knob=find<juce::Slider>(*content,id);
                require(knob && knob->isShowing() && knob->isEnabled()==model.controls[(size_t)c].connected,
                        "PRE spectrum editor lost an original control or enabled a hardware-only control");
                navigate([&]{viewport->setViewPosition(0,knob->getY());});
                require(viewport->getViewArea().contains(knob->getBounds()),"PRE spectrum editor cannot scroll an entire control into view");
                inside(*editor,*knob,"PRE compressor control exceeds the scaled editor");
                require(spectrum->isShowing(),"Scrolling PRE controls hid the spectrum");
                if(model.controls[(size_t)c].connected) {
                    const auto* parameter=processor.parameters().getRawParameterValue(id);const float before=parameter->load();
                    const int key=before<model.controls[(size_t)c].maximum?juce::KeyPress::upKey:juce::KeyPress::downKey;
                    require(knob->keyPressed(juce::KeyPress(key)),"Visible PRE compressor keyboard edit was not accepted");
                    require(parameter->load()!=before && std::abs(parameter->load()-knob->getValue())<.002f,
                            "PRE spectrum editor control did not update its exact model/owner bank");
                    require(processor.pedalBoardState().enabled,"A deliberate PRE compressor edit failed to activate its board");
                }
                ++preCases;
            }
            navigate([&]{viewport->setViewPosition(0,0);});audio();
            if(!spectrum->analyzerHasData() || spectrum->analysisSampleRate()!=48000.)
                std::cerr<<"PRE spectrum owner="<<owner<<" scale="<<scale<<" data="<<spectrum->analyzerHasData()
                         <<" frames="<<spectrum->fftFrames()<<" rate="<<spectrum->analysisSampleRate()
                         <<" drain="<<spectrum->isWaitingForFreshCapture()<<" enabled="<<processor.dynamicsAnalysis().fifo.enabled.load()
                         <<" pending="<<processor.dynamicsAnalysis().fifo.pendingSamples()<<'\n';
            require(spectrum->analyzerHasData() && spectrum->fftFrames()>0 && spectrum->analysisSampleRate()==48000.,
                    "PRE spectrum editor did not receive real module input/output audio");
            snapshot(*editor,directory,("Native-PRE-Spectrum-owner"+juce::String(owner)+"-"+juce::String(scale)).toRawUTF8());
            navigate([&]{spectrum->setSnapshotFrozen(true);});require(spectrum->isSnapshotFrozen(),"Measured PRE frame could not freeze");
        }
        processor.setPedalBoardEnabled(false);settle(160);audio();
        require(!inactivePre->isSnapshotFrozen() && !inactivePre->analyzerHasData() && preStatus->getText().contains("INACTIVE"),
                "Disabling the native PRE board retained a frozen frame or captured the legacy compressor");
        navigate([&]{board->navigateOwner(-1);});
        require(processor.dynamicsAnalysis().uiConsumer==nullptr && !processor.dynamicsAnalysis().fifo.enabled.load(),
                "Leaving PRE details left an active spectrum consumer");
        for(int model=0;model<3;++model) {
            set(processor,postNativeModelID(0),float(model));set(processor,postNativeModeID(0),0);settle();
            if(scale==75) {
                // Reproduce the logical content size of a scaled dialog
                // constrained by a small display, on every platform.
                PostNativePanel compact(processor,0,true);compact.setSize(780,420);compact.refresh();
                auto* viewport=find<juce::Viewport>(compact,"postNativeViewport0");
                auto* spectrum=find<DynamicsSpectrumPanel>(compact,"postCompressorSpectrum");
                require(viewport && spectrum && spectrum->graphBounds().getHeight()>=120.f
                        && viewport->getY()>=spectrum->getBottom(),"Compact POST layout lost its full spectrum");
                std::vector<NativeControlView*> controls;views(compact,controls);
                require(controls.size()==size_t(postNativeModel(0,model).controlCount+2),"Compact POST layout omitted controls");
                for(auto* control:controls) {
                    viewport->setViewPosition(0,control->getY());
                    require(viewport->getViewArea().contains(control->getBounds()),"Display-constrained POST viewport clips a full control");
                }
            }
            juce::Component::SafePointer<juce::DialogWindow> window;
            navigate([&]{tab(*canvas,"POST");window=open(*canvas,"postExpand0","postNativePanel0");});
            auto* full=dynamic_cast<PostNativePanel*>(spectralforge::ui::dialogContent(*window));require(full,"POST spectrum editor content missing");
            auto* spectrum=spectrumIn(*full,"postCompressorSpectrum",DynamicsStage::postCompressor);
            require(processor.parameters().getRawParameterValue(postNativeModeID(0))->load()==0,
                    "Opening POST compressor details activated a compatibility bank");
            require(spectrum->postNativeSource()==1 && processor.dynamicsAnalysis().postNativeSource.load()==1,
                    "Native POST editor did not select the native source identity");
            audio();auto* postStatus=find<juce::Label>(*full,"postCompressorStatus");
            require(!spectrum->analyzerHasData() && postStatus && postStatus->isShowing() && postStatus->getText().contains("INACTIVE"),
                    "Inactive native POST editor displayed legacy compressor audio or omitted its inactive state");
            auto* viewport=find<juce::Viewport>(*full,"postNativeViewport0");require(viewport && viewport->getY()>=spectrum->getBottom(),"POST controls overlap the spectrum");
            const auto& spec=postNativeModel(0,model);
            for(int c=0;c<spec.controlCount;++c) {
                const auto id=postNativeControlID(0,model,c);auto* view=find<NativeControlView>(*full,id+"_control");
                require(view && view->isShowing() && view->isEnabled()==spec.controls[(size_t)c].connected,
                        "POST spectrum editor omitted or incorrectly enabled an original control");
                navigate([&]{viewport->setViewPosition(0,view->getY());});
                if(!viewport->getViewArea().contains(view->getBounds())) {
                    std::cerr<<"POST control clipped model="<<model<<" scale="<<scale<<" id="<<id
                             <<" panel="<<full->getLocalBounds().toString()<<" viewport="<<viewport->getViewArea().toString()
                             <<" control="<<view->getBounds().toString()<<'\n';
                    snapshot(*full,directory,"Native-POST-clipped");
                }
                require(viewport->getViewArea().contains(view->getBounds()),"POST spectrum editor cannot expose an entire control");
                inside(*full,*view,"POST compressor control exceeds its focused editor");
                if(spec.controls[(size_t)c].connected) {
                    const auto& control=spec.controls[(size_t)c];float target=0;
                    if(control.kind==PostNativeControlKind::knob){view->slider.setValue(control.minimum+(control.maximum-control.minimum)*.61f,juce::sendNotificationSync);target=(float)view->slider.getValue();}
                    else if(control.kind==PostNativeControlKind::choice){target=float(view->choice.getSelectedId()%view->choice.getNumItems());view->choice.setSelectedId((int)target+1,juce::sendNotificationSync);}
                    else {target=view->toggle.getToggleState()?0.f:1.f;view->toggle.triggerClick();settle(20);}
                    require(std::abs(processor.parameters().getRawParameterValue(id)->load()-target)<.02f,
                            "POST spectrum control edit did not reach its selected model bank");
                    require(spectrum->isShowing(),"POST control adjustment hid its spectrum");
                }
                ++postCases;
            }
            // Software input/output controls are also real dynamics adjustments.
            for(const auto& id:{postNativeTrimID(0,model),postNativeLevelID(0,model)}) {
                auto* view=find<NativeControlView>(*full,id+"_control");require(view && view->isShowing(),"POST spectrum editor omitted software trim/level");
                navigate([&]{viewport->setViewPosition(0,view->getY());});
                require(viewport->getViewArea().contains(view->getBounds()),"POST software trim/level is clipped");
                view->slider.setValue(scale==75?1.5:-1.5,juce::sendNotificationSync);
                require(std::abs(processor.parameters().getRawParameterValue(id)->load()-view->slider.getValue())<.01f,
                        "POST software trim/level callback is disconnected");
            }
            require(processor.parameters().getRawParameterValue(postNativeModeID(0))->load()>.5f,
                    "A deliberate POST spectrum control edit failed to activate the native bank");
            navigate([&]{viewport->setViewPosition(0,0);});audio();
            require(spectrum->analyzerHasData() && spectrum->fftFrames()>0 && processor.dynamicsAnalysis().uiConsumer==spectrum,
                    "POST spectrum editor did not capture real input/output from its module");
            snapshot(*full,directory,("Native-POST-Spectrum-model"+juce::String(model)+"-"+juce::String(scale)).toRawUTF8());
            navigate([&]{spectrum->setSnapshotFrozen(true);});require(spectrum->isSnapshotFrozen(),"POST measured frame could not freeze");
            set(processor,postNativeModeID(0),0);settle(160);audio();
            require(!spectrum->isSnapshotFrozen() && !spectrum->analyzerHasData() && postStatus->getText().contains("INACTIVE"),
                    "Disabling native POST retained its frozen frame or captured the legacy source");
            navigate([&]{close(window);});
            require(processor.dynamicsAnalysis().uiConsumer==nullptr && !processor.dynamicsAnalysis().fifo.enabled.load(),
                    "Closing POST compressor details left an active spectrum consumer");
        }
        set(processor,"mode",2);settle();
        navigate([&]{tab(*canvas,"RIGS");rigViewTests::showControls(*canvas);});
        auto* lowHead=find<::AmpNativePanel>(*canvas,"ampNativePanel1");require(lowHead,"Matrix LOW head panel missing");
        require(find(*lowHead,"lowcomp_control") && find(*lowHead,"lowcomp_control")->isShowing(),
                "Matrix LOW overview lost its compression knob");
        juce::Component::SafePointer<juce::DialogWindow> lowHeadWindow,lowWindow;
        navigate([&]{lowHeadWindow=open(*lowHead,"ampExpand1","ampNativePanel1");});
        auto& lowFull=*spectralforge::ui::dialogContent(*lowHeadWindow);
        auto* lowEntry=find<juce::TextButton>(lowFull,"matrixLowCompressor.open");
        require(lowEntry && lowEntry->isShowing(),"Expanded Matrix LOW panel lost its compressor spectrum entry");
        navigate([&]{lowWindow=open(lowFull,"matrixLowCompressor.open","matrixLowCompressor.panel");});
        auto& lowPanel=*spectralforge::ui::dialogContent(*lowWindow);auto* lowSpectrum=spectrumIn(lowPanel,"matrixLowCompressor.spectrum",DynamicsStage::lowCompressor);
        for(const auto* id:{"lowcomp","lowampmix"}) {
            auto* control=find<juce::Slider>(lowPanel,id);require(control && control->isShowing(),"LOW spectrum editor lost an existing host control");
            inside(lowPanel,*control,"LOW spectrum control is clipped");
            require(control->getY()>=lowSpectrum->getBottom(),"LOW control overlaps its spectrum");
            control->setValue(juce::String(id)=="lowcomp"?.67:.37,juce::sendNotificationSync);
            require(std::abs(processor.parameters().getRawParameterValue(id)->load()-control->getValue())<.002f,
                    "LOW spectrum editor did not update the released parameter ID");
        }
        audio();require(lowSpectrum->analyzerHasData() && lowSpectrum->fftFrames()>0,"Matrix LOW spectrum did not receive actual compressor input/output");
        snapshot(lowPanel,directory,("Native-LOW-Spectrum-"+juce::String(scale)).toRawUTF8());
        navigate([&]{lowSpectrum->setSnapshotFrozen(true);});require(lowSpectrum->isSnapshotFrozen(),"LOW measured frame could not freeze");
        set(processor,"mode",0);settle(100);audio();
        require(lowSpectrum->selectedStage()==DynamicsStage::none && !lowSpectrum->isSnapshotFrozen() && !lowSpectrum->analyzerHasData(),
                "Inactive Matrix routing retained a LOW compressor spectrum");
        navigate([&]{close(lowWindow);close(lowHeadWindow);});
        require(processor.dynamicsAnalysis().uiConsumer==nullptr && !processor.dynamicsAnalysis().fifo.enabled.load(),
                "Closing LOW compressor editor left analyzer capture active");
    }
    for(int owner=0;owner<5;++owner)processor.setPedalModel(owner,0);settle();
    navigate([&]{tab(*canvas,"PRE");require(!board->openCompressorDetails(),"An absent PRE compressor opened a fabricated editor");});
    require(find(*board,"boardCompressorSpectrum") && !find(*board,"boardCompressorSpectrum")->isShowing(),
            "Empty PRE board retained a visible compressor spectrum");
    editor.reset();processor.releaseResources();
    require(processor.dynamicsAnalysis().uiConsumer==nullptr && !processor.dynamicsAnalysis().fifo.enabled.load(),
            "Native dynamics editor destruction retained analyzer capture");
    std::cout<<"PASS native dynamics: 5 PRE compressor models with stable reordered owners / "<<preCases
             <<" control cases, 3 POST models / "<<postCases<<" original control cases plus trim/level, Matrix LOW compression/blend, real IN/OUT spectra, inactive native/legacy isolation, scrollable controls, frozen source invalidation, navigation without parameter writes or gestures, and 75/100/125/150 percent layouts\n";
}
inline void runPost(const juce::File& directory) {
    auto processor=std::make_unique<ChimeraProcessor>();
    auto editor=std::make_unique<ChimeraEditor>(*processor);
    editor->setEasyMode(false);
    auto* canvas=editorSurface(*editor);require(canvas,"POST canvas missing");
    const int cases=postPanels(*processor,*editor,*canvas,directory);
    std::cout<<"PASS POST rack: 18 outboard models / "<<cases<<" control checks plus 21 modulation, delay and reverb models at 100/75%\n";
}
inline void run(const juce::File& directory){
    auto storage=std::make_unique<ChimeraProcessor>();auto& processor=*storage;
    auto editorStorage=std::make_unique<ChimeraEditor>(processor);auto& editor=*editorStorage;
    auto* canvas=editorSurface(editor);require(canvas!=nullptr,"Native UI canvas missing");
    checkGateUI(processor,editor,directory);
    auto* gateLocation=find<juce::TextButton>(*canvas,"commonDynamics.gateAfterRig");require(gateLocation!=nullptr,"POST GATE control missing");
    const bool originalGateLocation=processor.parameters().getRawParameterValue("gateAfterRig")->load()>.5f;
    gateLocation->triggerClick();settle();require((processor.parameters().getRawParameterValue("gateAfterRig")->load()>.5f)!=originalGateLocation,"POST GATE button does not toggle the audio parameter");
    gateLocation->triggerClick();settle();require((processor.parameters().getRawParameterValue("gateAfterRig")->load()>.5f)==originalGateLocation,"POST GATE button cannot restore the prior routing");
    for(const auto* id:{"legacyPreControls","boardEnabled"})require(find(*canvas,id)==nullptr,"Obsolete Legacy/engine-selection control remains in native editor");
    set(processor,"mode",0);tab(*canvas,"RIGS");
    rigViewTests::showControls(*canvas);
    auto* selector=find<AmpSelector>(*canvas,"ampSelect1");require(selector!=nullptr,"Native UI amp selector missing");
    int channelCases=0,controlCases=0;
    for(int scale=0;scale<2;++scale){editor.setSize(scale?885:1180,scale?585:780);settle();
        for(int model=0;model<spectralforge::ampModelCount;++model){
            if(spectralforge::ampIsActive(model))require(selector->selectMenuResult(model+1),"Native model selection failed");
            else processor.setAmpModel(0,model); // Legacy recall still displays its original panel.
            settle();
            auto* panel=find<AmpNativePanel>(*canvas,"ampNativePanel1");require(panel!=nullptr,"Native amplifier panel missing");auto* channel=find<juce::ComboBox>(*panel,"ampChannel1");
            const auto& spec=spectralforge::ampNativePanel(model);
            // The editor shows a model change from its 25 Hz timer, so one
            // fixed 55 ms dispatch is at most two ticks and a stalled runner
            // can deliver none (#304, and main at 289a801, on windows-latest).
            // Wait until the lane shows this model: its caption, its channel
            // list and a control that only this model's panel owns. The checks
            // below are unchanged and name what is missing if it never does.
            dispatchUntilNative([&]{
                auto* caption=find<juce::Label>(*canvas,"ampreference1");
                if(!channel || !caption || caption->getText()!=juce::String::fromUTF8(spectralforge::ampInfo(model).character))return false;
                if(channel->isVisible()!=(spec.channels.size()>1) || channel->getNumItems()!=(int)spec.channels.size())return false;
                for(int i=0;i<(int)spec.channels.size();++i)if(channel->getItemText(i)!=juce::String::fromUTF8(spec.channels[(size_t)i]))return false;
                return spec.controls.empty() || find<NativeControlView>(*panel,
                    spectralforge::ampNativeControlID(0,model,0,processor.selectedAmpChannel(0))+"_control")!=nullptr;
            });
            require(channel && channel->isVisible()==(spec.channels.size()>1),"Native UI single-channel selector not hidden");
            auto* reference=find<juce::Label>(*canvas,"ampreference1");require(reference && reference->isVisible() && reference->getText()==juce::String::fromUTF8(spectralforge::ampInfo(model).character),"Native amp caption must describe the selected sound");
            publicNameTests::safeText(reference->getText(),"selected AMP caption");
            require(selector->getText()==juce::String::fromUTF8(spectralforge::ampDisplayName(model)),"Native amp list exposes original reference name");
            require(canvas->getLocalBounds().contains(panel->getBounds()),"Native amp panel exceeds editor bounds");
            for(int ch=0;ch<(int)spec.channels.size();++ch){
                channel->setSelectedId(ch+1,juce::sendNotificationSync);settle(45);require(processor.selectedAmpChannel(0)==ch,"Original amplifier channel callback not connected");++channelCases;
                publicNameTests::componentText(*panel,"selected AMP channel");
                for(int control=0;control<(int)spec.controls.size();++control){
                    const auto id=spectralforge::ampNativeControlID(0,model,control,ch);auto* view=find<NativeControlView>(*panel,id+"_control");
                    require(view!=nullptr,"Original amplifier control was not constructed");
                    require(view->label.getText()==juce::String::fromUTF8(spec.controls[(size_t)control].label),"Native amplifier label has invalid UTF-8 decoding");
                    require(view->isVisible()==spectralforge::ampNativeControlVisible(model,control,ch),"Wrong channel-specific controls visible");
                    require(processor.parameters().getParameter(id)!=nullptr,"Original amplifier control has no host/audio parameter");++controlCases;
                }
            }
            // A visible native knob must both activate the compatibility bank
            // and write its actual host parameter, including at 75% scale.
            const int ch=processor.selectedAmpChannel(0);
            for(int c=0;c<(int)spec.controls.size();++c)if(spec.controls[(size_t)c].kind==spectralforge::AmpNativeControlKind::knob && spectralforge::ampNativeControlVisible(model,c,ch)){
                const auto id=spectralforge::ampNativeControlID(0,model,c,ch);auto* knob=find<juce::Slider>(*panel,id);require(knob!=nullptr,"Native knob missing");
                set(processor,spectralforge::ampNativeEnabledID(0),0);const double value=knob->getValue()>.6?.23:.77;knob->setValue(value,juce::sendNotificationSync);
                require(std::abs(processor.parameters().getRawParameterValue(id)->load()-value)<.002,"Native knob did not reach its host parameter");
                require(processor.parameters().getRawParameterValue(spectralforge::ampNativeEnabledID(0))->load()>.5f,"Native gesture did not activate the model bank");break;
            }
            if(model==spectralforge::firstOriginalAmpModel) {
                const auto hzID=spectralforge::ampNativeControlID(0,model,int(spectralforge::original::Control::midFrequency),ch);
                auto* frequency=find<juce::Slider>(*panel,hzID);require(frequency && frequency->getTextFromValue(850).contains("850"),"Original MID FREQ display is not in Hz");
                frequency->setValue(1100,juce::sendNotificationSync);require(std::abs(processor.parameters().getRawParameterValue(hzID)->load()-1100)<.01f,"Original MID FREQ edit is disconnected");
                frequency->setValue(850,juce::sendNotificationSync);set(processor,spectralforge::ampNativeControlID(0,model,0,ch),.5f);
                snapshot(editor,directory,scale?"Nastrond-75pct":"Nastrond-Classic");
                if(!scale){auto window=open(*panel,"ampExpand1","ampNativePanel1");
                    auto* reset=find<juce::TextButton>(*spectralforge::ui::dialogContent(*window),"ampResetChannel1");require(reset && reset->isVisible(),"Original full panel has no channel reset");
                    const auto gainID=spectralforge::ampNativeControlID(0,model,0,ch),responseID=spectralforge::originalResponseID(0,ch);
                    set(processor,gainID,.17f);set(processor,responseID,0);reset->triggerClick();settle();
                    require(std::abs(processor.parameters().getRawParameterValue(gainID)->load()-.5f)<.001f && processor.parameters().getRawParameterValue(responseID)->load()>.5f,"Channel reset did not restore its current factory voice");
                    snapshot(*spectralforge::ui::dialogContent(*window),directory,"Nastrond-Controls");close(window);}
            }
            if(model==spectralforge::niflheimrAmpModel) {
                using C=spectralforge::niflheimr::Control;
                const auto hzID=spectralforge::ampNativeControlID(0,model,int(C::midFrequency),ch);
                const auto blendID=spectralforge::ampNativeControlID(0,model,int(C::blend),ch);
                auto* frequency=find<juce::Slider>(*panel,hzID);auto* blend=find<juce::Slider>(*panel,blendID);
                require(frequency && frequency->getTextFromValue(650).contains("650") && frequency->getTextFromValue(650).contains("Hz"),"Niflheimr MID FREQ display is not in Hz");
                require(blend && blend->getTextFromValue(.65)=="65%","Niflheimr BLEND display is not a percentage");
                frequency->setValue(1120,juce::sendNotificationSync);blend->setValue(.82,juce::sendNotificationSync);
                require(std::abs(processor.parameters().getRawParameterValue(hzID)->load()-1120)<.01f && std::abs(processor.parameters().getRawParameterValue(blendID)->load()-.82f)<.001f,"Niflheimr frequency/blend edits are disconnected");
                snapshot(editor,directory,scale?"Niflheimr-75pct":"Niflheimr-Classic");
                if(!scale) {
                    auto window=open(*panel,"ampExpand1","ampNativePanel1");auto& full=*spectralforge::ui::dialogContent(*window);
                    constexpr int order[]{0,1,2,4,3,5,6,8,9,10,11,12,13,7};
                    int topY=-1,bottomY=-1,previousX=-1;
                    for(int position=0;position<14;++position) {
                        auto* view=find<NativeControlView>(full,spectralforge::ampNativeControlID(0,model,order[position],ch)+"_control");
                        require(view && view->isVisible(),"Niflheimr full panel missing a visible control");
                        if(position==0)topY=view->getY();if(position==7){bottomY=view->getY();previousX=-1;}
                        require(view->getY()==(position<7?topY:bottomY) && view->getX()>previousX,"Niflheimr full panel does not follow the specified two-row control order");
                        previousX=view->getX();
                    }
                    require(bottomY>topY,"Niflheimr second knob row overlaps the first");
                    auto* reset=find<juce::TextButton>(full,"ampResetChannel1");require(reset && reset->isVisible(),"Niflheimr full panel has no channel reset");
                    const auto inactiveID=spectralforge::ampNativeControlID(0,model,int(C::blend),0);set(processor,inactiveID,.19f);
                    reset->triggerClick();settle();
                    for(size_t control=0;control<spectralforge::niflheimr::controlCount;++control)
                        require(std::abs(processor.parameters().getRawParameterValue(spectralforge::ampNativeControlID(0,model,int(control),ch))->load()-spectralforge::niflheimr::controls[control].initial)<.0011f,"Niflheimr reset did not restore all fourteen current-channel controls");
                    require(std::abs(processor.parameters().getRawParameterValue(inactiveID)->load()-.19f)<.001f,"Niflheimr channel reset changed an inactive channel");
                    snapshot(full,directory,"Niflheimr-Controls");close(window);
                }
            }
        }
    }
    editor.setSize(1180,780);processor.setAmpModel(0,15);settle();snapshot(editor,directory,"Native-Amp-Classic");
    processor.setAmpModel(0,4);settle();auto* expand=find<juce::TextButton>(*canvas,"ampExpand1");require(expand && expand->isVisible(),"Expanded amplifier panel is inaccessible");expand->triggerClick();settle(90);
    juce::DialogWindow* opened=nullptr;
    for(int i=0;i<juce::TopLevelWindow::getNumTopLevelWindows();++i)if(auto* window=dynamic_cast<juce::DialogWindow*>(juce::TopLevelWindow::getTopLevelWindow(i));window && dynamic_cast<AmpNativePanel*>(spectralforge::ui::dialogContent(*window))){opened=window;break;}
    require(opened!=nullptr,"ALL button failed to open the original-control panel");require(&spectralforge::ui::dialogContent(*opened)->getLookAndFeel()==&editor.getLookAndFeel(),"Expanded amplifier controls lost the editor style");snapshot(*spectralforge::ui::dialogContent(*opened),directory,"Native-Amp-Expanded");opened->exitModalState(0);settle();
    lowOverview(processor,editor,*canvas,directory);
    const int postControlCases=postPanels(processor,editor,*canvas,directory);
    dialogTeardown();
    dynamicsEditors(directory);
    // Preserve the legacy machine-readable receipt required by Validation/ci-check-map.json.
    // Its historical caption label does not change the sound-description and safeText assertions above.
    std::cout<<"PASS public captions: selected amplifier captions use sound descriptions and satisfy the public-name policy\n";
    std::cout<<"PASS native UI: all "<<spectralforge::ampModelCount<<" serialized amplifier panels at 100/75%, "<<channelCases<<" channel cases, "<<controlCases<<" channel/control visibility cases, Matrix LOW priority controls and ALL, 9 POST models / "<<postControlCases<<" controls at 100/75%, flat POST alias menus and short original model captions, six compact rack rows and ALL dialogs, editor teardown and real parameter callbacks\n";
}
}
inline void runNativeUITests(const juce::File& directory){nativeUITests::run(directory);}

