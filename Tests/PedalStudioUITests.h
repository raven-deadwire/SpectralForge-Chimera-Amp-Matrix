#pragma once
#include "PedalMenuTests.h"
#include "SmallScreenUITests.h"
#include <algorithm>
#include <bitset>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace pedalStudioTests {
using namespace nativeUITests;

constexpr std::array<int,4> rockers{30,43,47,51};
inline bool treadle(int model) {
    // Manual, Power, Q and pitch. Dynamic Wah has no expression rocker.
    return std::find(rockers.begin(),rockers.end(),model)!=rockers.end();
}

inline int frontCount(int model) {
    const int count=spectralforge::pedalModel(model).controlCount;
    if(model==31 || model==40 || model==46)return count;
    if(model==45 || model==48)return 7;
    return std::min(6,count);
}
inline std::vector<int> frontParameters(int model) {
    // Front-panel order differs from the stable host parameter order on
    // these models. Other parameters remain available in Detail.
    if(model==4)return {6,0,1,2,3,4};
    if(model==10)return {0,2,3,4,5,6};
    if(model==29)return {0,2,3,5,6,7};
    if(model==45)return {0,1,2,3,4,5,9};
    std::vector<int> result;
    for(int k=0;k<frontCount(model);++k)result.push_back(k);
    return result;
}
inline int secondarySwitch(int model) {
    switch(model) {
        case 40:return 10;
        case 43:return 3;
        case 45:return 9;
        case 47:return 4;
        case 48:return 6;
        default:return -1;
    }
}

inline void checkArrangements() {
    using namespace spectralforge;
    using namespace spectralforge::pedalStudio;
    // Include odd widths, a 200-unit graphic EQ and an empty, selectable bay.
    constexpr std::array<int,pedalBoardCapacity> ordinary{19,31,40,24,0,45,46,49,20,48};
    const juce::Rectangle<int> workspace(0,0,1180,662);
    for(unsigned mask=0;mask<(1u<<ordinary.size());++mask) {
        auto models=ordinary;
        for(size_t i=0;i<models.size();++i)if(mask&(1u<<i))models[i]=rockers[i%rockers.size()];
        const auto slots=arrange(models);
        for(size_t i=0;i<slots.size();++i) {
            const auto check=[&](bool valid,const char* message) {
                if(!valid)throw std::runtime_error("PRE mask "+std::to_string(mask)+", slot "+std::to_string(i+1)+": "+message);
            };
            const auto slot=slots[i];
            const int model=models[i];
            check(!slot.isEmpty() && workspace.contains(slot),"slot outside board");
            for(size_t j=0;j<i;++j)check(!slots[j].intersects(slot),"slots overlap");
            if(i%pedalParallelSplit)check(slots[i-1].getRight()<=slot.getX(),"signal order reversed");
            const auto drawing=layout(model);
            const auto map=[&](Bounds part){return project(slot,part,model);};
            const auto body=map(drawing.body);
            check(!body.isEmpty() && slot.contains(body),"body outside slot");
            for(int row=0;row<2;++row) {
                const int y=shell(row*pedalParallelSplit).getCentreY();
                check(body.contains(body.getCentreX(),y)==(treadle(model) || int(i)/pedalParallelSplit==row),
                      "wrong occupied rows");
            }
            std::vector<Bounds> occupied;
            const auto place=[&](Bounds part) {
                const auto r=map(part);
                check(!r.isEmpty() && body.contains(r),"part vanished or escaped its body");
                for(const auto other:occupied)check(!other.intersects(r),"projected parts overlap");
                occupied.push_back(r);
            };
            place(drawing.name);
            if(model==0)continue;
            place(drawing.foot);place(drawing.led);place(drawing.art);
            for(int k=0;k<frontCount(model);++k)place(drawing.controls[size_t(k)].area);
        }
    }
}

inline void checkMotifs() {
    using namespace spectralforge::pedalStudio;
    checkArrangements();
    const auto* empty=design(0).motif;
    require(!empty || !*empty,"Empty PRE slot acquired a pedal illustration");
    Artwork artwork;
    require(artwork.deck.isValid(),"Missing PRE board artwork");
    using Mask=std::bitset<32*32>;
    std::set<std::string> motifs;
    std::set<std::pair<int,int>> sizes;
    std::set<juce::String> switches;
    std::set<juce::String> physicalLayouts;
    std::set<Shape> shapes;
    std::set<Actuator> actuators;
    std::vector<Mask> masks;
    for(int model=1;model<spectralforge::pedalModelCount;++model) {
        const auto& d=design(model);
        if(!d.motif || !*d.motif || !motifs.emplace(d.motif).second)
            throw std::runtime_error("Missing or reused PRE motif for model "+std::to_string(model));
        const auto physical=layout(model);
        const juce::Rectangle<int> cell(0,0,200,treadle(model)?530:242);
        require(cell.contains(physical.body) && (physical.body.getHeight()>400)==treadle(model),
                "PRE casting has the wrong footprint");
        std::vector<Bounds> parts;
        const auto place=[&](Bounds r){
            if(r.isEmpty() || !physical.body.contains(r))
                throw std::runtime_error("Part outside PRE casting "+std::to_string(model));
            for(const auto other:parts)if(other.intersects(r))
                throw std::runtime_error("Overlapping parts in PRE casting "+std::to_string(model));
            parts.push_back(r);
        };
        for(const auto part:{physical.art,physical.name,physical.foot,physical.led})place(part);
        // Distinguish physical designs without relying on names, paint or art.
        auto key=physical.body.toString()+"|"+physical.foot.toString();
        for(int i=0;i<frontCount(model);++i) {
            const auto& control=physical.controls[size_t(i)];
            place(control.area);
            key+="|"+control.area.toString();
            if(model==31 || model==46)require(control.kind==ControlType::slide,"Graphic EQ lost a band fader");
            if(i==0 && treadle(model))require(control.kind==ControlType::tread,"Foot position is not the active treadle");
            if(i==(model==45?6:secondarySwitch(model)))
                require(control.kind==ControlType::stomp,"Secondary footswitch was replaced with a knob");
        }
        if(!physicalLayouts.insert(key).second)
            throw std::runtime_error("Reused PRE casting and control layout for model "+std::to_string(model));
        sizes.emplace(physical.body.getWidth(),physical.body.getHeight());
        switches.emplace(physical.foot.toString());
        shapes.insert(physical.shape);
        actuators.insert(physical.actuator);
        const auto stamp=artwork.engraving(model);
        if(!stamp.isValid() || stamp.getWidth()!=d.right-d.left || stamp.getHeight()!=d.bottom-d.top)
            throw std::runtime_error("Missing or clipped PRE artwork for model "+std::to_string(model));
        // Ignore pigment, case colour and source resolution. A recoloured
        // illustration still has the same ink silhouette.
        const juce::Image::BitmapData pixels(stamp,juce::Image::BitmapData::readOnly);
        Mask mask;
        for(int y=0;y<32;++y)for(int x=0;x<32;++x)
            mask[size_t(y*32+x)]=pixels.getPixelColour((2*x+1)*pixels.width/64,(2*y+1)*pixels.height/64).getAlpha()>64;
        // Allow one grid row's worth of edge and antialiasing differences.
        if(mask.count()<32 || mask.size()-mask.count()<32)
            throw std::runtime_error("Blank PRE illustration for model "+std::to_string(model));
        for(size_t i=0;i<masks.size();++i)if((mask^masks[i]).count()<32)
            throw std::runtime_error("PRE models "+std::to_string(i+1)+" and "+std::to_string(model)+" repeat a silhouette");
        masks.push_back(mask);
    }
    require(shapes.size()>5 && sizes.size()>5 && switches.size()>5 && actuators.size()>1,
            "PRE no longer has distinct case shapes, sizes and switches");
}

// Compare the actual panel paint without any child labels, knobs, LEDs or
// selectors. Always use the same software renderer, with no golden image.
using FacePixels=std::vector<juce::Colour>;
inline FacePixels facePixels(PedalBoardPanel& board,juce::Rectangle<int> area) {
    require(board.isShowing() && !area.isEmpty() && board.getLocalBounds().contains(area),
            "PRE artwork is outside the current workspace");
    juce::Image image(juce::Image::RGB,area.getWidth(),area.getHeight(),true,juce::SoftwareImageType{});
    {juce::Graphics g(image);g.setOrigin(-area.getX(),-area.getY());board.paint(g);}
    const juce::Image::BitmapData pixels(image,juce::Image::BitmapData::readOnly);
    FacePixels result;
    int lo=255,hi=0;
    // Use equal sample counts across different sizes and aspect ratios.
    for(int y=0;y<32;++y)for(int x=0;x<32;++x) {
        const auto colour=pixels.getPixelColour((2*x+1)*pixels.width/64,(2*y+1)*pixels.height/64);
        result.push_back(colour);
        const int luma=(colour.getRed()+2*colour.getGreen()+colour.getBlue())/4;
        lo=std::min(lo,luma);hi=std::max(hi,luma);
    }
    require(hi-lo>=20,"PRE illustration has no visible detail");
    return result;
}
inline bool sameFace(const FacePixels& a,const FacePixels& b) {
    if(a.size()!=b.size())return false;
    // Ignore isolated edge noise when the same illustration moves columns.
    size_t changed=0;
    for(size_t i=0;i<a.size();++i) {
        const int delta=std::abs(a[i].getRed()-b[i].getRed())+std::abs(a[i].getGreen()-b[i].getGreen())
                       +std::abs(a[i].getBlue()-b[i].getBlue());
        if(delta>12 && ++changed>a.size()/100)return false;
    }
    return true;
}
inline juce::Rectangle<int> secondArtworkArea(PedalBoardPanel& board) {
    const auto grip=board.dragHandleBounds(1);
    if(!board.isStudio())return {grip.getX()+10,54,56,42};
    return grip;
}
inline void checkBareSwitch(juce::Button& button) {
    // Bare metal hardware must not paint a rectangular patch over the finish.
    juce::Image layer(juce::Image::ARGB,button.getWidth(),button.getHeight(),true,juce::SoftwareImageType{});
    {juce::Graphics g(layer);button.paintEntireComponent(g,true);}
    for(int y:{0,button.getHeight()-1})for(int x:{0,button.getWidth()-1})
        require(layer.getPixelAt(x,y).getAlpha()==0,"PRE footswitch paints a mismatched background");
    require(layer.getPixelAt(button.getWidth()/2,button.getHeight()/2).getAlpha()>0,
            "PRE footswitch hardware missing");
}

inline std::vector<juce::Slider*> checkPhysicalCard(PedalBoardPanel& board,int position,int owner,int model) {
    const auto check=[&](bool ok,const char* message){
        if(!ok)throw std::runtime_error("PRE model "+std::to_string(model)+" in slot "+std::to_string(position+1)+": "+message);
    };
    const auto cell=board.studioSlotBounds(position),face=board.studioFaceBounds(position);
    const auto grip=board.dragHandleBounds(position);
    const auto physical=spectralforge::pedalStudio::layout(model);
    const auto projected=[&](juce::Rectangle<int> part){return spectralforge::pedalStudio::project(cell,part,model);};
    check(board.isStudio() && board.getLocalBounds().contains(cell) && cell.contains(face),"case outside its slot");
    check(face==projected(physical.body) && grip==projected(physical.art),"case or illustration does not match the model");
    check(treadle(model)?face.getHeight()>400:face.getHeight()<=242,"wrong number of rows");
    check(face.contains(grip) && board.getComponentAt(grip.getCentre())==&board,"drag grip missing or blocked");
    const auto suffix=juce::String(position);
    auto* selector=dynamic_cast<PedalSelector*>(board.findChildWithID("boardModelAt"+suffix));
    auto* power=dynamic_cast<juce::Button*>(board.findChildWithID("boardBypassAt"+suffix));
    check(selector && selector->getSelectedId()==model+1 && power,"model or switch missing");
    std::vector<juce::Rectangle<int>> occupied{grip};
    const auto checkControl=[&](juce::Component& control){
        const auto r=control.getBounds();
        check(control.isVisible() && !r.isEmpty() && face.contains(r),"control outside case");
        for(const auto other:occupied)check(!r.intersects(other),"control overlaps another control or drag grip");
        occupied.push_back(r);
        auto* hit=board.getComponentAt(r.getCentre());
        check(!control.isEnabled() || hit==&control || control.isParentOf(hit),"blocked control");
    };
    checkControl(*selector);checkControl(*power);
    check(selector->getBounds()==projected(physical.name) && power->getBounds()==projected(physical.foot),
          "selector or switch is detached from the casting");
    if(model==2 || model==3)checkBareSwitch(*power);
    const auto& spec=spectralforge::pedalModel(model);
    const auto indices=frontParameters(model);
    std::vector<juce::Slider*> controls;
    for(int k=0;k<spec.controlCount;++k) {
        const auto id=spectralforge::pedalControlID(owner,model,k);
        juce::Slider* slider=nullptr;
        for(auto* child:board.getChildren())if(child->isVisible() && child->getComponentID()==id) {
            check(!slider,"duplicate parameter");
            slider=dynamic_cast<juce::Slider*>(child);
        }
        const auto match=std::find(indices.begin(),indices.end(),k);
        check((slider!=nullptr)==(match!=indices.end()),"wrong parameter on the front panel");
        if(!slider)continue;
        checkControl(*slider);
        const auto place=size_t(match-indices.begin());
        check(slider->getBounds()==projected(physical.controls[place].area),"live control lost its physical placement");
        for(auto* child:board.getChildren())if(auto* caption=dynamic_cast<juce::Label*>(child);
            caption && caption->isVisible() && caption->getBounds().intersects(slider->getBounds()))
            check(!caption->hitTest(1,1),"caption intercepts the editable readout");
        check(slider->isEnabled()==spec.controls[size_t(k)].connected,"parameter availability changed");
        if(k==0 && treadle(model))check(slider->getHeight()>200,"treadle cannot be swept along the rocker");
        controls.push_back(slider);
    }
    check(int(controls.size())==frontCount(model),"wrong number of live controls");
    return controls;
}

inline void exerciseHardware(ChimeraProcessor& p,PedalBoardPanel& board,int owner,int model,int index) {
    // The supplemental foot is a switch on its own parameter bank, separate
    // from the bypass. The rocker uses the original continuous position ID.
    const bool sweep=index==0;
    const auto id=spectralforge::pedalControlID(owner,model,index);
    auto* parameter=p.parameters().getParameter(id);
    auto* slider=find<juce::Slider>(board,id);
    require(parameter && slider && slider->isShowing() && slider->isEnabled(),"Missing Studio rocker or switch");
    auto& control=static_cast<juce::Component&>(*slider);
    const auto start=control.getLocalBounds().toFloat().getCentre();
    require(board.getComponentAt(control.getPosition()+start.roundToInt())==slider,"Foot control cannot receive a click");
    const auto end=sweep?start.translated(0.f,-60.f):start;
    const auto now=juce::Time::getCurrentTime();
    const auto event=[&](juce::Point<float> point,bool down){
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),point,
            juce::ModifierKeys(down?juce::ModifierKeys::leftButtonModifier:0),1,0,0,0,0,
            &control,&control,now,start,now,1,point!=start);
    };
    struct Gesture final:juce::AudioProcessorParameter::Listener {
        int begins{},ends{};
        void parameterValueChanged(int,float) override {}
        void parameterGestureChanged(int,bool begin) override {if(begin)++begins;else ++ends;}
    } gesture;
    auto expected=signalPathTests::values(p);
    const auto parameterIndex=size_t(parameter->getParameterIndex());
    const float initial=expected[parameterIndex];
    parameter->addListener(&gesture);
    control.mouseDown(event(start,true));
    if(sweep)control.mouseDrag(event(end,true));
    control.mouseUp(event(end,false));
    parameter->removeListener(&gesture);
    require(gesture.begins==1 && gesture.ends==1,"One foot action must emit one balanced host gesture");
    const auto edited=parameter->getValue();
    require(sweep?edited>initial:edited==1.f-initial,"Rocker sweep or secondary footswitch failed");
    expected[parameterIndex]=edited;
    require(signalPathTests::values(p)==expected,"Foot action edited the bypass or another bank");
    parameter->setValueNotifyingHost(initial);
}
inline void checkAllFaces(ChimeraProcessor& p,PedalBoardPanel& board) {
    // Replace the model in a single slot. Different positions, page numbers
    // or background texture must never make two identical designs pass.
    auto* box=find<PedalSelector>(board,"boardModelAt1");
    require(box && box->isShowing(),"Cannot exercise the PRE model chooser");
    const std::string view=board.isStudio()?"Studio":"Mixer";
    const int owner=p.pedalBoardState().order[1];
    std::set<juce::String> layouts;
    std::vector<FacePixels> faces;
    for(int model=1;model<spectralforge::pedalModelCount;++model) {
        require(box->selectMenuResult(model+1) && box->getSelectedId()==model+1,"PRE model selection failed");
        const auto area=secondArtworkArea(board);
        if(board.isStudio()) {
            const auto controls=checkPhysicalCard(board,1,owner,model);
            if(treadle(model))exerciseHardware(p,board,owner,model,0);
            if(const int k=secondarySwitch(model);k>=0)exerciseHardware(p,board,owner,model,k);
            if(controls.size()==3 && !treadle(model)) {
                juce::String key;
                for(auto* c:controls)key+=c->getBounds().toString()+"|";
                layouts.insert(key);
            }
        }
        for(auto* child:board.getChildren())if(child->isVisible())
            require(!child->getBounds().intersects(area),"A control covers the PRE illustration");
        const auto pixels=facePixels(board,area.reduced(2));
        for(size_t i=0;i<faces.size();++i)if(sameFace(faces[i],pixels))
            throw std::runtime_error(view+" PRE models "+std::to_string(i+1)+" and "+std::to_string(model)+" share a face");
        faces.push_back(pixels);
    }
    if(board.isStudio())require(layouts.size()>1,"Every three-knob pedal still uses the same physical layout");
    std::cout<<"PASS PRE "<<view<<" artwork: "<<faces.size()<<" distinct illustrated faces in the same slot\n";
}
inline void checkTreadleRoute(ChimeraProcessor& p) {
    const auto state=p.pedalBoardState();
    const auto graph=spectralforge::signalPath::read(p);
    const auto id=[&](int position){return "pre.owner"+juce::String(state.order[size_t(position)]);};
    using signalPathTests::edge;
    require(std::count_if(graph.nodes.begin(),graph.nodes.end(),[](const auto& n){return n.id.startsWith("pre.owner");})
            ==spectralforge::pedalBoardCapacity,"One physical pedal no longer maps to one signal position");
    for(int i=0;i<spectralforge::pedalBoardCapacity;++i) {
        const auto* node=graph.find(id(i));
        require(node && node->section==i && node->active,"Treadle layout displaced or disabled another signal owner");
        const bool input=i==0 || (i==spectralforge::pedalParallelSplit && state.parallel);
        require(edge(graph,input?juce::String("transpose"):id(i-1),id(i)),"Treadle layout changed the signal order");
    }
    if(state.parallel)
        require(edge(graph,id(4),"pre.merge") && edge(graph,id(9),"pre.merge") && !edge(graph,id(4),id(5)),
                "Two-row treadle bridged the parallel paths");
    else require(edge(graph,id(9),"split"),"Serial treadle layout disconnected the last pedal");
}
inline void captureGallery(ChimeraProcessor& p,ChimeraEditor& editor,PedalBoardPanel& board,const juce::File& directory) {
    require(board.isStudio() && board.isShowing(),"PRE gallery requires the full Studio board");
    const auto order=p.pedalBoardState().order;
    constexpr int slots=spectralforge::pedalBoardCapacity;
    for(int first=1;first<spectralforge::pedalModelCount;first+=slots) {
        const auto modelAt=[&](int i){return first+i<spectralforge::pedalModelCount?first+i:0;};
        for(int i=0;i<slots;++i)p.setPedalModel(order[size_t(i)],modelAt(i));
        for(int i=0;i<slots;++i) {
            const auto model=modelAt(i);
            auto* box=find<PedalSelector>(board,"boardModelAt"+juce::String(i));
            require(box && box->isShowing() && dispatchUntilNative([&]{return box->getSelectedId()==model+1;}),
                    "PRE gallery still shows the previous model");
            require(box->getText()==spectralforge::pedalMenuName(model),"Visible pedal selector uses original hardware names");
        }
        signalPathTests::capture(editor,directory,"PRE-models-"+juce::String(first).paddedLeft('0',2));
    }
}
inline void run(const juce::File& directory) {
    checkMotifs();
    signalPathTests::Writes writes;
    auto processor=std::make_unique<ChimeraProcessor>();auto& p=*processor;
    p.prepareToPlay(48000,256);set(p,"mode",2);set(p,"temposync",0);
    constexpr std::array<int,spectralforge::pedalBoardCapacity> models{6,1,27,35,46,8,4,31,20,33};
    for(int owner=0;owner<int(models.size());++owner)p.setPedalModel(owner,models[size_t(owner)]);
    auto window=std::make_unique<ChimeraEditor>(p);auto& editor=*window;
    editor.addToDesktop(juce::ComponentPeer::windowIsTemporary);
    editor.setVisible(true);editor.setTopLeftPosition(10,10);editor.toFront(true);settle(100);
    auto* canvas=editorSurface(editor);
    auto* viewport=find<spectralforge::ui::AccessibleViewport>(editor,"editorViewport");
    auto* strip=find<SignalPathView>(editor,"signalPathStrip");
    require(canvas && viewport && strip,"PRE editor surface or navigation missing");
    auto* board=dynamic_cast<PedalBoardPanel*>(canvas->findChildWithID("universalPedalBoard"));
    auto* mixer=dynamic_cast<juce::Button*>(canvas->findChildWithID("preMixer"));
    require(board && mixer && !board->isShowing() && editor.isStudio() && mixer->isShowing(),
            "Fresh CAB did not open in the studio with the mixer action");
    const auto reachable=[&](juce::Component* control){
        require(control && control->isShowing() && control->isEnabled(),"PRE studio control missing or disabled");
        smallScreenTests::reachable(editor,*viewport,*control);
    };
    const auto button=[&](const juce::String& id)->juce::Button&{
        auto* b=find<juce::Button>(*canvas,id);reachable(b);return *b;
    };
    const auto press=[&](const juce::String& id){signalPathTests::click(button(id));};
    const auto checkCards=[&](int mixerStart=0){
        const auto state=p.pedalBoardState();
        const bool studio=board->isStudio();
        const auto mixerOnly=[&](const juce::String& id){
            if(!studio)button(id);
            else if(auto* control=board->findChildWithID(id))
                require(!control->isShowing(),"Studio still shows a five-slot page or jump button");
        };
        mixerOnly("boardPage1");mixerOnly("boardPage2");
        for(int i=0;i<spectralforge::pedalBoardCapacity;++i) {
            const auto suffix=juce::String(i);const bool visible=studio || (i>=mixerStart && i<mixerStart+5);
            auto* selector=dynamic_cast<PedalSelector*>(board->findChildWithID("boardModelAt"+suffix));
            require(selector && selector->isShowing()==visible,"PRE does not expose the correct set of model selectors");
            mixerOnly("boardJump"+suffix);
            if(!visible)continue;
            reachable(selector);
            button("boardBypassAt"+suffix);
            auto& detail=button("boardDetailAt"+suffix);
            const int owner=state.order[size_t(i)],model=state.instances[size_t(owner)].model;
            require(selector->getSelectedId()==1+model,"PRE selector is bound to the wrong owner");
            if(!studio)continue;
            const auto cell=board->studioSlotBounds(i);
            require(board->getLocalBounds().contains(detail.getBounds()),"Studio detail action outside the board");
            for(int j=0;j<spectralforge::pedalBoardCapacity;++j) {
                const auto other=board->studioSlotBounds(j);
                require(i==j || !cell.intersects(other),"Studio layout hides another pedal under a treadle");
                require(!other.intersects(detail.getBounds()),"Studio detail action covers a pedal");
                if(j<i && i/5==j/5)require(other.getRight()<=cell.getX(),"Pedal order reversed inside a path");
            }
            for(auto* control:checkPhysicalCard(*board,i,owner,model))if(control->isEnabled())reachable(control);
        }
    };
    const auto before=signalPathTests::values(p);p.addListener(&writes);
    auto* input=signalPathTests::named<juce::Slider>(*canvas,"Input gain");
    auto* output=signalPathTests::named<juce::Slider>(*canvas,"Output gain");
    auto* callback=canvas->findChildWithID("callbackLoad");
    // A fresh editor can visit the compact board before any studio artwork
    // has been drawn. Its thumbnail must already match the later Mixer view.
    press("preMixer");press("path.pre");
    require(!board->isStudio(),"First PRE visit did not respect Mixer selection");
    const auto thumbnail=facePixels(*board,secondArtworkArea(*board));
    press("preMixer");
    // All stages use the same real navigation, gain controls and mixer switch.
    const auto stripBounds=strip->getBoundsInParent();
    for(const auto* stage:signalPathTests::compactStages) {
        const juce::String id(stage);press("path."+id);
        require(editor.isStudio() && strip->getBoundsInParent()==stripBounds,"A stage lost the shared studio strip");
        signalPathTests::compactDestination(editor,*strip,id,"studio");
        reachable(input);reachable(output);reachable(mixer);
        button("tunerOpen");button("signalPathExpand");
        for(const auto* meterID:{"studioInputMeter","studioOutputMeter"}) {
            auto* meter=canvas->findChildWithID(meterID);
            require(meter && meter->isShowing() && !meter->getWantsKeyboardFocus()
                    && !meter->hitTest(meter->getWidth()/2,meter->getHeight()/2) && editorBoundsReachable(editor,*meter),
                    "Studio meter is clipped or intercepting user input");
        }
        if(id!="pre") {
            button("header.autoSet");button("easyOpen");
            for(const auto* name:{"Routing Mode","Preset","Interface size"})
                reachable(signalPathTests::named<juce::ComboBox>(*canvas,name));
            signalPathTests::capture(editor,directory,"Studio-"+id);
            selectStudioView(editor,false);
            signalPathTests::globalUtilities(editor,*strip);
            selectStudioView(editor,true);
        }
        require(editor.isStudio() && signalPathTests::pathButton(*strip,id).getToggleState(),
                "Mixer round trip left the selected studio stage");
    }
    press("path.pre");
    for(int scale:{75,125,150,100}) {
        editor.setSize(1180*scale/100,780*scale/100);settle(30);
        require(board->isStudio() && board->getBounds()==juce::Rectangle<int>(0,56,1180,662)
                && editorBoundsReachable(editor,*board),"PRE did not fill its studio workspace at this scale");
        signalPathTests::compactContract(*strip,2);
        require(signalPathTests::pathButton(*strip,"pre").getToggleState(),"Opening the studio lost PRE selection");
        for(const auto* id:signalPathTests::compactStages)button("path."+juce::String(id));
        button("signalPathExpand");button("preMixer");button("tunerOpen");
        reachable(input);reachable(output);reachable(signalPathTests::named<juce::Slider>(*canvas,"tempo"));
        for(const auto* text:{"MIDI","TAP"}) {
            juce::Button* control=nullptr;
            for(auto* child:canvas->getChildren())
                if(auto* b=dynamic_cast<juce::Button*>(child);b && b->getButtonText()==text)control=b;
            reachable(control);
        }
        checkCards();
        if(scale==75 || scale==100)signalPathTests::capture(editor,directory,"PRE-studio-serial-"+juce::String(scale));
    }
    const auto drive=facePixels(*board,board->dragHandleBounds(1));
    press("boardDetailAt7");
    auto* title=find<juce::Label>(*board,"boardDetailTitle");
    require(title && title->isShowing() && title->getText()==spectralforge::pedalMenuName(31),"Studio opened another owner's details");
    press("preMixer");
    require(!board->isStudio() && board->getBounds()==juce::Rectangle<int>(20,330,1140,415)
            && callback && callback->isShowing() && title->isShowing(),"Mixer lost PRE details or the regular editor");
    signalPathTests::globalUtilities(editor,*strip);
    press("preMixer");
    require(board->isStudio() && !callback->isShowing() && title->isShowing(),"Returning from the mixer lost studio details");
    press("boardDetailClose");checkCards();
    press("preMixer");press("boardPage2");checkCards(5);press("boardJump0");checkCards();
    press("commonDynamics.open.compressor");
    auto* dynamics=find(editor,"commonDynamics.panel");
    require(dynamics && dynamics->isShowing() && !board->isShowing(),"PRE mixer could not open the compressor");
    press("path.head");
    require(mixer->isShowing() && !editor.isStudio() && !board->isShowing() && callback->isShowing(),
            "HEAD did not preserve the selected mixer layout");
    press("path.pre");checkCards();
    require(!board->isStudio() && callback->isShowing(),"Switching back to PRE closed the mixer");
    require(sameFace(thumbnail,facePixels(*board,secondArtworkArea(*board))),
            "PRE thumbnail changed after the first Studio visit");
    press("preMixer");
    require(board->isStudio() && !callback->isShowing(),"Mixer did not return to the PRE studio");
    require(sameFace(drive,facePixels(*board,board->dragHandleBounds(1))),
            "PRE illustration changed after page, detail or mixer navigation");
    p.removeListener(&writes);
    require(before==signalPathTests::values(p) && writes.changes==0 && writes.gestures==0,
            "PRE navigation, resizing or mixer toggles wrote parameters or gestures");

    // Exercise real attached knobs and footswitches, including after a cross-path swap.
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(1,1,0));
    press("boardBypassAt1");
    require(p.pedalBoardState().instances[1].bypass && button("boardBypassAt1").getButtonText()=="OFF",
            "Studio footswitch did not bypass the drive");
    press("boardBypassAt1");press("boardParallel");set(p,"boardBlend",.4f);settle(50);
    auto* blend=find<juce::Slider>(*board,"boardBlend");reachable(blend);
    require(p.pedalBoardState().parallel && std::abs(blend->getValue()-.4)<.001,"Studio parallel blend lost automation");
    checkCards();signalPathTests::capture(editor,directory,"PRE-studio-parallel");
    const auto order=p.pedalBoardState().order;auto swapped=order;std::swap(swapped[1],swapped[9]);
    const auto target=board->dragHandleBounds(9).getCentre();
    require(pedalMenuTests::dragPedal(*board,1,target)==9 && p.pedalBoardState().order==swapped,
            "Studio drag did not swap exactly two pedals across parallel paths");
    checkCards();
    require(sameFace(drive,facePixels(*board,board->dragHandleBounds(9))),
            "PRE illustration did not follow the model across parallel paths");
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(1,1,0));
    press("boardUndo");
    require(p.pedalBoardState().order==order,"Studio undo did not restore the two paths");
    press("boardSerial");require(!p.pedalBoardState().parallel && !blend->isShowing(),"Serial studio retained the active parallel blend");
    // In series a drag from row two inserts the pedal and shifts the intervening slots.
    auto inserted=order;std::rotate(inserted.begin()+1,inserted.begin()+9,inserted.end());
    require(pedalMenuTests::dragPedal(*board,9,board->dragHandleBounds(1).getCentre())==1
            && p.pedalBoardState().order==inserted,"Serial drag did not insert across the two rows");
    checkCards();press("boardUndo");
    require(p.pedalBoardState().order==order,"Serial row insertion took more than one undo step");

    // Start with a full board. Stretching a treadle must not steal the pedal
    // in the opposite row, even when that pedal is another full-height wah.
    const auto choose=[&](int position,int model) {
        const auto initial=p.pedalBoardState();
        auto* box=find<PedalSelector>(*board,"boardModelAt"+juce::String(position));
        require(box && box->isShowing() && box->selectMenuResult(model+1),"Treadle layout hid a model selector");
        const auto after=p.pedalBoardState();
        const int owner=initial.order[size_t(position)];
        require(after.order==initial.order && after.instances[size_t(owner)].model==model,"Treadle displaced its owner");
        for(int j:order)if(j!=owner) {
            const auto& a=initial.instances[size_t(j)];const auto& b=after.instances[size_t(j)];
            require(a.model==b.model && a.bypass==b.bypass && a.controls==b.controls,"Another pedal changed during reflow");
        }
    };
    choose(1,15);checkCards();
    choose(1,30);checkCards();checkTreadleRoute(p);
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(order[1],30,0));
    choose(6,43);choose(2,47);choose(7,51);
    press("boardParallel");checkCards();checkTreadleRoute(p);
    signalPathTests::capture(editor,directory,"PRE-studio-treadles");
    editor.setSize(885,585);settle(30);checkCards();
    for(int i=0;i<int(order.size());++i)if(i!=1) {
        auto expected=order;
        if(i>=spectralforge::pedalParallelSplit)std::swap(expected[1],expected[size_t(i)]);
        else if(i==0)std::swap(expected[0],expected[1]);
        else std::rotate(expected.begin()+1,expected.begin()+2,expected.begin()+i+1);
        require(pedalMenuTests::dragPedal(*board,1,board->dragHandleBounds(i).getCentre())==i
                && p.pedalBoardState().order==expected,"Treadle drop used an obsolete column or the wrong lane");
        checkCards();checkTreadleRoute(p);
        press("boardUndo");require(p.pedalBoardState().order==order,"Treadle move was not a single undo step");
    }
    for(int i=0;i<int(order.size());++i)choose(i,rockers[size_t(i)%rockers.size()]);
    checkCards();checkTreadleRoute(p);
    press("boardSerial");checkCards();checkTreadleRoute(p);
    for(int i=0;i<int(order.size());++i)choose(i,models[size_t(order[size_t(i)])]);
    editor.setSize(1180,780);settle(30);
    checkCards();checkAllFaces(p,*board);
    press("preMixer");require(!board->isStudio(),"Mixer thumbnails were not shown");
    press("boardPage1");checkAllFaces(p,*board);
    press("preMixer");captureGallery(p,editor,*board,directory);
    std::cout<<"PASS PRE studio: ten simultaneous pedals at four scales, mixer paging, details, navigation isolation, pedal edits, serial insertion and parallel swap\n";
}
}
