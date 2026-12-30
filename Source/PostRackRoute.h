#pragma once
#include "PostRackDrag.h"

namespace spectralforge::postRack {
// The rack has one routing decision. The saved split counts physical order
// positions, so bypassing an extra block cannot move its neighbours across it.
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
        split.setComponentID("postSplit");split.setName("Last effect in chain A");
        split.setTooltip("Choose the last rack in A. The remaining racks form B.");
        split.onChange=[this]{if(split.getSelectedId()>0)write("postSplit",float(split.getSelectedId()));};
        addAndMakeVisible(jump);addAndMakeVisible(split);
        for(auto* label:{&divider,&a,&b}){
            addAndMakeVisible(*label);label->setJustificationType(juce::Justification::centred);
            label->setFont(juce::FontOptions(12.f,juce::Font::bold));
            label->setColour(juce::Label::textColourId,juce::Colour(label==&b?0xff83dacf:0xffedc184));
        }
        divider.setText("A ENDS AT",juce::dontSendNotification);
        blend.setComponentID("postBlend");blend.setName("POST blend, chain B");
        blend.setSliderStyle(juce::Slider::LinearHorizontal);blend.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
        blend.setTooltip("A / B mix. Double-click for an even blend.");
        blend.setDoubleClickReturnValue(true,.5);addAndMakeVisible(blend);
        attachment=std::make_unique<State::SliderAttachment>(processor.parameters(),"postBlend",blend);
        blend.onValueChange=[this]{updateRatio();};updateRatio();
    }
    std::function<void(int)> reveal;
    void resized() override {
        serial.setBounds(0,0,75,24);parallel.setBounds(79,0,94,24);jump.setBounds(188,0,147,24);
        divider.setBounds(344,0,79,24);split.setBounds(424,0,162,24);
        a.setBounds(596,0,61,24);blend.setBounds(658,0,130,24);b.setBounds(789,0,61,24);
    }
    void paint(juce::Graphics& g) override {
        if(boundary!=postBlockCount || drawn.count==0)return;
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
    int requestedBoundary() const {
        auto& state=processor.parameters();
        if(state.getRawParameterValue("postParallel")->load()<=.5f)return postBlockCount;
        return juce::jlimit(1,postBlockCount-1,juce::roundToInt(state.getRawParameterValue("postSplit")->load()));
    }
    int shownBoundary() const noexcept {return boundary;}
    void refresh(const PostOrder& order,const Rows& rows){
        const int next=requestedBoundary();
        if(boundary==next && drawn==rows && snapshot==order)return;
        boundary=next;drawn=rows;snapshot=order;
        const bool active=boundary<postBlockCount;
        serial.setToggleState(!active,juce::dontSendNotification);parallel.setToggleState(active,juce::dontSendNotification);
        jump.clear(juce::dontSendNotification);split.clear(juce::dontSendNotification);
        int end=0;
        for(int i=0;i<postBlockCount;++i){
            const int block=order.slots[size_t(i)],pos=rows.position[size_t(block)];
            if(pos<0)continue;
            const auto title=juce::String(pos+1)+"  "+postBlockName(block).toUpperCase().replace("POST ","");
            jump.addItem((active?(i<boundary?"A   ":"B   "):"")+title,block+1);
            if(pos<rows.count-1)split.addItem(title,i+1);
            if(i<boundary)end=i+1;
        }
        split.setSelectedId(0,juce::dontSendNotification);
        if(active && end>0 && split.indexOfItemId(end)>=0)split.setSelectedId(end,juce::dontSendNotification);
        else split.setTextWhenNothingSelected(active?(end==0?"A  /  DRY":"B  /  DRY"):"SERIES");
        split.setVisible(active);blend.setVisible(active);
        for(auto* label:{&divider,&a,&b})label->setVisible(active);
        repaint();
    }
private:
    ChimeraProcessor& processor;
    juce::TextButton serial{"SERIAL"},parallel{"PARALLEL"};
    juce::ComboBox jump,split;
    juce::Label divider,a,b;
    juce::Slider blend;
    std::unique_ptr<State::SliderAttachment> attachment;
    int boundary{-1};Rows drawn;PostOrder snapshot=PostOrder::initial();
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
