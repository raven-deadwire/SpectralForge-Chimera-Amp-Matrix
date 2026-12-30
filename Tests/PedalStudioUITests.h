#pragma once
#include "PedalMenuTests.h"
#include "SmallScreenUITests.h"
#include <algorithm>
#include <bitset>
#include <set>
#include <string>
#include <vector>

namespace pedalStudioTests {
using namespace nativeUITests;

inline void checkMotifs() {
    using namespace spectralforge::pedalStudio;
    const auto* empty=design(0).motif;
    require(!empty || !*empty,"Empty PRE slot acquired a pedal illustration");
    Artwork artwork;
    require(artwork.deck.isValid(),"Missing PRE board artwork");
    using Mask=std::bitset<32*32>;
    std::set<std::string> motifs;
    std::vector<Mask> masks;
    for(int model=1;model<spectralforge::pedalModelCount;++model) {
        const auto& d=design(model);
        if(!d.motif || !*d.motif || !motifs.emplace(d.motif).second)
            throw std::runtime_error("Missing or reused PRE motif for model "+std::to_string(model));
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
    for(int y=1;y<pixels.height;y+=3)for(int x=1;x<pixels.width;x+=3) {
        const auto colour=pixels.getPixelColour(x,y);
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
    // The second knob row shortens the grip from the top. Sample the shared
    // illustration region on both one- and two-row layouts.
    return grip.withTrimmedTop(std::max(0,grip.getHeight()-89));
}
inline void checkAllFaces(PedalBoardPanel& board) {
    // Replace the model in a single slot. Different positions, page numbers
    // or background texture must never make two identical designs pass.
    auto* box=find<PedalSelector>(board,"boardModelAt1");
    require(box && box->isShowing(),"Cannot exercise the PRE model chooser");
    const std::string view=board.isStudio()?"Studio":"Mixer";
    const auto area=secondArtworkArea(board);
    std::vector<FacePixels> faces;
    for(int model=1;model<spectralforge::pedalModelCount;++model) {
        require(box->selectMenuResult(model+1) && box->getSelectedId()==model+1,"PRE model selection failed");
        require(!board.isStudio() || board.dragHandleBounds(1).contains(area),"PRE illustration moved outside its grip");
        for(auto* child:board.getChildren())if(child->isVisible())
            require(!child->getBounds().intersects(area),"A control covers the PRE illustration");
        const auto pixels=facePixels(board,area.reduced(2));
        for(size_t i=0;i<faces.size();++i)if(sameFace(faces[i],pixels))
            throw std::runtime_error(view+" PRE models "+std::to_string(i+1)+" and "+std::to_string(model)+" share a face");
        faces.push_back(pixels);
    }
    std::cout<<"PASS PRE "<<view<<" artwork: "<<faces.size()<<" distinct illustrated faces in the same slot\n";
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
            auto& power=button("boardBypassAt"+suffix);
            auto& detail=button("boardDetailAt"+suffix);
            const int owner=state.order[size_t(i)],model=state.instances[size_t(owner)].model;
            require(selector->getSelectedId()==1+model,"PRE selector is bound to the wrong owner");
            if(!studio)continue;
            const juce::Rectangle<int> face(60+215*(i%5),64+288*(i/5),200,242);
            const auto grip=board->dragHandleBounds(i);
            require(face.contains(grip) && board->getComponentAt(grip.getCentre())==board
                    && face.contains(selector->getBounds()) && face.contains(power.getBounds())
                    && face.withHeight(288).contains(detail.getBounds()),
                    "Studio pedal or its controls are outside the correct row and column");
            int knobs=0;
            const int count=spectralforge::pedalModel(model).controlCount;
            std::set<juce::String> ids;
            for(int k=0;k<count;++k)ids.insert(spectralforge::pedalControlID(owner,model,k));
            for(auto* child:board->getChildren()) {
                auto* knob=dynamic_cast<juce::Slider*>(child);
                if(!knob || !knob->isShowing() || !ids.erase(knob->getComponentID()))continue;
                require(face.contains(knob->getBounds()),"Studio knob is outside its pedal");
                if(knob->isEnabled())reachable(knob);
                ++knobs;
            }
            require(knobs==std::min(6,count),"Studio pedal lost one or more live knobs");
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
    pedalMenuTests::checkFiveKnobLayout(*board,8,20,&editor);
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
    checkCards();checkAllFaces(*board);
    press("preMixer");require(!board->isStudio(),"Mixer thumbnails were not shown");
    press("boardPage1");checkAllFaces(*board);
    press("preMixer");captureGallery(p,editor,*board,directory);
    std::cout<<"PASS PRE studio: ten simultaneous pedals at four scales, mixer paging, details, navigation isolation, pedal edits, serial insertion and parallel swap\n";
}
}
