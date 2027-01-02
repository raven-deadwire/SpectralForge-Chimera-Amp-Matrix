#pragma once
#include "PedalBoardPanel.h"
#include "PublicNameTests.h"
#include <array>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

namespace pedalMenuTests {
inline bool compressorModel(int model) {
    return spectralforge::pedalMenuEntries[(size_t)model].kind==spectralforge::PedalMenuKind::compressor;
}
inline void visibleSliders(juce::Component& root,std::vector<juce::Slider*>& result) {
    for(auto* child:root.getChildren())if(child->isVisible()) {
        if(auto* slider=dynamic_cast<juce::Slider*>(child))result.push_back(slider);
        visibleSliders(*child,result);
    }
}
inline void checkCompressorOverview(juce::Component& board,int owner,int model) {
    const auto check=[](bool value,const char* reason){if(!value)throw std::runtime_error(reason);};
    check(compressorModel(model),"Compressor overview fixture is not a compressor");
    // Compressor pedals are adjusted on their own card, like every other pedal.
    std::vector<juce::Slider*> visible;visibleSliders(board,visible);
    const int shown=std::min(6,spectralforge::pedalModel(model).controlCount);int found=0;
    for(auto* slider:visible)for(int control=0;control<spectralforge::pedalModel(model).controlCount;++control)
        if(slider->getComponentID()==spectralforge::pedalControlID(owner,model,control))++found;
    check(found>=shown,"Compressor card hides its adjustments");
    bool entry=false;
    for(auto* child:board.getChildren())if(auto* button=dynamic_cast<juce::TextButton*>(child);
        button && button->isVisible() && button->getComponentID().startsWith("boardCompressorSpectrumAt"))
        entry=true;
    check(!entry,"Compressor card still replaces its knobs with a spectrum entry");
}
// Mixer and Detail retain the common grid. Studio pedal faces have their own
// controls and placement checks in PedalStudioUITests.
inline std::array<juce::Slider*,5> checkFiveKnobLayout(juce::Component& board,int owner,int model,juce::Component* editor=nullptr) {
    const auto check=[](bool value,const char* reason){if(!value)throw std::runtime_error(reason);};
    check(spectralforge::pedalModel(model).controlCount==5,"Five-knob layout fixture is not a five-control model");
    std::array<juce::Slider*,5> knobs{};
    std::vector<juce::Slider*> visible;visibleSliders(board,visible);
    for(auto* slider:visible)
        for(int control=0;control<5;++control)if(slider->getComponentID()==spectralforge::pedalControlID(owner,model,control)) {
            check(knobs[(size_t)control]==nullptr,"Five-knob view exposes duplicate controls for one parameter");
            knobs[(size_t)control]=slider;
        }
    for(auto* knob:knobs) {
        check(knob!=nullptr,"Five-knob view omits a model control");
        check(board.getLocalBounds().contains(board.getLocalArea(knob,knob->getLocalBounds())),"Five-knob pedal clips outside the board");
        if(editor)check(editor->getLocalBounds().contains(editor->getLocalArea(knob,knob->getLocalBounds())),"Five-knob pedal clips outside the scaled editor");
        for(auto* child:knob->getParentComponent()->getChildren())if(child!=knob && child->isVisible())
            check(!knob->getBounds().intersects(child->getBounds()),"Five-knob pedal overlaps another visible label or control");
    }
    if(compressorModel(model)) {
        auto* spectrum=dynamic_cast<spectralforge::DynamicsSpectrumPanel*>(board.findChildWithID("boardCompressorSpectrum"));
        check(spectrum && spectrum->isVisible() && spectrum->selectedStage()==spectralforge::DynamicsStage::preCompressor,
              "Compressor parameters must be edited beside their own spectrum");
        check(spectrum->graphBounds().getHeight()>=120.f,"PRE compressor spectrum has no usable plot area");
        for(size_t i=0;i<knobs.size();++i) {
            check(knobs[i]->getY()==knobs[0]->getY() && (i==0 || knobs[i]->getX()>knobs[i-1]->getX()),
                  "Five-control compressor must retain all controls below its spectrum");
            check(board.getLocalArea(knobs[i],knobs[i]->getLocalBounds()).getY()>=spectrum->getBottom(),
                  "Compressor controls overlap their spectrum");
        }
        return knobs;
    }
    check(knobs[0]->getY()==knobs[1]->getY() && knobs[1]->getY()==knobs[2]->getY(),"Five-knob pedal must have three knobs across its top row");
    check(knobs[0]->getX()<knobs[1]->getX() && knobs[1]->getX()<knobs[2]->getX(),"Five-knob pedal top-row order is incorrect");
    check(knobs[3]->getY()==knobs[4]->getY() && knobs[3]->getY()>knobs[0]->getBottom(),"Five-knob pedal must have a separate two-knob bottom row");
    check(knobs[3]->getX()==knobs[0]->getX() && knobs[4]->getX()==knobs[2]->getX(),"Five-knob pedal bottom knobs must align left and right with the centre empty");
    return knobs;
}
inline int dragPedal(PedalBoardPanel& dragBoard,int from,juce::Point<int> to,bool* snapped=nullptr,
                     std::optional<juce::Point<int>> grip=std::nullopt) {
    const auto check=[](bool value,const char* reason){if(!value)throw std::runtime_error(reason);};
    const auto source=juce::Desktop::getInstance().getMainMouseSource();const auto start=juce::Time::getCurrentTime();
    const auto grab=grip.value_or(dragBoard.dragHandleBounds(from).getCentre());
    check(dragBoard.getComponentAt(grab)==&dragBoard,"A child covers the pedal drag handle");
    const auto event=[&](juce::Point<int> point,bool dragged){return juce::MouseEvent(source,point.toFloat(),juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),
        1.f,0.f,0.f,0.f,0.f,&dragBoard,&dragBoard,juce::Time::getCurrentTime(),grab.toFloat(),start,1,dragged);};
    dragBoard.mouseDown(event(grab,false));dragBoard.mouseDrag(event({(grab.x+to.x)/2,to.y},true));dragBoard.mouseDrag(event(to,true));
    const int shown=dragBoard.pedalDropPosition();
    // One mid-drag picture for review, beside the other UI snapshots.
    if(const auto directory=juce::File::getCurrentWorkingDirectory().getChildFile("ui-snapshots");snapped && !*snapped && directory.isDirectory()) {
        *snapped=true;const auto file=directory.getChildFile("PRE-board-drag.png");file.deleteFile();
        if(auto stream=file.createOutputStream()){juce::PNGImageFormat png;png.writeImageToStream(dragBoard.createComponentSnapshot(dragBoard.getLocalBounds()),*stream);}
    }
    dragBoard.mouseUp(event(to,true));juce::MessageManager::getInstance()->runDispatchLoopUntil(40);return shown;
}
inline void run() {
    using namespace spectralforge;
    const auto check=[](bool value,const char* reason){if(!value)throw std::runtime_error(reason);};
    const auto settle=[] {juce::MessageManager::getInstance()->runDispatchLoopUntil(40);};
    PedalSelector selector;
    check(selector.getNumItems()==pedalModelCount,"Pedal selector inventory incomplete");
    selector.resetSyncExplicit(30);
    const auto menu=selector.browsingMenu();std::array<int,pedalModelCount> found{};
    int ticked=0,groups=0;
    for(juce::PopupMenu::MenuItemIterator it(menu,false);it.next();)
        if(it.getItem().subMenu!=nullptr)++groups;
    check(groups==11,"Pedals are not grouped into the eleven exclusive effect types");
    for(juce::PopupMenu::MenuItemIterator it(menu,true);it.next();) {
        const auto& item=it.getItem();if(item.itemID==0)continue;
        check(item.itemID>=1 && item.itemID<=pedalModelCount,"Pedal menu has a non-product target");
        check(item.isEnabled,"Implemented pedal disabled in selector");
        check(item.text==pedalMenuName(item.itemID-1),"Pedal selector exposes a hardware name");
        for(const auto* brand:{"Ibanez","Klon","Pro Co","SansAmp","Darkglass","MXR","Origin Effects",
                               "Manley","EHX","Mu-Tron","Boss","Dunlop","Sola Sound","ZVEX","Xotic",
                               "Dallas","SD-1","OCD","M104","JB-2"})
            check(!item.text.containsIgnoreCase(brand),"Pedal popup contains original hardware branding");
        ++found[(size_t)item.itemID-1];if(item.isTicked){++ticked;check(item.itemID==30,"Wrong pedal menu item ticked");}
    }
    for(int count:found)check(count==1,"Pedal missing or duplicated across menu categories");
    check(ticked==1,"Selected pedal repeated across categories");
    check(!selector.selectMenuResult(0) && !selector.selectMenuResult(pedalModelCount+1),"Invalid pedal menu result accepted");
    for(int opposite:{0,1}) {
        PedalBoardState state;state.instances[0].model=29;state.instances[5].model=opposite;
        const auto choices=pedalStudio::replacementMenu(selector,state,0);
        int shown=0;bool cancel=false,identified=false;
        for(juce::PopupMenu::MenuItemIterator it(choices,true);it.next();) {
            const auto& item=it.getItem();
            if(item.isSectionHeader && item.text.contains("Angry Blue"))identified=true;
            if(item.itemID==pedalModelCount+1){cancel=item.text=="Cancel";continue;}
            if(item.itemID<=0)continue;
            const int model=item.itemID-1;
            check(model>0 && model<pedalModelCount,"Replace exposes a removal or unknown choice");
            const bool treadle=model==30 || model==43 || model==47 || model==51;
            check(item.isEnabled==(!opposite || !treadle),"Replace menu permits a collision or blocks a valid pedal");
            check(item.isTicked==(model==29),"Replace menu marks the wrong current model");
            ++shown;
        }
        check(identified && cancel && shown==pedalModelCount-1,"Replace menu lost its title, cancel action or model inventory");
    }
    for(int family=0;family<int(modelFamilies.size());++family) {
        const auto names=effectFamilyMenuNames(family);
        check(names.size()==effectSelectableCount(family),"Rack effect alias inventory incomplete");
        for(int model=0;model<names.size();++model)
            check(!names[model].containsIgnoreCase(modelInfo(family,model).reference),"Rack selector exposes original reference");
    }

    // A timer refresh between keyboard input and JUCE's asynchronous callback
    // must not discard the selected pedal or restore an old model bank.
    selector.resetSyncExplicit(1);int delivered=0;
    selector.onChange=[&]{selector.acceptSelection();delivered=selector.getSelectedId();};
    selector.keyPressed(juce::KeyPress(juce::KeyPress::downKey));selector.syncSelectedId(1);
    check(selector.getSelectedId()==2,"Pedal timer refresh discarded pending keyboard selection");
    settle();check(delivered==2,"Pedal callback received stale model");
    selector.syncSelectedId(3);check(selector.getSelectedId()==3,"Later host selection blocked by menu sync");
    selector.onChange=nullptr;
    selector.setBounds(40,40,250,30);selector.addToDesktop(juce::ComponentPeer::windowIsTemporary);selector.setVisible(true);
    for(int attempt=0;attempt<2;++attempt) {
        selector.keyPressed(juce::KeyPress(juce::KeyPress::returnKey));settle();
        check(selector.isPopupActive(),"Pedal popup cannot open or reopen");
        juce::PopupMenu::dismissAllActiveMenus();settle();
        check(!selector.isPopupActive(),"Pedal popup cancel retained menu-active state");
    }
    selector.removeFromDesktop();

    const auto storage=std::make_unique<ChimeraProcessor>();auto& processor=*storage;
    PedalBoardPanel board(processor);board.setBounds(0,0,1140,416);board.setVisible(true);
    auto* first=dynamic_cast<PedalSelector*>(board.findChildWithID("boardModelAt0"));
    check(first!=nullptr && first->isEnabled(),"Board model selector missing or disabled");
    auto* reference=dynamic_cast<juce::Label*>(board.findChildWithID("boardReferenceAt0"));
    check(reference!=nullptr,"Selected pedal reference caption is missing");
    for(int model=1;model<pedalModelCount;++model) {
        check(first->selectMenuResult(model+1),"Pedal reference target cannot be selected");
        check(reference->isVisible() && reference->getText()==pedalDescription(model) && reference->getText().isNotEmpty(),
              "Selected pedal does not describe its sound");
        publicNameTests::componentText(board,"selected PRE pedal");
        check(reference->getY()>=first->getBottom() && board.getLocalBounds().contains(reference->getBounds()),
              "Pedal reference is not visible below the selector");
        check(reference->getFont().getHeight()>=11.f && reference->getMinimumHorizontalScale()==1.f,
              "Pedal reference shrinks below its readable caption size");
        const auto font=reference->getFont();
        juce::GlyphArrangement glyphs;glyphs.addLineOfText(font,reference->getText(),0,0);
        check(glyphs.getBoundingBox(0,-1,true).getWidth()<=reference->getWidth()-10,
              "Hardware reference is too long for the visible pedal card");
        for(auto* child:board.getChildren())if(child!=reference && child->isVisible())
            check(!reference->getBounds().intersects(child->getBounds()),"Pedal reference overlaps another visible control");
    }
    first->selectMenuResult(1);
    check(!reference->isVisible() && reference->getText().isEmpty(),"Empty slot retains a stale hardware reference");
    check(first->selectMenuResult(30),"Cannot select Angry Blue through real board control");
    check(processor.pedalBoardState().instances[0].model==29,"Pedal selection waits for approval before loading DSP");
    check(juce::Component::getNumCurrentlyModalComponents()==0,"Pedal selection opened a parameter-bank alert");
    auto* power=dynamic_cast<juce::TextButton*>(board.findChildWithID("boardBypassAt0"));
    check(power!=nullptr && power->getButtonText()=="ON","Active pedal does not expose explicit ON state");
    power->triggerClick();settle();
    check(power->getButtonText()=="OFF" && processor.pedalBoardState().instances[0].bypass,
          "Pedal OFF button does not bypass the actual selected instance");
    power->triggerClick();settle();
    check(power->getButtonText()=="ON" && !processor.pedalBoardState().instances[0].bypass,
          "Pedal ON button did not restore the selected instance");
    auto* copy=dynamic_cast<juce::Button*>(board.findChildWithID("boardCopyAt0"));
    check(copy!=nullptr && copy->isEnabled(),"Copy control unavailable with empty destination slot");
    copy->triggerClick();settle();
    const auto copied=processor.pedalBoardState();int duplicates=0;
    for(const auto& instance:copied.instances)if(instance.model==29)++duplicates;
    check(duplicates==2,"Pedal copy did not immediately create independent destination instance");
    check(juce::Component::getNumCurrentlyModalComponents()==0,"Pedal copy opened a parameter-bank alert");
    auto* detail=dynamic_cast<juce::Button*>(board.findChildWithID("boardDetailAt0"));
    check(detail!=nullptr,"Stable pedal detail button ID missing");detail->triggerClick();settle();
    auto* close=dynamic_cast<juce::Button*>(board.findChildWithID("boardDetailClose"));
    auto* title=dynamic_cast<juce::Label*>(board.findChildWithID("boardDetailTitle"));
    check(close!=nullptr && close->isVisible() && title!=nullptr && title->getText()=="Angry Blue",
          "Pedal detail view did not open the selected product controls");
    auto* detailReference=dynamic_cast<juce::Label*>(board.findChildWithID("boardDetailReference"));
    check(detailReference && detailReference->isVisible() && detailReference->getText()==pedalDescription(29) && !reference->isVisible(),
          "Detailed pedal view does not retain the selected sound description");
    publicNameTests::componentText(board,"PRE detail panel");
    for(auto* child:board.getChildren())if(child!=close && child->isVisible())
        check(!close->getBounds().intersects(child->getBounds()),"Return button overlaps a visible pedal-detail control");
    close->triggerClick();settle();
    check(first->isVisible() && !close->isVisible(),"Pedal detail view did not return to its board page");

    // Every four-control pedal uses two columns and two rows on its card and
    // detailed view, independently of which family supplies the DSP.
    for(int model=1;model<pedalModelCount;++model)if(pedalModel(model).controlCount==4) {
        first->selectMenuResult(model+1);settle();
        const auto layout=[&] {
            std::set<int> x,y;int count=0;
            std::vector<juce::Slider*> visible;visibleSliders(board,visible);
            for(auto* slider:visible)
                for(int control=0;control<4;++control)if(slider->getComponentID()==pedalControlID(0,model,control)) {
                    ++count;x.insert(slider->getX());y.insert(slider->getY());
                    check(board.getLocalBounds().contains(board.getLocalArea(slider,slider->getLocalBounds())),"Four-control pedal clips outside its board");
                }
            check(count==4 && x.size()==2 && y.size()==2,"Four-control pedal is not laid out in a 2 by 2 grid");
        };
        layout();detail->triggerClick();settle();layout();
        auto* detailPower=dynamic_cast<juce::TextButton*>(board.findChildWithID("boardDetailBypass"));
        check(detailPower && detailPower->isVisible() && detailPower->getButtonText()=="ON","Detail view is missing ON/OFF control");
        detailPower->triggerClick();settle();
        check(detailPower->getButtonText()=="OFF" && processor.pedalBoardState().instances[0].bypass,"Detail OFF does not bypass pedal DSP");
        detailPower->triggerClick();settle();close->triggerClick();settle();
    }
    // Creative five-control cards/details retain 3 + 2 geometry. Compressor
    // cards open a spectrum editor whose attached controls remain editable.
    int fiveControlModels=0;
    for(int model=1;model<pedalModelCount;++model)if(pedalModel(model).controlCount==5) {
        ++fiveControlModels;first->selectMenuResult(model+1);settle();
        const bool compressor=compressorModel(model);
        if(compressor)checkCompressorOverview(board,0,model);
        for(int view=0;view<2;++view) {
            if((view || compressor) && !close->isVisible()){detail->triggerClick();settle();}
            const auto knobs=checkFiveKnobLayout(board,0,model);
            for(int control=0;control<5;++control) {
                auto* parameter=processor.parameters().getParameter(pedalControlID(0,model,control));
                check(parameter!=nullptr,"Five-knob model has no host parameter");
                knobs[(size_t)control]->setValue(parameter->convertFrom0to1(view?.73f:.27f),juce::sendNotificationSync);
                check(std::abs(processor.parameters().getRawParameterValue(pedalControlID(0,model,control))->load()-knobs[(size_t)control]->getValue())<.002,
                      "Five-knob editing callback does not reach the selected parameter bank");
            }
        }
        close->triggerClick();settle();
    }
    check(fiveControlModels==8,"Five-knob regression did not cover every current five-control model");   // six released + Multi Comp, Q 535
    // State/automation updates must not activate the compatibility audio path;
    // pressing an actual control key does activate it.
    first->selectMenuResult(28);settle();processor.setPedalBoardEnabled(false);
    const auto id=pedalControlID(0,27,0);auto* parameter=processor.parameters().getParameter(id);
    check(parameter!=nullptr,"Pedal parameter missing from product state");parameter->setValueNotifyingHost(.25f);settle();
    check(!processor.pedalBoardState().enabled,"APVTS notification unexpectedly activated the new board");
    auto* bypassParameter=processor.parameters().getParameter(pedalBypassID(0,27));
    check(bypassParameter!=nullptr,"Pedal bypass parameter missing");
    bypassParameter->setValueNotifyingHost(1.f);settle();
    check(!processor.pedalBoardState().enabled && power->getButtonText()=="OFF" && power->getToggleState(),
          "Bypass automation failed to update OFF or incorrectly activated the board");
    detail->triggerClick();settle();
    auto* recalledDetailPower=dynamic_cast<juce::TextButton*>(board.findChildWithID("boardDetailBypass"));
    check(recalledDetailPower && recalledDetailPower->getButtonText()=="OFF" && !processor.pedalBoardState().enabled,
          "Opening pedal details changed the bypassed compatibility audio path");
    bypassParameter->setValueNotifyingHost(0.f);settle();
    check(!processor.pedalBoardState().enabled && recalledDetailPower->getButtonText()=="ON" && power->getButtonText()=="ON",
          "Host bypass update failed to synchronize both power controls without activation");
    close->triggerClick();settle();
    juce::Slider* activeControl=nullptr;
    for(auto* child:board.getChildren())if(auto* slider=dynamic_cast<juce::Slider*>(child);slider && slider->isVisible() && slider->getComponentID()==id)activeControl=slider;
    check(activeControl && activeControl->keyPressed(juce::KeyPress(juce::KeyPress::upKey)),"Pedal keyboard edit was not accepted");
    check(processor.pedalBoardState().enabled,"A deliberate keyboard pedal edit did not activate its audio path");
    {   // Drag to reorder: a real pointer gesture on the title strip.
        const auto dragStorage=std::make_unique<ChimeraProcessor>();auto& dragProcessor=*dragStorage;
        auto* mode=dragProcessor.parameters().getParameter("mode");mode->setValueNotifyingHost(mode->convertTo0to1(2.f));
        dragProcessor.setPedalModel(0,26);dragProcessor.setPedalModel(1,31);dragProcessor.setPedalModel(2,29);
        PedalBoardPanel dragBoard(dragProcessor);dragBoard.setBounds(0,0,1140,416);dragBoard.setVisible(true);dragBoard.visibilityChanged();settle();
        const auto source=juce::Desktop::getInstance().getMainMouseSource();const auto start=juce::Time::getCurrentTime();bool snapped=false;
        const auto drag=[&](int from,juce::Point<int> to){return dragPedal(dragBoard,from,to,&snapped);};
        const auto before=dragProcessor.pedalBoardState();
        check(drag(0,{3*230+100,200})==3,"Dragging over slot 4 does not target it");
        const auto after=dragProcessor.pedalBoardState();
        check(after.order[3]==before.order[0] && after.order[0]==before.order[1] && after.order[1]==before.order[2] && after.order[2]==before.order[3],
              "Dropping a dragged pedal did not insert it at the target slot");
        check(dynamic_cast<juce::Label*>(dragBoard.findChildWithID("boardNotice"))->getText().contains("Order changed"),"A drop does not confirm the new order");
        check(!dragBoard.isDraggingPedal(),"The drag stays active after release");
        drag(3,{1*230+50,1000});
        check(dragProcessor.pedalBoardState().order==after.order,"Releasing outside the board still moved the pedal");
        drag(3,{3*230+40,120});
        check(dragProcessor.pedalBoardState().order==after.order,"Releasing over its own slot moved the pedal");
        {   // A short press is a click, not a move.
            const auto grab=dragBoard.dragHandleBounds(3).getCentre();
            const auto event=[&](juce::Point<int> point,bool dragged){return juce::MouseEvent(source,point.toFloat(),juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),
                1.f,0.f,0.f,0.f,0.f,&dragBoard,&dragBoard,juce::Time::getCurrentTime(),grab.toFloat(),start,1,dragged);};
            dragBoard.mouseDown(event(grab,false));dragBoard.mouseDrag(event(grab.translated(3,0),true));
            check(!dragBoard.isDraggingPedal(),"A 3 px wobble starts a drag");dragBoard.mouseUp(event(grab.translated(3,0),true));
            check(dragProcessor.pedalBoardState().order==after.order,"A click on the handle moved the pedal");}
        check(drag(3,{20,200})==0,"Dragging to the first slot does not target it");
        const auto left=dragProcessor.pedalBoardState();
        check(left.order[0]==before.order[0] && left.order[1]==before.order[1] && left.order[2]==before.order[2],"Dragging the pedal back did not restore the order");
        dragProcessor.undoPedalEdit();check(dragProcessor.pedalBoardState().order==after.order,"A drag move is not one undo step");
        // Empty slots have no handle.
        const auto empty=dragBoard.dragHandleBounds(4).getCentre();
        dragBoard.mouseDown(juce::MouseEvent(source,empty.toFloat(),juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),1.f,0.f,0.f,0.f,0.f,&dragBoard,&dragBoard,juce::Time::getCurrentTime(),empty.toFloat(),start,1,false));
        dragBoard.mouseDrag(juce::MouseEvent(source,juce::Point<float>(30.f,200.f),juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),1.f,0.f,0.f,0.f,0.f,&dragBoard,&dragBoard,juce::Time::getCurrentTime(),empty.toFloat(),start,1,true));
        check(!dragBoard.isDraggingPedal(),"An empty slot can be dragged");
        dragBoard.mouseUp(juce::MouseEvent(source,juce::Point<float>(30.f,200.f),juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier),1.f,0.f,0.f,0.f,0.f,&dragBoard,&dragBoard,juce::Time::getCurrentTime(),empty.toFloat(),start,1,true));
        check(dragProcessor.pedalBoardState().order==after.order,"Dragging an empty slot changed the order");
        const auto button=[&](const juce::String& id) {
            auto* control=dynamic_cast<juce::Button*>(dragBoard.findChildWithID(id));
            check(control && control->isVisible() && control->isEnabled() && dragBoard.getLocalBounds().contains(control->getBounds()),
                  "PRE page navigation or action missing, disabled or clipped");
            return control;
        };
        const auto click=[&](const juce::String& id){button(id)->triggerClick();settle();};
        const auto checkPage=[&](int page) {
            for(int position=0;position<pedalBoardCapacity;++position) {
                auto* box=dynamic_cast<PedalSelector*>(dragBoard.findChildWithID("boardModelAt"+juce::String(position)));
                check(box && box->isVisible()==(position/5==page),"Wrong five positions displayed on this PRE page");
                if(box->isVisible())check(box->isEnabled() && dragBoard.getLocalBounds().contains(box->getBounds()),"Visible PRE selector inaccessible");
                button("boardJump"+juce::String(position));
            }
        };
        const auto values=[&]{std::vector<float> v;for(auto* q:dragProcessor.getParameters())v.push_back(q->getValue());return v;};
        const auto snapshot=values();
        click("boardPage2");checkPage(1);click("boardPage1");checkPage(0);click("boardJump9");checkPage(1);
        check(values()==snapshot,"PRE page navigation wrote a parameter");
        auto* last=dynamic_cast<PedalSelector*>(dragBoard.findChildWithID("boardModelAt9"));
        check(last && last->selectMenuResult(41) && dragProcessor.pedalBoardState().instances[9].model==40,"Last PRE selector is disconnected");
        click("boardBypassAt9");check(dragProcessor.pedalBoardState().instances[9].bypass,"Last PRE bypass targeted another owner");
        click("boardDetailAt9");click("boardDetailClose");checkPage(1);
        click("boardPage1");
        check(drag(3,button("boardJump9")->getBounds().getCentre())==9,"PRE drag cannot target the second page");
        checkPage(1);
        const auto across=dragProcessor.pedalBoardState();
        check(across.order==PedalOrder{1,2,3,4,5,6,7,8,9,0} && last->getSelectedId()==27 && across.instances[9].bypass,
              "Cross-page drag lost the model, order or bypass state");
        check(drag(9,button("boardJump3")->getBounds().getCentre())==3 && dragProcessor.pedalBoardState().order==after.order,
              "Dragging back to the first page failed to restore the order");
        checkPage(0);
        auto* tap=dynamic_cast<juce::Slider*>(dragBoard.findChildWithID("boardLowTapControl"));
        check(tap && tap->isEnabled() && tap->getMinimum()==0 && tap->getMaximum()==10,"Matrix LOW tap does not span both pages");
        tap->setValue(10,juce::sendNotificationSync);
        check(dragProcessor.pedalBoardState().lowTap==10,"Matrix LOW slider did not select position ten");
        click("boardUndo");check(tap->getValue()==after.lowTap,"Undo left the extended LOW slider stale");
        click("boardRedo");check(tap->getValue()==10,"Redo did not restore the extended LOW slider");
        auto* blend=dynamic_cast<juce::Slider*>(dragBoard.findChildWithID("boardBlend"));
        check(blend && !blend->isVisible(),"Serial PRE exposed a parallel blend");
        click("boardParallel");
        check(dragProcessor.pedalBoardState().parallel && blend->isVisible() && blend->isEnabled()
              && dragBoard.getLocalBounds().contains(blend->getBounds()),"Parallel routing did not expose the A/B blend");
        blend->setValue(.75,juce::sendNotificationSync);
        check(std::abs(dragProcessor.pedalBoardState().blend-.75f)<1.e-5f,"PRE blend slider is disconnected from the processor");
        dragProcessor.parameters().getParameter("boardBlend")->setValueNotifyingHost(.25f);settle();
        check(std::abs(blend->getValue()-.25)<1.e-5,"Automating PRE blend did not refresh the slider");
        auto swapped=after.order;std::swap(swapped[3],swapped[9]);
        check(drag(3,button("boardJump9")->getBounds().getCentre())==9 && dragProcessor.pedalBoardState().order==swapped,
              "Parallel drag moved other pedals into the opposite branch");
        checkPage(1);click("boardUndo");
        check(dragProcessor.pedalBoardState().order==after.order,"Parallel swap was not one undo action");
        click("boardSerial");
        check(!dragProcessor.pedalBoardState().parallel && !blend->isVisible()
              && std::abs(dragProcessor.pedalBoardState().blend-.25f)<1.e-5f,"Series routing forgot the stored parallel blend");
    }
    std::cout<<"PASS pedal menus: "<<pedalModelCount-1<<" DSPs in 11 exclusive categories, alias-only lists with separate readable hardware captions, async selection and popup reopen, immediate load/copy without dialogs, ON/OFF, four-control 2 by 2 layouts, all "<<fiveControlModels<<" five-control models with real callbacks, creative 3 + 2 layouts, compressor spectrum editors, and user-only board activation\n";
}
}
