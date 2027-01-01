#pragma once
#include "PostRackDrag.h"

namespace spectralforge::postRack {
// One global topology and blend. Selecting a case only changes the view.
class RouteBar final : public juce::Component {
    using State=juce::AudioProcessorValueTreeState;
public:
    explicit RouteBar(ChimeraProcessor& owner):processor(owner) {
        setComponentID("postRouteBar");
        for(auto* button:{&serial,&parallel}){
            addAndMakeVisible(*button);
            button->setClickingTogglesState(false);
            button->setComponentID(button==&serial?"postSerial":"postParallel");
            button->onClick=[this,button]{write("postParallel",button==&parallel?1.f:0.f);};
        }
        serial.setTooltip("Run all POST effects in order");
        parallel.setTooltip("Feed the same input to chains A and B, then blend their outputs before Final EQ");
        jump.setComponentID("postJump");jump.setTextWhenNothingSelected("GO TO RACK");jump.setTooltip("Bring a rack into view");
        jump.onChange=[this]{const int block=jump.getSelectedId()-1;jump.setSelectedId(0,juce::dontSendNotification);if(block>=0 && reveal)reveal(block);};
        addAndMakeVisible(jump);
        for(auto* key:{&caseA,&caseB}){
            const bool second=key==&caseB;
            key->setComponentID(second?"postCaseB":"postCaseA");
            key->setTooltip(second?"Edit Case B. Both cases keep playing.":"Edit Case A. Both cases keep playing.");
            key->setColour(juce::TextButton::buttonOnColourId,juce::Colour(second?0xff83dacf:0xffedc184));
            key->setColour(juce::TextButton::textColourOnId,juce::Colour(0xff111719));
            key->onClick=[this,second]{
                if(editB==second)return;
                editB=second;
                if(selectCase)selectCase();
            };
            addChildComponent(*key);
        }
        for(auto* label:{&a,&b}){
            addAndMakeVisible(*label);label->setJustificationType(juce::Justification::centred);
            label->setFont(juce::FontOptions(13.f,juce::Font::bold));
            label->setColour(juce::Label::textColourId,juce::Colour(label==&b?0xff83dacf:0xffedc184));
        }
        blend.setComponentID("postBlend");blend.setName("POST blend, chain B");
        blend.setSliderStyle(juce::Slider::LinearHorizontal);blend.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        blend.setTooltip("A / B mix. Double-click for an even blend.");
        blend.setDoubleClickReturnValue(true,.5);addAndMakeVisible(blend);
        attachment=std::make_unique<State::SliderAttachment>(processor.parameters(),"postBlend",blend);
        blend.onValueChange=[this]{updateRatio();};updateRatio();
    }
    std::function<void(int)> reveal;
    std::function<void()> selectCase;
    bool editingB() const noexcept {return editB;}
    // Separate scroll positions for serial, A and B. None are host parameters.
    int syncOrigin(int oldOrigin){
        const int next=processor.requestedPostChains().parallel?(editB?2:1):0;
        if(next==shownView)return oldOrigin;
        origins[size_t(shownView)]=oldOrigin;
        shownView=next;
        return origins[size_t(next)];
    }
    int revealCase(int block,int oldOrigin){
        const auto selection=processor.requestedPostChains();
        if(selection.parallel)editB=selection.isB(block);
        return syncOrigin(oldOrigin);
    }
    void resized() override {
        serial.setBounds(0,0,75,24);parallel.setBounds(79,0,94,24);
        caseA.setBounds(188,0,98,24);caseB.setBounds(290,0,98,24);
        jump.setBounds(chains.parallel?401:188,0,147,24);
        a.setBounds(561,0,65,24);blend.setBounds(626,0,159,24);b.setBounds(785,0,65,24);
    }
    void paint(juce::Graphics& g) override {
        if(chains.parallel || drawn.count==0)return;
        constexpr const char* codes[]{"DYN","PRE","EQ","MOD","DLY","","REV"};
        const float pitch=503.f/float(drawn.count);
        const bool tight=drawn.count>10;
        g.setFont(juce::FontOptions(11.f,juce::Font::bold));
        for(int block:snapshot.slots){
            const int pos=drawn.position[size_t(block)];if(pos<0)continue;
            const float x=347.f+float(pos)*pitch;
            const auto box=juce::Rectangle<float>(x,3.f,pitch-(tight?3.f:13.f),18.f);
            g.setColour(juce::Colour(0xff303030));g.fillRoundedRectangle(box,2);
            g.setColour(juce::Colour(0xffe2c490));
            g.drawFittedText(tight?juce::String(pos+1):juce::String(codes[postBlockSection(block)])+postSlotNumber(postBlockSlot(block)),
                             box.toNearestInt(),juce::Justification::centred,1,.65f);
            if(!tight && pos+1<drawn.count){
                g.setColour(juce::Colour(0xffaa946e));
                g.drawLine(box.getRight()+4,9,box.getRight()+8,12,1);
                g.drawLine(box.getRight()+8,12,box.getRight()+4,15,1);
            }
        }
    }
    PostChains shownChains() const noexcept {return chains;}
    void refresh(const PostOrder& order,const Rows& rows){
        const auto next=processor.requestedPostChains();
        if(chains==next && drawn==rows && snapshot==order)return;
        chains=next;drawn=rows;snapshot=order;
        serial.setToggleState(!chains.parallel,juce::dontSendNotification);
        parallel.setToggleState(chains.parallel,juce::dontSendNotification);
        caseA.setVisible(chains.parallel);caseB.setVisible(chains.parallel);
        caseA.setToggleState(!editB,juce::dontSendNotification);caseB.setToggleState(editB,juce::dontSendNotification);
        caseA.setButtonText("CASE A   "+juce::String(editB?rows.otherCount:rows.count));
        caseB.setButtonText("CASE B   "+juce::String(editB?rows.count:rows.otherCount));
        resized();
        jump.clear(juce::dontSendNotification);
        jump.setEnabled(rows.count>0);
        for(int block:order.slots){
            const int pos=rows.position[size_t(block)];
            if(pos<0)continue;
            const auto title=juce::String(pos+1)+"  "+postBlockName(block).toUpperCase().replace("POST ","");
            jump.addItem(title,block+1);
        }
        blend.setVisible(chains.parallel);
        for(auto* label:{&a,&b})label->setVisible(chains.parallel);
        repaint();
    }
private:
    ChimeraProcessor& processor;
    juce::TextButton serial{"SERIAL"},parallel{"PARALLEL"};
    juce::TextButton caseA{"CASE A"},caseB{"CASE B"};
    bool editB{};int shownView{};
    std::array<int,3> origins{};
    juce::ComboBox jump;
    juce::Label a,b;
    juce::Slider blend;
    std::unique_ptr<State::SliderAttachment> attachment;
    PostChains chains{};Rows drawn;PostOrder snapshot=PostOrder::initial();
    void write(const juce::String& id,float value){
        auto* p=processor.parameters().getParameter(id);
        const float normal=p->convertTo0to1(value);
        if(p->getValue()!=normal){p->beginChangeGesture();p->setValueNotifyingHost(normal);p->endChangeGesture();}
    }
    void updateRatio(){
        const int amount=juce::roundToInt(blend.getValue()*100.);
        a.setText("A  "+juce::String(100-amount)+"%",juce::dontSendNotification);
        b.setText(juce::String(amount)+"%  B",juce::dontSendNotification);
    }
};
}
