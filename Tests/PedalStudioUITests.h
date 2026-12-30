#pragma once
#include "PedalMenuTests.h"
#include "SmallScreenUITests.h"

namespace pedalStudioTests {
using namespace nativeUITests;
inline void run(const juce::File& directory) {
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
    const auto page=[&](int start){
        const auto state=p.pedalBoardState();
        for(int i=0;i<spectralforge::pedalBoardCapacity;++i) {
            const auto suffix=juce::String(i);const bool visible=i>=start && i<start+5;
            auto* selector=dynamic_cast<PedalSelector*>(board->findChildWithID("boardModelAt"+suffix));
            require(selector && selector->isShowing()==visible,"Studio did not show exactly the selected five pedals");
            button("boardJump"+suffix);
            if(!visible)continue;
            reachable(selector);button("boardBypassAt"+suffix);button("boardDetailAt"+suffix);
            require(selector->getSelectedId()==1+state.instances[size_t(state.order[size_t(i)])].model,
                    "Studio selector is bound to the wrong owner");
        }
    };
    const auto before=signalPathTests::values(p);p.addListener(&writes);
    auto* input=signalPathTests::named<juce::Slider>(*canvas,"Input gain");
    auto* output=signalPathTests::named<juce::Slider>(*canvas,"Output gain");
    auto* callback=canvas->findChildWithID("callbackLoad");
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
        page(0);
        if(scale==75 || scale==100)signalPathTests::capture(editor,directory,"PRE-studio-serial-"+juce::String(scale));
    }
    press("boardPage2");page(5);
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
    press("boardDetailClose");page(5);press("boardJump0");page(0);
    press("preMixer");press("commonDynamics.open.compressor");
    auto* dynamics=find(editor,"commonDynamics.panel");
    require(dynamics && dynamics->isShowing() && !board->isShowing(),"PRE mixer could not open the compressor");
    press("path.head");
    require(mixer->isShowing() && !editor.isStudio() && !board->isShowing() && callback->isShowing(),
            "HEAD did not preserve the selected mixer layout");
    press("path.pre");page(0);
    require(!board->isStudio() && callback->isShowing(),"Switching back to PRE closed the mixer");
    press("preMixer");
    require(board->isStudio() && !callback->isShowing(),"Mixer did not return to the PRE studio");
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
    signalPathTests::capture(editor,directory,"PRE-studio-parallel-A");
    press("boardPage2");page(5);signalPathTests::capture(editor,directory,"PRE-studio-parallel-B");
    press("boardPage1");
    const auto order=p.pedalBoardState().order;auto swapped=order;std::swap(swapped[1],swapped[9]);
    const auto target=button("boardJump9").getBounds().getCentre();
    require(pedalMenuTests::dragPedal(*board,1,target)==9 && p.pedalBoardState().order==swapped,
            "Studio drag did not swap exactly two pedals across parallel paths");
    page(5);
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(1,1,0));
    press("boardUndo");
    require(p.pedalBoardState().order==order,"Studio undo did not restore the two paths");
    press("boardSerial");require(!p.pedalBoardState().parallel && !blend->isShowing(),"Serial studio retained the active parallel blend");
    std::cout<<"PASS PRE studio: real editor, four scales, ten positions, mixer, details, navigation isolation, pedal edits and cross-path drag\n";
}
}
