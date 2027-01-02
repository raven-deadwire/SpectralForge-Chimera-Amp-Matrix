#pragma once
#include "KnobInteraction.h"
#include "PluginProcessor.h"
#include "HardwareArtwork.h"
#include "EffectSelectionCatalog.h"
#include "UIRefresh.h"
#include "PedalStudio.h"
#include "DynamicsSpectrumPanel.h"

namespace spectralforge::pedalStudio {
// Use the same catalogue IDs as the pedal's printed name. Removing a pedal
// has its own X button, so the first line identifies the current slot.
inline juce::PopupMenu replacementMenu(const PedalSelector& selector,const PedalBoardState& state,int position) {
    auto menu=selector.browsingMenu();
    const auto current=atPosition(state,position);
    bool blocked=false;
    for(juce::PopupMenu::MenuItemIterator it(menu,true);it.next();) {
        auto& item=it.getItem();
        if(item.itemID==1) {
            item.text="REPLACE   "+juce::String(position+1).paddedLeft('0',2)+"   /   "+pedalMenuName(current);
            item.itemID=0;item.isSectionHeader=true;item.isEnabled=false;item.isTicked=false;
        } else if(item.itemID>1) {
            const int model=item.itemID-1;
            item.isTicked=model==current;
            if(!canReplace(state,position,model)){item.isEnabled=false;blocked=true;}
        }
    }
    menu.addSeparator();
    if(blocked)menu.addSectionHeader("Free slot "+juce::String(across(position)+1)+" for a treadle");
    menu.addItem(pedalModelCount+1,"Cancel");
    return menu;
}
}

// Studio shows both rows. Mixer focuses on five positions. Selection and copying happen
// immediately; bank ownership, MIDI state and undo remain processor operations.
class PedalBoardPanel final : public juce::Component, private juce::Timer {
    using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA=juce::ParameterAttachment;
    // APVTS notifications update the control without activating another audio
    // path. Only deliberate mouse, keyboard or textbox edits activate the board.
    class BoardSlider final : public juce::Slider, private juce::Label::Listener,
                              private juce::TextEditor::Listener {
        juce::String editorText;
        void labelTextChanged(juce::Label*) override {}
        void editorShown(juce::Label*,juce::TextEditor& editor) override {
            editorText=editor.getText();editor.addListener(this);
        }
        void textEditorTextChanged(juce::TextEditor& editor) override {
            if(editor.getText()!=editorText)activate();
        }
        void activate() {if(isEnabled() && onUserEdit)onUserEdit();}
    public:
        std::function<void()> onUserEdit;
        using Kind=spectralforge::pedalStudio::ControlType;
        bool studio{},darkFace{};
        Kind kind=Kind::dial;
        juce::Image treadPrint;
        int modelId{},frontIndex{},legendHeight=14;
        bool switchMode() const {return studio && (kind==Kind::stomp || kind==Kind::lever);}
        void stepSwitch() {
            if(!isEnabled())return;
            activate();
            juce::Slider::ScopedDragNotification gesture(*this);
            const auto step=getInterval()>0.?getInterval():getMaximum()-getMinimum();
            setValue(getValue()>=getMaximum()?getMinimum():getValue()+step,juce::sendNotificationSync);
        }
        spectralforge::pedalStudio::Knob finish{};
        void updateReadout() {
            for(auto* child:getChildren())if(auto* label=dynamic_cast<juce::Label*>(child)) {
                const float opacity=!studio || isMouseOverOrDragging(true) || hasKeyboardFocus(true) || label->isBeingEdited()?1.f:0.f;
                if(label->getAlpha()!=opacity)label->setAlpha(opacity);
            }
        }
        void paint(juce::Graphics& g) override {
            if(!studio){juce::Slider::paint(g);return;}
            using namespace spectralforge::pedalStudio;
            const auto r=getLocalBounds().withTrimmedBottom(legendHeight).toFloat();
            const auto value=float(valueToProportionOfLength(getValue()));
            const bool active=isMouseOverOrDragging(true)||hasKeyboardFocus(true);
            if(modelId==51 && kind!=Kind::tread) {
                if(kind==Kind::lever)redArc::mode(g,r,value>.5f,active);
                else redArc::encoder(g,r,value,active);
                return;
            }
            if(topLegend(modelId) && kind==Kind::dial) {
                dynamicWah::knob(g,getLocalBounds().withTrimmedTop(legendHeight).toFloat(),value,active,isEnabled());
                return;
            }
            if(sideWah(modelId) && kind==Kind::dial) {
                classicWah::wheel(g,r,value,active,modelId,frontIndex);
                return;
            }
            switch(kind) {
                case Kind::slide:
                    modPanels::slider(g,topLegend(modelId)?getLocalBounds().withTrimmedTop(legendHeight).toFloat():r,
                                      value,active,modelId);
                    break;
                case Kind::tread:treadle(g,r,value,active,modelId,treadPrint);break;
                case Kind::stomp:foot(g,r,value>.5f,isMouseButtonDown(),active,modelId,true);break;
                case Kind::lever: {
                    if((modelId==4 && frontIndex>=7) || ((modelId==12 || modelId==13) && frontIndex>=3)) {
                        drivePanels::slider(g,r,modelId,frontIndex,value>.5f,active);
                        break;
                    }
                    const float x=r.getCentreX(),y=r.getCentreY(),radius=juce::jmin(r.getWidth(),r.getHeight())*.31f;
                    const float tip=y+radius*(1.f-2.f*value);
                    g.setColour(juce::Colour(0x9a080505));g.fillEllipse(hardware::disc(x,y+1,radius+1));
                    g.setGradientFill(hardware::nickel(x-radius,x+radius));g.fillEllipse(hardware::disc(x,y,radius));
                    g.setColour(juce::Colour(0xff161212));g.fillEllipse(hardware::disc(x,y,radius*.68f));
                    g.setGradientFill(hardware::nickel(x-2,x+2));g.drawLine(x,y,x,tip,4.f);
                    g.fillEllipse(hardware::disc(x,tip,radius*.48f));
                    g.setColour(juce::Colour(active?0xffffc764:0xffeee8dc));
                    g.drawEllipse(hardware::disc(x,tip,radius*.45f),.9f);
                    if(active)g.drawEllipse(hardware::disc(x,y,radius+1),1.f);
                    break;
                }
                case Kind::dial:dial(g,r,value,darkFace,active,finish);break;
            }
            if(active && switchMode()) {
                auto caption=getLocalBounds().withTop(getHeight()-legendHeight);
                g.setColour(juce::Colour(0xff151514));g.fillRoundedRectangle(caption.toFloat(),2);
                g.setColour(juce::Colour(0xfff5d094));g.setFont(juce::FontOptions(11.f,juce::Font::bold));
                g.drawFittedText(getTextFromValue(getValue()),caption,juce::Justification::centred,1,.55f);
            }
        }
        void mouseDoubleClick(const juce::MouseEvent& event) override {
            if(switchMode())return;
            if(studio){showTextBox();updateReadout();}else juce::Slider::mouseDoubleClick(event);
        }
        void watchTextBox() {
            for(auto* child:getChildren())if(auto* label=dynamic_cast<juce::Label*>(child))label->addListener(this);
        }
        void mouseDown(const juce::MouseEvent& event) override {
            if(switchMode()) {
                if(!event.mods.isPopupMenu())stepSwitch();
                return;
            }
            if(!event.mods.isPopupMenu())activate();
            juce::Slider::mouseDown(event);
        }
        void mouseDrag(const juce::MouseEvent& e) override {if(!switchMode())juce::Slider::mouseDrag(e);}
        void mouseUp(const juce::MouseEvent& e) override {if(!switchMode())juce::Slider::mouseUp(e);}
        void mouseWheelMove(const juce::MouseEvent& event,const juce::MouseWheelDetails& wheel) override {
            if(isScrollWheelEnabled() && (wheel.deltaX!=0 || wheel.deltaY!=0))activate();
            juce::Slider::mouseWheelMove(event,wheel);
        }
        bool keyPressed(const juce::KeyPress& key) override {
            if(switchMode() && (key.isKeyCode(juce::KeyPress::spaceKey) || key.isKeyCode(juce::KeyPress::returnKey))) {
                stepSwitch();return true;
            }
            if(studio && key.isKeyCode(juce::KeyPress::returnKey)){showTextBox();updateReadout();return true;}
            const bool handled=juce::Slider::keyPressed(key);if(handled)activate();return handled;
        }
    };
    struct Control {
        juce::Label label;BoardSlider slider;juce::TextButton midi{"MIDI"};
        std::unique_ptr<SA> attachment;
    };
    // Retain the actual bypass button, keyboard focus and accessible ON/OFF
    // label. The cap, pilot light and shadow are just its hardware finish.
    struct Footswitch final : juce::TextButton {
        using juce::TextButton::TextButton;
        bool studio{};int modelId{};
        void paintButton(juce::Graphics& g,bool over,bool down) override {
            if(studio) {
                spectralforge::pedalStudio::foot(g,getLocalBounds().toFloat(),isEnabled() && !getToggleState(),
                                                  down,over||hasKeyboardFocus(true),modelId);return;
            }
            const auto plate=getLocalBounds().toFloat().reduced(.6f);
            g.setColour(juce::Colour(0xff101214));g.fillRoundedRectangle(plate,5.f);
            g.setColour(juce::Colour(hasKeyboardFocus(true)||over?0xffedd198:0xff45494b));
            g.drawRoundedRectangle(plate,5.f,1.f);
            const auto active=isEnabled() && !getToggleState();
            const auto dial=[&](float x,float y,float r,juce::uint32 light,juce::uint32 shade) {
                g.setGradientFill({juce::Colour(light),x-r*.5f,y-r,juce::Colour(shade),x+r*.3f,y+r,false});
                g.fillEllipse(x-r,y-r,r*2,r*2);
            };
            const auto y=plate.getCentreY();
            const float travel=down?1.5f:0.f;
            dial(18,y,13,0xffe5d8bf,0xff59504a);
            dial(18,y,11,0xff181410,0xffccc5ba);
            dial(18,y+travel,9,0xffe4d9c8,0xff332e28);
            dial(18,y+travel-.8f,7.9f,0xfff3ebdf,0xff8c867c);
            if(active) {
                g.setGradientFill({juce::Colour(0xafffba39),43,y,juce::Colour(0x00ff8820),54,y,true});
                g.fillEllipse(32,y-11,22,22);
            }
            dial(43,y,4.5f,0xff0e0e0d,0xff645e52);
            dial(43,y,3.4f,active?0xfffffee7:0xff595755,active?0xffff8400:0xff1d1817);
            g.setColour(juce::Colour(active?0xffffe4b1:0xffa6a29a));
            g.setFont(juce::FontOptions(12.f,juce::Font::bold));
            g.drawText(getButtonText(),50,0,getWidth()-54,getHeight(),juce::Justification::centred);
        }
    };
    struct ReplaceButton final : juce::TextButton {
        ReplaceButton():juce::TextButton("REPLACE"){setMouseCursor(juce::MouseCursor::PointingHandCursor);}
        void paintButton(juce::Graphics& g,bool over,bool down) override {
            const auto area=getLocalBounds().toFloat().reduced(.6f);
            const bool focus=over || hasKeyboardFocus(true);
            g.setColour(juce::Colour(down?0xffaf834d:focus?0xffffdaa1:0xffdbb77e));
            g.fillRoundedRectangle(area,3.f);
            g.setColour(juce::Colour(focus?0xffffedd1:0xfff4d5a6));
            g.drawRoundedRectangle(area,3.f,focus?1.5f:.8f);
            g.setColour(juce::Colour(0xff1d160e));
            g.setFont(juce::FontOptions(11.8f,juce::Font::bold));
            g.drawFittedText(getButtonText(),getLocalBounds().withTrimmedLeft(2).withTrimmedRight(12),
                             juce::Justification::centred,1,.8f);
            const float x=area.getRight()-7.f,y=area.getCentreY();
            juce::Path arrow;arrow.startNewSubPath(x-3,y-1.5f);arrow.lineTo(x,y+1.5f);arrow.lineTo(x+3,y-1.5f);
            g.strokePath(arrow,juce::PathStrokeType(1.5f));
        }
    };
    struct Card {
        PedalSelector model;Footswitch bypass{"ON"};juce::TextButton left{"<"},right{">"},copy{"COPY"},remove{"X"},detail{"CONTROLS"},spectrumEdit{"SPECTRUM EDITOR"};
        ReplaceButton replace;
        juce::Label title,reference;std::array<Control,spectralforge::pedalMaxControls> controls;std::unique_ptr<BA> attachment;
        int owner{-1},modelId{-1};
    };
    ChimeraProcessor& processor;
    static constexpr int capacity=spectralforge::pedalBoardCapacity, pageSize=5;
    static_assert(capacity==2*pageSize);
    int pageStart{};
    bool studio{};
    spectralforge::pedalStudio::FaceLook studioNames;
    std::optional<juce::SharedResourcePointer<spectralforge::pedalStudio::Artwork>> studioArt;
    std::array<Card,capacity> cards;
    spectralforge::pedalStudio::Bays slots{};
    // Keep both signal paths in view. Click to edit a row or drop directly
    // onto any destination, including an empty slot on the opposite path.
    struct TargetButton final : juce::TextButton {
        bool occupied{},bypassed{},pathB{};
        void paintButton(juce::Graphics& g,bool over,bool down) override {
            auto area=getLocalBounds().toFloat().reduced(.7f);
            const auto ink=juce::Colour(pathB?0xffa0d9ed:0xffebc887);
            g.setColour(ink.withAlpha(down?.34f:over?.26f:getToggleState()?.16f:.055f));
            g.fillRoundedRectangle(area,3.f);
            if(over || hasKeyboardFocus(true) || getToggleState()) {
                g.setColour(ink.withAlpha(over||hasKeyboardFocus(true)?.92f:.46f));
                g.drawRoundedRectangle(area,3.f,1.f);
            }
            g.setColour(occupied && !bypassed?ink:juce::Colour(0xffadb0ad));
            g.setFont(juce::FontOptions(11.5f,juce::Font::bold));
            g.drawFittedText(getButtonText(),getLocalBounds().reduced(3,0),juce::Justification::centred,1,.8f);
            if(occupied && bypassed)g.drawHorizontalLine(getHeight()/2,5.f,float(getWidth()-5));
        }
    };
    std::array<TargetButton,capacity> jumps;
    juce::TextButton serial{"SERIAL"},parallel{"PARALLEL"};
    BoardSlider blend;
    juce::Label balance;
    std::unique_ptr<SA> blendAttachment;
    bool parallelMode{};
    juce::Rectangle<int> grArea() const {
        if(studio)return {1068,636,95,22};
        return detailedOwner<0?juce::Rectangle<int>(1042,398,96,17):juce::Rectangle<int>(842,7,86,25);
    }
    void displayBlend() {
        const auto b=juce::roundToInt(blend.getValue()*100.0);
        balance.setText("A  "+juce::String(100-b)+"%    /    "+juce::String(b)+"%  B",juce::dontSendNotification);
    }
    juce::TextButton firstPage{"1 - 5"},secondPage{"6 - 10"};
    // < and > move a pedal the way they point. Studio rows run right to left,
    // the compact cards left to right.
    int step(bool right) const noexcept {return right==studio?-1:1;}
    bool canMove(int position,bool right) const noexcept {return juce::isPositiveAndBelow(position+step(right),capacity);}
    bool displayed(int position) const noexcept {return studio || (position>=pageStart && position<pageStart+pageSize);}
    void followOwner(int owner,const spectralforge::PedalBoardState& state) {
        for(int i=0;i<capacity;++i)if(state.order[size_t(i)]==owner){pageStart=(i/pageSize)*pageSize;return;}
    }
    bool transfer(int owner,int dest) {
        const bool ok=processor.movePedalTo(owner,dest,true);
        if(ok)pageStart=(dest/pageSize)*pageSize;
        notice.setText(ok?"Order changed. Moving across the LOW TAP changes the LOW input.":
            "Treadles use both cells in a column. Move or remove the opposite pedal first.",juce::dontSendNotification);
        return ok;
    }
    void move(int owner,int direction) {
        const auto state=processor.pedalBoardState();
        for(int i=0;i<capacity;++i)if(state.order[size_t(i)]==owner) {
            int dest=i+direction;
            while(juce::isPositiveAndBelow(dest,capacity) && spectralforge::pedalStudio::covered(state,dest))dest+=direction;
            if(juce::isPositiveAndBelow(dest,capacity))transfer(owner,dest);
            break;
        }
        refresh();
    }
    std::array<Control,spectralforge::pedalMaxControls> details;
    juce::TextButton close{"BACK TO PEDALS"},undo{"UNDO"},redo{"REDO"},detailBypass{"ON"};
    juce::Label notice,detailTitle,detailReference,tapLabel,compressorStatus;
    BoardSlider tap;

    std::unique_ptr<BA> detailBypassAttachment;
    juce::Component detailContent;
    juce::Viewport detailViewport;
    std::unique_ptr<spectralforge::DynamicsSpectrumPanel> compressorSpectrum;
    int detailedOwner{-1},detailedModel{-1};
    bool syncing{},dragging{},compactPairs{};
    int dragSource{-1},dragOwner{-1},dropPosition{-1};
    juce::Point<int> dragPoint;
    int handleAt(juce::Point<int> point) const {
        if(detailedOwner>=0)return -1;
        for(int position=0;position<capacity;++position) {
            const auto& card=cards[size_t(position)];
            if(!displayed(position) || card.owner<0 || card.modelId<=0)continue;
            if(dragHandleBounds(position).contains(point))return position;
            if(studio && spectralforge::pedalStudio::printedTread(card.modelId) && studioFaceBounds(position).contains(point))
                return position; // Exposed chassis only. Controls receive their own events.
            if(studio && card.modelId==17) {
                const auto face=studioFaceBounds(position);
                const auto centre=face.getCentre().translated(0,-2);
                const auto distance=centre.getDistanceFrom(point)*198.f/float(face.getWidth());
                if(distance>=62 && distance<=92)return position;
            }
        }
        return -1;
    }
    using BoardKey=std::array<int,6+capacity*3>;
    spectralforge::ui::Changed<BoardKey> refreshKey;
    spectralforge::ui::Changed<int> compressorSourceKey;
    spectralforge::ui::Changed<int> reductionKey;
    std::array<int,capacity> meterKeys{};unsigned timerTicks{};
    static bool isCompressorModel(int model) noexcept {
        return juce::isPositiveAndBelow(model,spectralforge::pedalModelCount)
            && spectralforge::pedalMenuEntries[(size_t)model].kind==spectralforge::PedalMenuKind::compressor;
    }
    bool compressorDetailsShowing() const noexcept {return detailedOwner>=0 && isCompressorModel(detailedModel);}
    float displayedReduction() const noexcept {
        if(!compressorDetailsShowing())return processor.pedalReduction();
        return processor.pedalBoardState().enabled?processor.pedalCompressorReduction(detailedOwner):0.f;
    }
    // The gain reduction of the pedal at a board position, 0 dB while it is off.
    float pedalReductionAt(int position) const noexcept {
        const auto state=processor.pedalBoardState();
        return state.enabled?processor.pedalCompressorReduction(state.order[size_t(position)]):0.f;
    }
    void refreshReductionMeters() {
        using namespace spectralforge::pedalStudio;
        if(!studio || detailedOwner>=0 || !isShowing())return;
        for(int i=0;i<capacity;++i) {
            const int model=cards[size_t(i)].modelId;
            if(!drivePanels::hasReductionMeter(model))continue;
            const int key=drivePanels::reductionKey(model,pedalReductionAt(i));
            if(std::exchange(meterKeys[size_t(i)],key)!=key)
                repaint(project(studioSlotBounds(i),drivePanels::reductionArea(model),model).expanded(2));
        }
    }
    void paintReduction(juce::Graphics& g,int position) const {
        using namespace spectralforge::pedalStudio;
        const int model=cards[size_t(position)].modelId;
        if(!drivePanels::hasReductionMeter(model))return;
        const auto source=canvas(model),target=project(studioSlotBounds(position),source,model);
        const juce::Graphics::ScopedSaveState scope(g);
        g.addTransform(juce::AffineTransform::scale(float(target.getWidth())/float(source.getWidth()),float(target.getHeight())/float(source.getHeight()))
                           .translated(float(target.getX()),float(target.getY())));
        drivePanels::reduction(g,model,pedalReductionAt(position));
    }
    static void stylePowerButton(juce::TextButton& button,bool modelPresent,bool bypassed) {
        const bool active=modelPresent&&!bypassed;
        button.getProperties().set("pedalPower",true);
        button.setButtonText(active?"ON":"OFF");
        button.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff6e9c59));
        button.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff323837));
        button.setColour(juce::TextButton::textColourOffId,juce::Colour(0xff111b13));
        button.setColour(juce::TextButton::textColourOnId,juce::Colour(0xffd2d6ce));
        button.setTooltip(active?"Effect is ON. Click to bypass.":"Effect is OFF. Click to enable.");
    }
    std::unique_ptr<BA> bindPower(juce::TextButton& button,int owner,int model) {
        auto* parameter=processor.parameters().getParameter(spectralforge::pedalBypassID(owner,model));
        if(!parameter)return {};
        // ButtonAttachment sends a click notification when a parameter changes.
        // A non-notifying update keeps host recall separate from a user click.
        auto attachment=std::make_unique<BA>(*parameter,[&button](float value) {
            button.setToggleState(value>.5f,juce::dontSendNotification);
            stylePowerButton(button,true,value>.5f);
        });
        attachment->sendInitialUpdate();return attachment;
    }
    static int cardControl(int model,int index) {
        if(model==4 && index<7) {constexpr int map[]{6,0,1,2,3,4,5};return map[index];}
        if(index>=6)return model==45 && index==6?9:index;
        if(model==10) {constexpr int map[]{0,2,3,4,5,6};return map[index];}
        if(model==29) {constexpr int map[]{0,2,3,5,6,7};return map[index];}
        return index;
    }
    void browseReplacements(int position) {
        using namespace spectralforge::pedalStudio;
        auto& card=cards[size_t(position)];
        const auto state=processor.pedalBoardState();
        if(!card.replace.isShowing() || card.owner!=state.order[size_t(position)] || card.modelId!=atPosition(state,position))return;
        auto menu=replacementMenu(card.model,state,position);
        const juce::Component::SafePointer<PedalBoardPanel> safe(this);
        menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(card.replace).withDeletionCheck(*this)
                               .withMinimumWidth(220).withStandardItemHeight(24),
            [safe,position,owner=card.owner,original=card.modelId](int id){
                if(!safe || id<=1 || id>spectralforge::pedalModelCount || id==original+1)return;
                // Host recall can replace or reorder a pedal while its menu is open.
                const auto now=safe->processor.pedalBoardState();
                auto& target=safe->cards[size_t(position)];
                if(!target.replace.isShowing() || target.owner!=owner || target.modelId!=original ||
                   now.order[size_t(position)]!=owner || atPosition(now,position)!=original)return;
                target.model.selectMenuResult(id);
            });
    }
    void replaceModel(int position,int model) {
        using namespace spectralforge::pedalStudio;
        const auto state=processor.pedalBoardState();
        auto& card=cards[size_t(position)];
        if(card.owner!=state.order[size_t(position)] || !canReplace(state,position,model)) {
            card.model.resetSyncExplicit(atPosition(state,position)+1);
            notice.setText("Treadles use two cells. Free slot "+juce::String(across(position)+1)+" or choose an open column.",
                           juce::dontSendNotification);
        } else processor.setPedalModel(card.owner,model);
        refresh();
    }
    void duplicate(int owner) {
        const auto state=processor.pedalBoardState();
        const int target=spectralforge::pedalStudio::copyTarget(state,state.instances[size_t(owner)].model);
        if(target<0) {notice.setText("No room for this pedal. Treadles need an empty column.",juce::dontSendNotification);return;}
        if(processor.duplicatePedal(owner))followOwner(target,state);
        refresh();
    }
    void addControl(Control& c,juce::Component* container=nullptr) {
        auto& parent=container?*container:static_cast<juce::Component&>(*this);
        parent.addAndMakeVisible(c.label);parent.addAndMakeVisible(c.slider);parent.addAndMakeVisible(c.midi);
        c.label.setJustificationType(juce::Justification::centred);c.label.setFont(juce::FontOptions(11.f));
        c.label.setColour(juce::Label::textColourId,juce::Colour(0xffdce8d2));
        c.label.setColour(juce::Label::backgroundColourId,juce::Colour(0xff151c18).withAlpha(.94f));
        spectralforge::ui::configureRotaryKnob(c.slider);
        c.slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,20);
        c.slider.onUserEdit=[this]{processor.setPedalBoardEnabled(true);};c.slider.watchTextBox();
        c.slider.setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xffdce8d2));
        c.slider.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff151c18));
    }
    void bind(Control& c,int owner,int model,int index,bool showMidi) {
        c.attachment.reset();c.slider.textFromValueFunction=nullptr;c.slider.valueFromTextFunction=nullptr;
        const auto& m=spectralforge::pedalModel(model);const bool exists=index<m.controlCount;
        c.label.setVisible(exists);c.slider.setVisible(exists);c.midi.setVisible(exists&&showMidi);
        if(!exists)return;
        const auto& spec=m.controls[(size_t)index];
        c.label.setText(spec.label,juce::dontSendNotification);c.slider.setName(spec.label);
        c.label.setTooltip(spec.label);
        c.slider.setRange(spec.minimum,spec.maximum,spec.interval);
        const auto artwork=spectralforge::art::boardPedalStyle(model);
        if(!showMidi) {
            // Print labels on the pedal face. Keep the editable readouts in
            // dark wells so they stay legible on light and polished finishes.
            c.label.setColour(juce::Label::backgroundColourId,juce::Colours::transparentBlack);
            c.label.setColour(juce::Label::textColourId,spectralforge::pedalStudio::print(model));
            c.label.setFont(juce::FontOptions(11.f,juce::Font::bold));
            c.slider.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
            c.slider.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xf5101214));
            c.slider.setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xfff3e7ce));
        }
        c.slider.getProperties().set("knobStyle",artwork.knobStyle);
        c.slider.getProperties().set("brightFace",!showMidi && !spectralforge::pedalStudio::dark(model));
        c.slider.setEnabled(spec.connected);c.midi.setEnabled(spec.connected);
        c.slider.setTooltip(spec.connected ? spec.label : "This hardware function is unavailable in the plugin.");
        // SliderAttachment installs its own text functions. Apply panel units
        // after attachment so host normalization cannot overwrite the display.
        const auto id=spectralforge::pedalControlID(owner,model,index);c.slider.setComponentID(id);
        c.attachment=std::make_unique<SA>(processor.parameters(),id,c.slider);
        const auto names=juce::StringArray::fromTokens(spec.choices,"|",{});
        if(juce::String(spec.choices).isNotEmpty()) {
            c.slider.textFromValueFunction=[names](double value){return names[juce::jlimit(0,names.size()-1,juce::roundToInt(value))];};
            c.slider.valueFromTextFunction=[names](const juce::String& text){const int i=names.indexOf(text,true);return i>=0?double(i):text.getDoubleValue();};
        }
        else if(model==40 && index%3==0 && index<9) {
            // Para EQ frequency knobs: logarithmic across each band, shown in Hz.
            const int band=index/3;
            c.slider.textFromValueFunction=[band](double value){const float hz=spectralforge::PedalParaEQ::frequency(band,float(value));return hz>=1000.f?juce::String(hz/1000.f,2)+" kHz":juce::String(juce::roundToInt(hz))+" Hz";};
            c.slider.valueFromTextFunction=[band](const juce::String& text){
                const auto& range=spectralforge::PedalParaEQ::bands[size_t(band)];
                const double hz=text.getDoubleValue()*(text.containsIgnoreCase("k")?1000.:1.);
                return juce::jlimit(0.,1.,std::log(juce::jlimit(double(range.low),double(range.high),hz)/range.low)/std::log(double(range.high)/range.low));
            };
        }
        else if(model==41 && index==0) {
            c.slider.textFromValueFunction=[](double value){return juce::String(value,1)+":1";};
            c.slider.valueFromTextFunction=[](const juce::String& text){return text.getDoubleValue();};
        }
        else if(model==45 && index==7) {
            c.slider.textFromValueFunction=[](double value){const float hz=spectralforge::PedalDreadfulPeril::midHz(float(value));return hz>=1000.f?juce::String(hz/1000.f,2)+" kHz":juce::String(juce::roundToInt(hz))+" Hz";};
            c.slider.valueFromTextFunction=[](const juce::String& text){const double hz=juce::jlimit(200.,2500.,text.getDoubleValue()*(text.containsIgnoreCase("k")?1000.:1.));return std::log(hz/200.)/std::log(2500./200.);};
        }
        else if(model==40 || model==41 || model==42 || (model==43 && index==1) || (model==45 && index>=2 && index<=6) || model==46 || (model==47 && index==3) || (model==48 && (index==0 || index==7)) || ((model==49 || model==50) && index!=1 && index!=5)) {
            // Para EQ gains and boost, Multi Comp gain, sens and balance are in dB.
            c.slider.textFromValueFunction=[](double value){return (value>0?"+":"")+juce::String(value,1)+" dB";};
            c.slider.valueFromTextFunction=[](const juce::String& text){return text.getDoubleValue();};
        }
        else if(spec.minimum==0 && spec.maximum==1) {
            c.slider.textFromValueFunction=[](double value){return juce::String(value*10.,1);};
            c.slider.valueFromTextFunction=[](const juce::String& text){return text.getDoubleValue()/10.;};
        }
        c.slider.updateText();
        c.midi.onClick=[this,id]{processor.learnMidi(id);notice.setText("Move a MIDI controller to bind this instance/control.",juce::dontSendNotification);};
    }
    void showDetails(int owner) {
        if(owner<0 || owner>=spectralforge::pedalBoardCapacity)owner=-1;
        const auto state=processor.pedalBoardState();detailedOwner=owner;detailedModel=owner<0 ? -1 : state.instances[(size_t)owner].model;
        detailBypassAttachment.reset();
        if(owner>=0) {
            followOwner(owner,state);
            detailTitle.setText(spectralforge::pedalMenuName(detailedModel),juce::dontSendNotification);
            detailReference.setText(spectralforge::pedalDescription(detailedModel),juce::dontSendNotification);
            detailReference.setTooltip(detailReference.getText());
            for(int i=0;i<spectralforge::pedalMaxControls;++i)bind(details[(size_t)i],owner,detailedModel,i,true);
            detailBypassAttachment=bindPower(detailBypass,owner,detailedModel);
        }
        if(compressorDetailsShowing()) {
            // This selector controls observation only. Viewing a bypassed pedal
            // or an inactive board must never enable or rewrite the audio path.
            if(!compressorSpectrum) {
                compressorSpectrum=std::make_unique<spectralforge::DynamicsSpectrumPanel>(processor.dynamicsAnalysis(),processor.eqCaptureBoundary());
                compressorSpectrum->setComponentID("boardCompressorSpectrum");
                compressorSpectrum->setStage(spectralforge::DynamicsStage::preCompressor);
                addChildComponent(*compressorSpectrum);
            }
            compressorSpectrum->setPreOwner(owner);
            compressorSpectrum->sourceChanged();
        }
        if(compressorSpectrum)compressorSpectrum->setVisible(compressorDetailsShowing());
        detailViewport.setViewPosition(0,0);
        refresh();resized();repaint();
    }
    // Pedal meters run at 30 Hz, the rest of the board at 10 Hz.
    void timerCallback() override {
        refreshReductionMeters();
        if(++timerTicks%3!=0)return;
        refresh(false);
        if(studio && isShowing() && detailedOwner<0)
            for(int i=0;i<capacity;++i)
                for(auto& control:cards[size_t(i)].controls)if(control.slider.isVisible())control.slider.updateReadout();
    }
    void refresh(bool force=true) {
        if(!spectralforge::ui::visible(*this)){refreshKey.dirty=true;return;}
        if(reductionKey.update(spectralforge::ui::tenth(displayedReduction())))repaint(grArea());
        const auto state=processor.pedalBoardState();
        const bool matrix=processor.parameters().getRawParameterValue("mode")->load()==2;
        if(compressorDetailsShowing() && compressorSpectrum && compressorSourceKey.update(state.enabled?1:0))
            compressorSpectrum->sourceChanged();
        BoardKey key{{matrix?1:0,detailedOwner,detailedModel}};
        key[key.size()-3]=state.parallel?1:0;key[key.size()-2]=state.lowTap;key.back()=state.enabled?1:0;
        for(size_t i=0;i<cards.size();++i){key[3+i*3]=state.order[i];key[4+i*3]=state.instances[i].model;key[5+i*3]=state.instances[i].bypass?1:0;}
        if(!refreshKey.update(key) && !force)return;
        syncing=true;
        if(detailedOwner>=0 && state.instances[(size_t)detailedOwner].model!=detailedModel) {syncing=false;showDetails(-1);return;}
        bool layoutChanged=studio;
        const bool legacyPair=spectralforge::pedalStudio::conflicts(state)>0;
        if(!tap.isMouseButtonDown())tap.setValue(state.lowTap,juce::dontSendNotification);
        const bool overview=detailedOwner<0;
        if(parallelMode!=state.parallel) {
            parallelMode=state.parallel;
            notice.setText(parallelMode?"Drag between rows to swap pedals. An empty row passes the dry input.":"Drag a pedal to reorder positions 1 to 10.",juce::dontSendNotification);
        }
        serial.setVisible(overview);parallel.setVisible(overview);
        firstPage.setVisible(overview && !studio);secondPage.setVisible(overview && !studio);
        serial.setToggleState(!state.parallel,juce::dontSendNotification);
        parallel.setToggleState(state.parallel,juce::dontSendNotification);
        blend.setVisible(overview && state.parallel);
        balance.setVisible(overview && state.parallel);
        firstPage.setButtonText(state.parallel?"A":"1 - 5");
        secondPage.setButtonText(state.parallel?"B":"6 - 10");
        firstPage.setToggleState(pageStart==0,juce::dontSendNotification);
        secondPage.setToggleState(pageStart==pageSize,juce::dontSendNotification);
        tap.setEnabled(matrix);
        tapLabel.setText(matrix?(state.parallel && state.lowTap==capacity?"LOW / MIX":state.parallel && state.lowTap>0?
            (state.lowTap<=pageSize?"LOW / A":"LOW / B"):"LOW TAP"):"LOW / Matrix",juce::dontSendNotification);
        tap.setTooltip(state.parallel?"Matrix LOW source: 0 = dry, 1-5 = path A, 6-9 = path B, 10 = merged output.":"Matrix LOW source: 0 = dry, 1-10 = after the selected position.");
        for(int position=0;position<capacity;++position) {
            auto& card=cards[(size_t)position];const int owner=state.order[(size_t)position],model=state.instances[(size_t)owner].model;
            if(card.owner!=owner || card.modelId!=model) {
                layoutChanged=true;
                const bool ownerChanged=card.owner!=owner;
                card.owner=owner;card.modelId=model;
                card.reference.setText(spectralforge::pedalDescription(model),juce::dontSendNotification);
                card.reference.setTooltip(card.reference.getText());
                if(ownerChanged)card.model.resetSyncExplicit(model+1);else card.model.syncSelectedId(model+1);
                card.attachment.reset();
                if(model)card.attachment=bindPower(card.bypass,owner,model);
                card.bypass.modelId=model;
                for(int c=0;c<spectralforge::pedalMaxControls;++c)
                    bind(card.controls[size_t(c)],owner,model,c<spectralforge::pedalStudio::frontControls(model)?
                         cardControl(model,c):spectralforge::pedalMaxControls,false);
                card.model.setTooltip(model==39?"Spectral octaver: about 43-46 ms processing delay. Dense low chords can lose fundamentals.":model==38?"Monophonic octave divider. Use single notes; chord tracking is not supported.":model==51?"Treadle pitch shifter. The shifted signal lags by up to one window: 25-50 ms (Classic) or 60-85 ms (Chords), longer on low notes.":"Choose a pedal by type. Each slot keeps its own settings.");
            }
            card.title.setText(juce::String(state.parallel?(position<pageSize?"PATH A  /  ":"PATH B  /  "):"SLOT ")+juce::String(position+1)+"  /  "+(model?juce::String(spectralforge::pedalModel(model).controlCount)+" CONTROLS":"ADD A PEDAL"),juce::dontSendNotification);
            const bool reserved=spectralforge::pedalStudio::covered(state,position);
            auto& jump=jumps[size_t(position)];
            jump.setVisible(overview && !studio);
            jump.setEnabled(!reserved);
            jump.setToggleState(displayed(position),juce::dontSendNotification);
            const auto description="Slot "+juce::String(position+1)+" / "+(model?spectralforge::pedalMenuName(model):juce::String("Empty"));
            card.replace.setName("Replace pedal / "+description);
            card.replace.setTooltip("Replace "+juce::String(spectralforge::pedalMenuName(model))+" in slot "+juce::String(position+1)+". Esc cancels.");
            jump.setName(description);jump.setTooltip(description+" - click to reveal or drop a pedal here.");
            jump.occupied=model!=0;jump.bypassed=state.instances[size_t(owner)].bypass;
            jump.pathB=state.parallel && position>=pageSize;
            const auto name=model?juce::String::fromUTF8(spectralforge::pedalModel(model).name):juce::String("+");
            jump.setButtonText(juce::String(position+1)+"  "+(name.length()>13?name.substring(0,12)+juce::String::fromUTF8("…"):name));
            if(reserved) {
                jump.setButtonText(juce::String(position+1)+"   LINK");
                jump.setTooltip("Space used by the treadle in slot "+juce::String(spectralforge::pedalStudio::across(position)+1));
                jump.setName(jump.getTooltip());
            }
            jump.repaint();
            const bool visible=overview && displayed(position) && !reserved;
            for(juce::Component* c:std::initializer_list<juce::Component*>{&card.title,&card.model,&card.bypass,&card.left,&card.right,&card.copy,&card.remove,&card.detail})c->setVisible(visible);
            card.title.setVisible(visible && !studio);
            card.replace.setVisible(visible && studio && model!=0);
            card.reference.setVisible(visible && model!=0);
            if(studio)card.bypass.setVisible(visible && model!=0);
            if(studio && !model)for(auto* button:{&card.left,&card.right,&card.copy,&card.detail,&card.remove})button->setVisible(false);
            card.model.setEnabled(!reserved);
            card.left.setEnabled(canMove(position,false));card.right.setEnabled(canMove(position,true));
            card.copy.setEnabled(spectralforge::pedalStudio::copyTarget(state,model)>=0);
            card.detail.setEnabled(model!=0);
            // Compressor pedals keep their knobs on the card; DETAIL adds the spectrum.
            card.detail.setButtonText(spectralforge::pedalModel(model).controlCount>6?"ALL CONTROLS":"DETAIL / MIDI");
            card.spectrumEdit.setVisible(false);
            card.remove.setEnabled(model!=0);card.bypass.setEnabled(model!=0);
            stylePowerButton(card.bypass,model!=0,state.instances[(size_t)owner].bypass);
            const auto front=studio?spectralforge::pedalStudio::frontControls(model):6;
            for(int c=0;c<spectralforge::pedalMaxControls;++c) {
                const int index=cardControl(model,c);
                const bool show=visible && c<front && index<spectralforge::pedalModel(model).controlCount;
                card.controls[(size_t)c].label.setVisible(show);card.controls[(size_t)c].slider.setVisible(show);
                if(show)card.controls[(size_t)c].slider.setEnabled(spectralforge::pedalModel(model).controls[(size_t)index].connected);
            }
        }
        close.setVisible(detailedOwner>=0);detailTitle.setVisible(detailedOwner>=0);detailReference.setVisible(detailedOwner>=0);
        detailBypass.setVisible(detailedOwner>=0);
        detailViewport.setVisible(detailedOwner>=0);
        if(compressorSpectrum)compressorSpectrum->setVisible(compressorDetailsShowing());
        compressorStatus.setVisible(compressorDetailsShowing());
        if(compressorDetailsShowing())compressorStatus.setText(!state.enabled?"PRE BOARD INACTIVE / stored compressor controls":
            state.instances[(size_t)detailedOwner].bypass?"COMPRESSOR BYPASSED / measured input and output":"PRE COMPRESSOR / measured input and output",juce::dontSendNotification);
        if(detailedOwner>=0)stylePowerButton(detailBypass,true,state.instances[(size_t)detailedOwner].bypass);
        for(int c=0;c<spectralforge::pedalMaxControls;++c) {
            const bool show=detailedOwner>=0&&c<spectralforge::pedalModel(juce::jmax(0,detailedModel)).controlCount;
            details[(size_t)c].label.setVisible(show);details[(size_t)c].slider.setVisible(show);details[(size_t)c].midi.setVisible(show);
            if(show) {const bool enabled=spectralforge::pedalModel(detailedModel).controls[(size_t)c].connected;details[(size_t)c].slider.setEnabled(enabled);details[(size_t)c].midi.setEnabled(enabled);}
        }
        tap.setEnabled(matrix);undo.setEnabled(true);redo.setEnabled(true);
        if(legacyPair!=compactPairs) {
            compactPairs=legacyPair;
            notice.setText(legacyPair?"Compact treadle view. Free the opposite slot to expand the rocker.":
                "Drag the chassis to move it, or sweep the treadle vertically.",juce::dontSendNotification);
        }
        syncing=false;if(layoutChanged)resized();repaint();
    }
public:
    bool isStudio() const noexcept {return studio;}
    void setStudio(bool next) {
        if(studio==next)return;
        studio=next;dragging=false;dragSource=dragOwner=dropPosition=-1;
        if(!studioArt)studioArt.emplace();
        for(auto& card:cards) {
            card.model.setLookAndFeel(next?&studioNames:nullptr);
            card.bypass.studio=studio;
            for(auto& c:card.controls) {
                c.slider.studio=studio;
                c.label.setInterceptsMouseClicks(!studio,false);
                c.slider.updateReadout();
            }
        }
        refresh();resized();repaint();
    }
    // Viewing an existing owner must not activate the board or change its bank.
    void navigateOwner(int owner) {
        if(juce::isPositiveAndBelow(owner,capacity)) {
            const auto state=processor.pedalBoardState();
            followOwner(owner,state);
            if(state.instances[size_t(owner)].model){showDetails(owner);return;}
        }
        showDetails(-1);
    }
    bool openCompressorDetails(int owner=-1) {
        const auto state=processor.pedalBoardState();
        if(owner>=0) {
            if(owner>=spectralforge::pedalBoardCapacity || !isCompressorModel(state.instances[(size_t)owner].model))return false;
            showDetails(owner);return true;
        }
        if(compressorDetailsShowing() && isCompressorModel(state.instances[(size_t)detailedOwner].model)) {
            showDetails(detailedOwner);return true;
        }
        for(const int candidate:state.order)if(juce::isPositiveAndBelow(candidate,spectralforge::pedalBoardCapacity)
            && isCompressorModel(state.instances[(size_t)candidate].model)) {showDetails(candidate);return true;}
        return false;
    }
    explicit PedalBoardPanel(ChimeraProcessor& p):processor(p) {
        setComponentID("universalPedalBoard");
        addChildComponent(compressorStatus);compressorStatus.setComponentID("boardCompressorStatus");
        compressorStatus.setFont(juce::FontOptions(10.5f));compressorStatus.setJustificationType(juce::Justification::centredRight);
        compressorStatus.setColour(juce::Label::textColourId,juce::Colour(0xffc4b28e));
        serial.setComponentID("boardSerial");parallel.setComponentID("boardParallel");
        addChildComponent(serial);addChildComponent(parallel);
        serial.setTooltip("Feed slots 1 through 10 into the rig in order. In Studio each row runs from right to left, like a pedalboard.");
        parallel.setTooltip("Split the input into two independent chains, A (1-5) and B (6-10), then blend before the rigs.");
        serial.onClick=[this]{processor.setPedalParallel(false);refresh();};
        parallel.onClick=[this]{processor.setPedalParallel(true);refresh();};
        addChildComponent(blend);addChildComponent(balance);
        blend.setComponentID("boardBlend");blend.setName("PRE parallel blend, path B");
        blend.setSliderStyle(juce::Slider::LinearHorizontal);blend.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        blend.setTooltip("Left = A only. Right = B only. Double-click for an equal blend.");
        blend.onUserEdit=[this]{processor.setPedalBoardEnabled(true);};
        blendAttachment=std::make_unique<SA>(processor.parameters(),"boardBlend",blend);
        blend.setDoubleClickReturnValue(true,.5);blend.onValueChange=[this]{displayBlend();};
        balance.setJustificationType(juce::Justification::centred);
        balance.setColour(juce::Label::textColourId,juce::Colour(0xfff1dec0));
        balance.setFont(juce::FontOptions(12.f,juce::Font::bold));displayBlend();
        tapLabel.setFont(juce::FontOptions(11.f));
        firstPage.setComponentID("boardPage1");secondPage.setComponentID("boardPage2");
        for(auto* button:{&firstPage,&secondPage}) {
            addChildComponent(*button);
            button->setTooltip("Show these five positions. Changing the view does not affect the signal.");
            button->onClick=[this,button]{pageStart=button==&firstPage?0:pageSize;refresh();};
        }
        for(int position=0;position<capacity;++position) {
            auto& jump=jumps[size_t(position)];addChildComponent(jump);
            jump.setComponentID("boardJump"+juce::String(position));
            jump.setButtonText(juce::String(position+1));
            jump.onClick=[this,position]{
                pageStart=(position/pageSize)*pageSize;refresh();
                auto& selector=cards[size_t(position)].model;
                if(selector.isShowing())selector.grabKeyboardFocus();
            };
            auto& card=cards[(size_t)position];
            for(juce::Component* c:std::initializer_list<juce::Component*>{&card.title,&card.reference,&card.model,&card.bypass,&card.left,&card.right,&card.copy,&card.remove,&card.detail,&card.spectrumEdit})addAndMakeVisible(c);
            card.model.setComponentID("boardModelAt"+juce::String(position));
            addChildComponent(card.replace);
            card.replace.setComponentID("boardReplaceAt"+juce::String(position));
            card.replace.onClick=[this,position]{browseReplacements(position);};
            card.reference.setComponentID("boardReferenceAt"+juce::String(position));
            card.title.setFont(juce::FontOptions(11.f));
            // The title strip is the card's drag handle; the label lets the
            // panel receive the pointer there.
            card.title.setInterceptsMouseClicks(false,false);
            card.reference.setFont(juce::FontOptions(11.f));
            card.reference.setMinimumHorizontalScale(1.f);
            card.reference.setColour(juce::Label::textColourId,juce::Colour(0xffaeb8ab));
            card.detail.setComponentID("boardDetailAt"+juce::String(position));
            card.spectrumEdit.setComponentID("boardCompressorSpectrumAt"+juce::String(position));
            card.spectrumEdit.setTooltip("Open this compressor's live input/output spectrum and all attached controls.");
            card.copy.setComponentID("boardCopyAt"+juce::String(position));
            card.remove.setComponentID("boardRemoveAt"+juce::String(position));
            card.bypass.setComponentID("boardBypassAt"+juce::String(position));
            card.left.setComponentID("boardLeftAt"+juce::String(position));
            card.right.setComponentID("boardRightAt"+juce::String(position));
            card.model.onChange=[this,position]{auto& c=cards[(size_t)position];c.model.acceptSelection();if(!syncing&&c.owner>=0)replaceModel(position,c.model.getSelectedId()-1);};
            card.left.onClick=[this,position]{move(cards[size_t(position)].owner,step(false));};
            card.right.onClick=[this,position]{move(cards[size_t(position)].owner,step(true));};
            card.copy.onClick=[this,position]{duplicate(cards[(size_t)position].owner);};
            card.remove.onClick=[this,position]{processor.setPedalModel(cards[(size_t)position].owner,0);refresh();};
            card.detail.onClick=[this,position]{showDetails(cards[(size_t)position].owner);};
            card.spectrumEdit.onClick=[this,position]{openCompressorDetails(cards[(size_t)position].owner);};
            card.bypass.setClickingTogglesState(true);
            card.bypass.onClick=[this,position]{
                auto& c=cards[(size_t)position];
                if(c.attachment)c.attachment->setValueAsCompleteGesture(c.bypass.getToggleState()?1.f:0.f);
                processor.setPedalBoardEnabled(true);refresh();
            };
            for(auto& c:card.controls)addControl(c);
            // The LEDs belong to the fixed plate, outside the selector knob.
            card.controls[1].slider.onValueChange=[this,position]{
                if(studio && cards[size_t(position)].modelId==51)repaint(studioFaceBounds(position));
            };
        }
        detailViewport.setComponentID("boardDetailViewport");detailContent.setComponentID("boardDetailControls");
        addChildComponent(detailViewport);detailViewport.setViewedComponent(&detailContent,false);
        detailViewport.setScrollBarsShown(true,false);detailViewport.setScrollBarThickness(9);
        for(auto& c:details)addControl(c,&detailContent);
        for(juce::Component* c:std::initializer_list<juce::Component*>{&close,&undo,&redo,&notice,&detailTitle,&detailReference,&detailBypass,&tapLabel,&tap})addAndMakeVisible(c);
        close.setComponentID("boardDetailClose");detailTitle.setComponentID("boardDetailTitle");detailReference.setComponentID("boardDetailReference");
        detailBypass.setComponentID("boardDetailBypass");detailBypass.setClickingTogglesState(true);
        detailBypass.onClick=[this]{
            if(detailBypassAttachment)detailBypassAttachment->setValueAsCompleteGesture(detailBypass.getToggleState()?1.f:0.f);
            processor.setPedalBoardEnabled(true);refresh();
        };
        undo.setComponentID("boardUndo");redo.setComponentID("boardRedo");tap.setComponentID("boardLowTapControl");notice.setComponentID("boardNotice");
        detailTitle.setFont(juce::FontOptions(19.f,juce::Font::bold));detailReference.setFont(juce::FontOptions(11.f));
        detailReference.setColour(juce::Label::textColourId,juce::Colour(0xffaeb8ab));
        close.onClick=[this]{showDetails(-1);};undo.onClick=[this]{processor.undoPedalEdit();refresh();};redo.onClick=[this]{processor.undoPedalEdit(true);refresh();};
        tap.setRange(0,capacity,1);tap.setSliderStyle(juce::Slider::LinearHorizontal);tap.setTextBoxStyle(juce::Slider::TextBoxRight,false,28,22);
        // The two stored fields form one undoable edit. A page change or
        // session recall only reads the combined position, including 6-10.
        tap.setChangeNotificationOnlyOnRelease(true);
        tap.onValueChange=[this]{if(!syncing)processor.setPedalLowTap(juce::roundToInt(tap.getValue()));};
        notice.setFont(juce::FontOptions(11.f));notice.setText("Drag a pedal to move it. Click its name to choose a model. Double-click a knob for precise entry.",juce::dontSendNotification);
        startTimerHz(30);refresh();
    }
    ~PedalBoardPanel() override {stopTimer();for(auto& c:cards)c.model.setLookAndFeel(nullptr);}
    juce::Rectangle<int> studioSlotBounds(int position) const noexcept {
        return juce::isPositiveAndBelow(position,capacity)?slots[size_t(position)]:juce::Rectangle<int>{};
    }
    juce::Rectangle<int> studioFaceBounds(int position) const {
        using namespace spectralforge::pedalStudio;
        if(!juce::isPositiveAndBelow(position,capacity))return {};
        const int model=cards[size_t(position)].modelId;
        const auto slot=studioSlotBounds(position);
        return model>0?project(slot,layout(model,compactRocker(slot,model)).body,model):slot;
    }
    // The Studio print and the Mixer title are grips. A parallel cross-row
    // gesture swaps just the endpoints. All other moves use insertion.
    juce::Rectangle<int> dragHandleBounds(int position) const {
        if(!juce::isPositiveAndBelow(position,capacity))return {};
        if(studio) {
            using namespace spectralforge::pedalStudio;
            const int model=cards[size_t(position)].modelId;
            const auto slot=studioSlotBounds(position);
            return project(slot,layout(model,compactRocker(slot,model)).art,model);
        }
        return {(position-pageStart)*230,46,220,22};
    }
    bool isDraggingPedal() const noexcept {return dragging;}
    int pedalDropPosition() const noexcept {return dragging?dropPosition:-1;}
    int pitchChoice(int position,juce::Point<int> p) const {
        if(position<0 || !studio || cards[size_t(position)].modelId!=51)return -1;
        return spectralforge::pedalStudio::redArc::settingAt(studioFaceBounds(position),p);
    }
    void mouseMove(const juce::MouseEvent& e) override {
        const int position=handleAt(e.getPosition());
        setMouseCursor(pitchChoice(position,e.getPosition())>=0?juce::MouseCursor::PointingHandCursor:
                       position>=0?juce::MouseCursor::DraggingHandCursor:juce::MouseCursor::NormalCursor);
    }
    void mouseExit(const juce::MouseEvent&) override {if(!dragging)setMouseCursor(juce::MouseCursor::NormalCursor);}
    void mouseDown(const juce::MouseEvent& e) override {
        dragging=false;dragSource=handleAt(e.getPosition());
        if(const int choice=pitchChoice(dragSource,e.getPosition());choice>=0) {
            auto& selector=cards[size_t(dragSource)].controls[1].slider;
            dragSource=dragOwner=dropPosition=-1;
            if(e.mods.isLeftButtonDown() && selector.isEnabled()) {
                processor.setPedalBoardEnabled(true);
                juce::Slider::ScopedDragNotification gesture(selector);
                selector.setValue(choice,juce::sendNotificationSync);
            }
            return;
        }
        dragOwner=dragSource>=0?cards[(size_t)dragSource].owner:-1;dropPosition=dragSource;
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        if(dragSource<0)return;
        if(!dragging && e.getDistanceFromDragStart()<6)return;
        dragging=true;dragPoint=e.getPosition();
        dropPosition=dragSource;
        if(studio) {
            for(int i=0;i<capacity;++i)
                if(!studioSlotBounds(i).isEmpty() && studioSlotBounds(i).expanded(4,3).contains(dragPoint))dropPosition=i;
        } else {
            if(e.y>=46)dropPosition=pageStart+juce::jlimit(0,pageSize-1,e.x/230);
            for(int i=0;i<capacity;++i)if(jumps[size_t(i)].getBounds().expanded(1).contains(dragPoint))dropPosition=i;
        }
        const bool swap=parallelMode && dropPosition/pageSize!=dragSource/pageSize;
        notice.setText(dropPosition==dragSource?"Release to keep the pedal in place.":juce::String(swap?"Swap with slot ":"Move to slot ")+juce::String(dropPosition+1)+".",juce::dontSendNotification);
        repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override {
        const bool drop=dragging && getLocalBounds().contains(e.getPosition()) && dropPosition!=dragSource && dragOwner>=0;
        if(dragging && !drop)notice.setText("Move cancelled.",juce::dontSendNotification);
        if(drop) {
            transfer(dragOwner,dropPosition);
        }
        dragging=false;dragSource=dragOwner=-1;refresh();repaint();
    }
    void visibilityChanged() override {if(isVisible())refresh();}
    void paint(juce::Graphics& g) override {
        if(!studioArt)studioArt.emplace();
        if(studio){paintStudio(g);return;}
        g.fillAll(juce::Colour(0xff0d0f11));
        if(detailedOwner<0) {
            for(int rail:{105,233,330}) {
                g.setGradientFill({juce::Colour(0xff343537),0.f,float(rail),juce::Colour(0xff131415),0.f,float(rail+35),false});
                g.fillRect(0,rail,getWidth(),35);
            }
        }
        if(detailedOwner<0)for(int i=pageStart;i<pageStart+pageSize;++i) {
            const auto& card=cards[(size_t)i];const int x=(i-pageStart)*230;
            if(card.modelId>0)(**studioArt).drawMixer(g,x,card.modelId);
            else {
                g.setColour(juce::Colour(0xff252a27));g.fillRoundedRectangle(float(x),46,220,352,9);
                g.setColour(juce::Colour(0xf4111214));g.fillRoundedRectangle(float(x+6),50,208,67,5);
            }
            if(!card.model.isEnabled()) {
                const int slot=spectralforge::pedalStudio::across(i);
                g.setColour(juce::Colour(0xffe6bb7b));g.setFont(juce::FontOptions(16.f,juce::Font::bold));
                g.drawText(spectralforge::pedalMenuName(cards[size_t(slot)].modelId),x+8,175,204,30,juce::Justification::centred);
                g.setFont(juce::FontOptions(12.f));g.setColour(juce::Colour(0xffc6d7bc));
                g.drawText("Treadle in slot "+juce::String(slot+1),x+8,205,204,24,juce::Justification::centred);
            } else if(card.modelId==0) {g.setColour(juce::Colour(0xff8ea38f));g.setFont(juce::FontOptions(36.f));g.drawText("+",x+30,143,160,62,juce::Justification::centred);g.setFont(juce::FontOptions(12.f));g.drawText("Choose any pedal above",x+12,211,196,22,juce::Justification::centred);}
        }
        if(detailedOwner<0)for(int i=pageStart;i<pageStart+pageSize;++i)if(cards[(size_t)i].modelId>0) {
            // Grip dots at the right of the title strip mark the drag handle.
            g.setColour(juce::Colour(0xff8ea38f).withAlpha(.8f));
            for(int r=0;r<3;++r)for(int c=0;c<2;++c)g.fillEllipse(float((i-pageStart)*230+200+c*5),float(53+r*5),2.5f,2.5f);
        }
        g.setColour(juce::Colour(0xffc6d7bc));g.setFont(juce::FontOptions(11.f));
        g.drawText("GR "+juce::String(displayedReduction(),1)+" dB",grArea(),juce::Justification::centredRight);
        if(detailedOwner<0 && !parallelMode) {
            g.setColour(juce::Colour(0xffd8c5a0));
            g.drawText("1 - 5   >   6 - 10   >   RIG",955,3,184,37,juce::Justification::centred);
        }
        const auto state=processor.pedalBoardState();int poly=0;for(const auto& instance:state.instances)if(instance.model==39)++poly;
        if(poly>0 && detailedOwner<0) {const double sampleRate=processor.getSampleRate()>0?processor.getSampleRate():48000;g.setColour(juce::Colour(0xffe6bb7b));g.drawText("PRE DELAY "+juce::String(1000.0*processor.pedalBoardLatencySamples()/sampleRate,1)+" ms / spectral octave",715,398,320,17,juce::Justification::centredRight);}
    }
    // Drag feedback above the cards' controls.
    void paintOverChildren(juce::Graphics& g) override {
        if(dragging && detailedOwner<0) {
            const int from=dragSource,to=dropPosition;
            g.setColour(juce::Colours::black.withAlpha(.45f));
            if(studio)g.fillRoundedRectangle(studioFaceBounds(from).toFloat(),14);
            else g.fillRoundedRectangle(float((from-pageStart)*230),46,220,352,9);
            if(!studio && to!=from && juce::isPositiveAndBelow(to,capacity)) {
                g.setColour(juce::Colour(0xfff5d89e));
                g.drawRoundedRectangle(jumps[size_t(to)].getBounds().toFloat(),3.f,2.f);
            }
            if(to!=from && displayed(to)) {
                // The drop marker sits on the side of the target slot the pedal
                // will take: before it when moving left, after it when moving right.
                const float x=juce::jlimit(0.f,float(getWidth()-4),to<from?float((to-pageStart)*230)-5.f:float((to-pageStart)*230+220)+1.f);
                g.setColour(juce::Colour(0xffe6bb7b)); if(studio)g.drawRoundedRectangle(studioFaceBounds(to).toFloat().expanded(2),14,3);
                else g.fillRoundedRectangle(x,46,4,352,2);
            }
            const auto name=juce::String(spectralforge::pedalModel(juce::jmax(0,cards[(size_t)from].modelId)).name);
            const juce::Rectangle<float> tag(float(juce::jlimit(0,1140-160,dragPoint.x-80)),float(juce::jlimit(46,studio?615:370,dragPoint.y-12)),160,24);
            g.setColour(juce::Colour(0xff2b312d).withAlpha(.95f));g.fillRoundedRectangle(tag,5);
            g.setColour(juce::Colour(0xffe6bb7b));g.drawRoundedRectangle(tag,5,1);
            g.setFont(juce::FontOptions(12.f));g.drawText(name,tag,juce::Justification::centred);
        }
    }
    void resized() override {
        undo.setBounds(0,7,52,27);redo.setBounds(55,7,52,27);
        serial.setBounds(116,7,65,27);parallel.setBounds(183,7,84,27);
        tapLabel.setBounds(271,8,80,25);tap.setBounds(349,7,103,27);notice.setBounds(0,398,710,17);
        firstPage.setBounds(461,0,50,20);secondPage.setBounds(461,22,50,20);
        for(int i=0;i<capacity;++i)jumps[size_t(i)].setBounds(514+(i%pageSize)*88,(i/pageSize)*22,86,20);
        balance.setBounds(959,0,179,18);blend.setBounds(959,17,179,25);
        close.setBounds(937,5,203,27);detailBypass.setBounds(741,5,87,27);detailTitle.setBounds(14,44,1090,24);detailReference.setBounds(14,68,1090,18);
        const bool compressor=compressorDetailsShowing();
        if(compressor)notice.setBounds(0,398,620,17);
        compressorStatus.setBounds(632,398,508,17);
        if(compressor) {
            detailTitle.setBounds(14,41,520,24);detailReference.setBounds(544,43,570,20);
            if(compressorSpectrum)compressorSpectrum->setBounds(8,72,1124,236);
            detailViewport.setBounds(8,314,1124,82);
        }else detailViewport.setBounds(0,87,1140,309);
        if(studio) {
            std::array<int,capacity> models{};
            for(size_t i=0;i<models.size();++i)models[i]=cards[i].modelId;
            slots=spectralforge::pedalStudio::arrange(models);
        }
        for(int position=0;position<capacity;++position) {
            auto& c=cards[(size_t)position];const int x=(position%pageSize)*230;
            if(studio){layoutPedal(c,position);continue;}
            c.copy.setButtonText("COPY");
            c.reference.setText(spectralforge::pedalDescription(juce::jmax(0,c.modelId)),juce::dontSendNotification);
            const int indent=c.modelId>0?60:0;
            c.title.setBounds(x+9+indent,51,186-indent,16);c.model.setBounds(x+9+indent,68,202-indent,29);
            c.reference.setFont(juce::FontOptions(11.f));c.reference.setMinimumHorizontalScale(1.f);
            c.reference.setJustificationType(juce::Justification::centredLeft);
            c.reference.setBounds(x+9,98,202,18);
            for(int k=0;k<6;++k) {
                const int count=spectralforge::pedalModel(juce::jmax(0,c.modelId)).controlCount;
                const bool compact=count>3;
                // Five controls keep the lower centre empty: 3 above, 2 at the
                // outer columns below. Four controls retain their 2 x 2 grid.
                const int column=count==5&&k==4?2:k%3;
                const int left=count==4?x+26+(k%2)*90:compact?x+15+column*64:x+(count==1 || k==2?71:26+k*90);
                const int top=count==4?121+(k/2)*96:compact?121+(k/3)*96:count<3?145:k==2?215:119;
                const int width=count==4?78:compact?62:78,height=compact?74:76;
                auto& control=c.controls[size_t(k)];
                if(control.slider.getSliderStyle()!=juce::Slider::RotaryHorizontalVerticalDrag)
                    spectralforge::ui::configureRotaryKnob(control.slider);
                control.slider.setPopupDisplayEnabled(false,false,nullptr);
                control.label.setBorderSize(juce::BorderSize<int>(1,4,1,4));
                control.label.setMinimumHorizontalScale(.7f);
                control.label.setText(control.slider.getName(),juce::dontSendNotification);
                control.label.setFont(juce::FontOptions(11.f,juce::Font::bold));
                control.label.setColour(juce::Label::backgroundColourId,juce::Colours::transparentBlack);
                control.label.setColour(juce::Label::textColourId,spectralforge::pedalStudio::print(c.modelId));
                c.controls[(size_t)k].label.setBounds(left,top,width,18);c.controls[(size_t)k].slider.setBounds(left,top+18,width,height);
                c.controls[(size_t)k].slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,compact?59:69,18);
                c.controls[(size_t)k].slider.watchTextBox();
            }
            c.left.setBounds(x+9,320,31,25);c.right.setBounds(x+44,320,31,25);c.copy.setBounds(x+80,320,62,25);c.remove.setBounds(x+147,320,64,25);
            c.detail.setBounds(x+9,354,107,31);c.bypass.setBounds(x+122,354,89,31);
            c.spectrumEdit.setBounds(x+15,182,190,58);
        }
        if(studio)layoutStudio();
        const int count=detailedModel>=0?spectralforge::pedalModel(detailedModel).controlCount:0;
        const int columns=juce::jlimit(1,6,count),available=juce::jmax(1,detailViewport.getWidth()-11),cell=available/columns;
        detailContent.setSize(compressor?available:1140,compressor?juce::jmax(detailViewport.getHeight(),((count+columns-1)/columns)*80):309);
        for(int k=0;k<spectralforge::pedalMaxControls;++k) {
            const bool four=count==4,five=count==5;
            const int column=five&&k==4?2:k%3;
            auto& c=details[(size_t)k];
            if(compressor) {
                const int x=(k%columns)*cell,y=(k/columns)*80;
                c.label.setBounds(x+4,y,cell-8,17);
                c.slider.setBounds(x+juce::jmax(0,(cell-170)/2),y+17,105,60);
                c.slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,96,18);c.slider.watchTextBox();
                c.midi.setBounds(x+cell-63,y+34,57,24);continue;
            }
            c.slider.setTextBoxStyle(juce::Slider::TextBoxBelow,false,78,20);c.slider.watchTextBox();
            const int x=four?248+(k%2)*370:five?160+column*282:16+(k%4)*282;
            const int y=four?7+(k/2)*139:five?7+(k/3)*139:(k/4)*103;
            c.label.setBounds(x,y,190,19);c.slider.setBounds(x+34,y+20,123,79);c.midi.setBounds(x+194,y+42,61,25);
        }
    }
private:
    void layoutPedal(Card& card,int position) {
        using namespace spectralforge::pedalStudio;
        const int model=juce::jmax(0,card.modelId);
        const auto slot=studioSlotBounds(position);
        const auto drawing=layout(model,compactRocker(slot,model));
        if(slot.isEmpty()){card.model.setBounds({});return;}
        const auto map=[&](Bounds local){return project(slot,local,model);};
        card.model.setBounds(model?map(drawing.name):slot.withSizeKeepingCentre(juce::jmin(180,slot.getWidth()),65));
        card.bypass.setBounds(map(drawing.foot));
        if(!model)return;
        for(int k=0;k<frontControls(model);++k) {
            auto& c=card.controls[size_t(k)];
            auto& slider=c.slider;
            const auto part=drawing.controls[size_t(k)];
            const auto r=map(part.area);
            const bool strip=part.kind==ControlType::slide;
            const bool printed=printedTread(model) && part.kind==ControlType::tread;
            const bool custom=printed || model==51;
            slider.treadPrint=printed?(**studioArt).rockerPrint(model):juce::Image{};
            const bool linear=strip || part.kind==ControlType::tread;
            const int labelHeight=juce::jlimit(9,14,r.getHeight()/3);
            const auto caption=part.caption?juce::String(part.caption):slider.getName();
            const float size=strip?9.f:(sideWah(model)||topLegend(model))?9.8f:juce::jmin(11.7f,float(labelHeight));
            const auto font=juce::Font(juce::FontOptions(size,juce::Font::bold));
            const float pixels=juce::jmax(1.f,juce::GlyphArrangement::getStringWidth(font,caption));
            const float padding=strip?2.f:4.f;
            c.label.setText(custom?juce::String{}:caption,juce::dontSendNotification);
            c.label.setBorderSize(juce::BorderSize<int>(0));
            c.label.setFont(font.withHorizontalScale(juce::jmin(1.f,(float(r.getWidth())-padding)/pixels)));
            c.label.setMinimumHorizontalScale(.85f);
            c.label.setColour(juce::Label::backgroundColourId,sideWah(model) && !printed
                              ?juce::Colour(0xff101113):juce::Colours::transparentBlack);
            c.label.setColour(juce::Label::textColourId,topLegend(model)?juce::Colour(0xfff9f5ed):print(model));
            c.label.setBounds(topLegend(model)?r.withHeight(labelHeight):r.withTop(r.getBottom()-labelHeight));
            slider.modelId=model;slider.frontIndex=k;slider.kind=part.kind;slider.legendHeight=custom?0:labelHeight;
            slider.darkFace=dark(model);slider.finish=model==44 && k<=1?Knob::amber:design(model).knob;
            if(linear) {
                slider.setSliderStyle(juce::Slider::LinearVertical);
                slider.setSliderSnapsToMousePosition(true);
            } else if(slider.getSliderStyle()!=juce::Slider::RotaryHorizontalVerticalDrag)
                spectralforge::ui::configureRotaryKnob(slider);
            slider.setPopupDisplayEnabled(strip,false,strip?this:nullptr);
            slider.setBounds(r);
            slider.setTextBoxStyle(slider.switchMode()?juce::Slider::NoTextBox:juce::Slider::TextBoxBelow,
                                   false,r.getWidth(),labelHeight);
            slider.watchTextBox();slider.updateReadout();
        }
        const int w=juce::jmin(slot.getWidth(),202),x=slot.getCentreX()-w/2,bar=slot.getBottom()+1;
        const auto lane=parallelMode?(position<pageSize?"A":"B"):"";
        const auto number=juce::String(lane)+juce::String(position+1).paddedLeft('0',2);
        card.reference.setText(number+"   "+spectralforge::pedalDescription(model),juce::dontSendNotification);
        card.reference.setBounds(x,bar+22,w,15);
        card.reference.setFont(juce::FontOptions(11.6f));
        card.reference.setMinimumHorizontalScale(.68f);
        card.reference.setJustificationType(juce::Justification::centred);
        // Keep every action below the casting, including a two-row rocker.
        // A wide treadle can leave as little as 172 px for its neighbours.
        const int key=w<192?17:18,copyWidth=w<192?20:36;
        const int replaceWidth=w<192?60:64;
        card.copy.setButtonText(w<192?"+":"COPY");
        card.copy.setTooltip("Duplicate this pedal into the first free slot");
        card.detail.setButtonText(w<180?"EDIT":"DETAIL");
        card.detail.setTooltip("All controls and MIDI learn");
        card.left.setBounds(x,bar,key,22);card.right.setBounds(x+key,bar,key,22);
        card.replace.setBounds(x+2*key,bar,replaceWidth,22);
        card.detail.setBounds(x+2*key+replaceWidth,bar,w-3*key-copyWidth-replaceWidth,22);
        card.copy.setBounds(x+w-key-copyWidth,bar,copyWidth,22);
        card.remove.setBounds(x+w-key,bar,key,22);
    }
    void layoutStudio() {
        undo.setBounds(9,13,49,30);redo.setBounds(58,13,49,30);
        serial.setBounds(118,13,68,30);parallel.setBounds(187,13,94,30);
        tapLabel.setBounds(289,15,77,26);tap.setBounds(365,15,100,26);
        balance.setBounds(977,4,184,22);blend.setBounds(977,26,184,25);
        notice.setBounds(15,636,compressorDetailsShowing()?530:704,21);
        if(detailedOwner<0)return;
        close.setBounds(951,10,205,36);detailBypass.setBounds(831,10,98,36);
        detailTitle.setBounds(20,80,1140,32);detailReference.setBounds(20,113,1140,24);
        compressorStatus.setBounds(550,635,497,23);
        if(compressorDetailsShowing()){
            if(compressorSpectrum)compressorSpectrum->setBounds(20,148,1140,260);
            detailViewport.setBounds(20,423,1140,191);
        } else detailViewport.setBounds(20,215,1140,309);
    }
    void routes(juce::Graphics& g) const {
        using namespace spectralforge::pedalStudio;
        const juce::Colour gold(0xffe8bd76),blue(0xff81d4f0);
        constexpr int inlet=1150,outlet=29; // each row runs right to left
        const auto line=[&](juce::Path path,juce::Colour ink) {
            path=path.createPathWithRoundedCorners(8.f);
            for(int w:{7,4,2}) {
                g.setColour(w==7?juce::Colour(0xff090809):w==4?ink.darker(.86f):ink);
                g.strokePath(path,juce::PathStrokeType(float(w),juce::PathStrokeType::curved,juce::PathStrokeType::rounded));
            }
        };
        const auto arrow=[&](int x,int y,int direction,juce::Colour colour) {
            g.setColour(colour);
            juce::Path tip;
            tip.addTriangle(float(x+4*direction),float(y),float(x-3*direction),float(y-5),float(x-3*direction),float(y+5));
            g.fillPath(tip);
        };
        g.setFont(juce::FontOptions(13.f,juce::Font::bold));
        g.setColour(gold);
        g.drawText(parallelMode?"RIG    <    BLEND    <    A   05-01      +      B   10-06    <    SPLIT    <    IN"
                               :"RIG      <      10-06      <      05-01      <      IN",471,9,500,37,juce::Justification::centred);
        for(int row=0;row<2;++row) {
            const auto ink=row && parallelMode?blue:gold;
            const int y=shell(row*pageSize).getCentreY();
            juce::Path rail;rail.startNewSubPath(30,float(y));rail.lineTo(1150,float(y));
            line(rail,ink);
            for(int col=0;col<pageSize;++col) {
                const auto face=studioFaceBounds(row*pageSize+col);
                if(!face.isEmpty())arrow(face.getRight()+6,y,-1,ink);
            }
            arrow(50,y,-1,ink);
            for(int x:{29,1150}) {
                g.setColour(juce::Colour(0xff151311));g.fillEllipse(float(x-14),float(y-14),28,28);
                g.setColour(ink);g.drawEllipse(float(x-14),float(y-14),28,28,1.5f);
                const auto* text=parallelMode?(row?"B":"A"):x==inlet?(row?"6":"IN"):(row?"RIG":"5");
                g.drawText(text,x-14,y-11,28,22,juce::Justification::centred);
            }
        }
        if(parallelMode) {
            for(int x:{29,1150}) {
                for(int row=0;row<2;++row){
                    juce::Path branch;
                    branch.startNewSubPath(float(x),float(row?351:307));
                    branch.lineTo(float(x),float(shell(row*pageSize).getCentreY()+(row?-15:15)));
                    line(branch,row?blue:gold);
                }
                g.setColour(juce::Colour(0xff141619));g.fillRoundedRectangle(float(x-24),307,48,44,5);
                g.setColour(juce::Colour(0xffeee4d4));
                g.drawText(x==inlet?"IN":"MIX",x-26,309,52,20,juce::Justification::centred);
                g.setColour(gold);g.drawText(x==inlet?"SPLIT":"RIG",x-26,329,52,19,juce::Justification::centred);
            }
        } else {
            juce::Path link;
            link.startNewSubPath(outlet,200);link.lineTo(outlet,348);link.lineTo(inlet,348);link.lineTo(inlet,458);
            line(link,gold);
            for(int x:{266,589,911})arrow(x,348,1,gold);
        }
    }
    void paintStudio(juce::Graphics& g) {
        using namespace spectralforge::pedalStudio;
        g.fillAll(juce::Colour(0xff0c0d0f));
        g.setColour(juce::Colour(0xffdfc79b));g.setFont(juce::FontOptions(12.f));
        g.drawText("GR  "+juce::String(displayedReduction(),1)+" dB",grArea(),juce::Justification::centredRight);
        auto& art=**studioArt;
        g.drawImage(art.deck,juce::Rectangle<float>(0,56,1180,574),juce::RectanglePlacement::stretchToFit);
        if(detailedOwner>=0){
            g.setColour(juce::Colour(0xed111214));g.fillRoundedRectangle(14,70,1152,548,8);
            return;
        }
        routes(g);
        for(int i=0;i<capacity;++i) {
            const auto r=studioSlotBounds(i);
            if(r.isEmpty() || !g.clipRegionIntersects(r.withHeight(r.getHeight()+38).expanded(8)))continue;
            const int model=cards[size_t(i)].modelId;
            if(model>0) {
                g.setColour(juce::Colour(0xdd0d0e10));
                const int width=juce::jmin(202,r.getWidth());
                g.fillRoundedRectangle(float(r.getCentreX()-width/2),float(r.getBottom()+1),float(width),37,4);
            }
            art.draw(g,r,model);
            paintReduction(g,i);
            g.setFont(juce::FontOptions(13.f,juce::Font::bold));
            if(model<=0) {
                g.setColour(juce::Colour(0xffcaba9b));
                g.drawText("SLOT  "+juce::String(i+1),r.withTrimmedTop(25).withHeight(24),juce::Justification::centred);
            } else {
                const auto face=studioFaceBounds(i);
                const bool compact=compactRocker(r,model);
                if(model==51)redArc::selected(g,face,juce::roundToInt(cards[size_t(i)].controls[1].slider.getValue()));
                pilot(g,project(r,layout(model,compact).led,model).toFloat(),!cards[size_t(i)].bypass.getToggleState());
                if(fullHeight(model) && !compact) {
                    // Only the owning rail has a plug. The other passes behind the treadle.
                    const int rail=shell(i).getCentreY();
                    const int y=juce::jlimit(face.getY()+12,face.getBottom()-12,rail);
                    const auto ink=juce::Colour(parallelMode && i>=pageSize?0xff81d4f0:0xffe8bd76);
                    const auto tag=juce::String(parallelMode?(i<pageSize?"A ":"B "):"")+juce::String(i+1).paddedLeft('0',2);
                    const Bounds badge=sideWah(model)?Bounds(face.getX()+face.getWidth()/8,face.getY()+9,36,14)
                                               :model==43?Bounds(face.getX()+12,face.getY()+11,36,14)
                                               :Bounds(face.getCentreX()-18,face.getY()-19,36,14);
                    g.setColour(juce::Colour(0xff151514));g.fillRoundedRectangle(badge.toFloat(),3);
                    g.setColour(ink);g.drawRoundedRectangle(badge.toFloat(),3,.8f);
                    g.setFont(juce::FontOptions(12.f,juce::Font::bold));
                    g.drawText(tag,badge,juce::Justification::centred);
                    for(int x:{face.getX(),face.getRight()}) {
                        // Route the last few pixels to the jack on a densely
                        // populated rail instead of elongating a short deck.
                        if(rail!=y) {
                            const float edge=float(x)+(x==face.getX()?-3.f:3.f);
                            g.setColour(juce::Colour(0xff111114));g.drawLine(edge,float(rail),edge,float(y),6.f);
                            g.setColour(ink);g.drawLine(edge,float(rail),edge,float(y),2.f);
                        }
                        g.setColour(juce::Colour(0xff111114));g.fillRoundedRectangle(float(x-4),float(y-10),8,20,2);
                        g.setGradientFill(hardware::nickel(float(x-4),float(x+4)));
                        g.fillRoundedRectangle(float(x-4),float(y-8),8,16,2);
                        g.setColour(ink);g.fillRect(x-2,y-8,4,16);
                    }
                }
            }
        }
        const auto state=processor.pedalBoardState();
        if(std::any_of(state.instances.begin(),state.instances.end(),[](const auto& slot){return slot.model==39;})) {
            const auto rate=processor.getSampleRate()>0?processor.getSampleRate():48000.;
            g.setColour(juce::Colour(0xffefcd8c));g.setFont(juce::FontOptions(11.f));
            g.drawText("PRE  "+juce::String(1000.0*processor.pedalBoardLatencySamples()/rate,1)+" ms  /  Spectral Octave",730,635,322,23,juce::Justification::centredRight);
        }
    }

};
