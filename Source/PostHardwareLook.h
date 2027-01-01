#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PedalStudioHardware.h"

namespace spectralforge::postHardware {
inline pedalStudio::Knob finish(int style) {
    using K=pedalStudio::Knob;
    constexpr K map[]{K::black,K::ivory,K::chrome,K::brass,K::chrome,K::black,K::red,K::amber,K::blue};
    return map[juce::jlimit(0,8,style)];
}

// These are still JUCE controls. In particular the detented selectors retain
// their popup, keyboard navigation, accessibility and parameter attachments.
struct Look final : juce::LookAndFeel_V4 {
    using Box=juce::Rectangle<float>;
    static void dial(juce::Graphics& g,Box r,juce::Component& c,float value) {
        const auto& props=c.getProperties();
        if(bool(props["rackFader"])) {
            // Centre the Hall remote's travel on its engraved scale.
            const float y=r.getBottom()-8.f-value*(r.getHeight()-16.f);
            const float x=r.getCentreX();
            g.setColour(juce::Colour(0xff242424));
            g.fillRoundedRectangle(x-3,r.getY()+2,6,r.getHeight()-4,2);
            for(int i=0;i<=10;++i)
                g.drawHorizontalLine(juce::roundToInt(r.getY()+8+(r.getHeight()-16)*i/10.f),x-(i%5?13:17),x-6);
            const Box cap(x-12,y-6,24,12);
            g.setColour(juce::Colour(0xff383b40));g.fillRoundedRectangle(cap.expanded(1),2);
            g.setGradientFill({juce::Colour(0xfffff9d9),cap.getTopLeft(),juce::Colour(0xffa69e8b),cap.getBottomLeft(),false});
            g.fillRoundedRectangle(cap,1);g.setColour(juce::Colour(0xff85231f));g.fillRect(x-12,y-1,24.f,2.f);
            return;
        }
        pedalStudio::dial(g,r,value,!bool(props["brightFace"]),c.isEnabled() && c.isMouseOverOrDragging(true),finish(int(props["knobStyle"])));
    }
    juce::Slider::SliderLayout getSliderLayout(juce::Slider& s) override {
        // Stack the value editor under a circular dial on the four-row rack.
        // Short trim controls in ALL keep their side-by-side arrangement.
        if(s.getTextBoxPosition()==juce::Slider::TextBoxRight && s.getHeight()>=58) {
            juce::Slider::SliderLayout layout;
            auto area=s.getLocalBounds();
            layout.textBoxBounds=area.removeFromBottom(18).withSizeKeepingCentre(juce::jmin(80,s.getWidth()),18);
            layout.sliderBounds=area;
            return layout;
        }
        if(s.getTextBoxPosition()!=juce::Slider::TextBoxBelow)return LookAndFeel_V4::getSliderLayout(s);
        juce::Slider::SliderLayout l;
        // JUCE maps a vertical slider's end values to the edges of this
        // rectangle. Allow the full 14 px cap to travel past either edge.
        l.sliderBounds=s.getLocalBounds();
        if(s.getSliderStyle()==juce::Slider::LinearVertical)
            l.sliderBounds=l.sliderBounds.reduced(0,juce::jmin(8,l.sliderBounds.getHeight()/4));
        l.textBoxBounds=s.getLocalBounds().removeFromBottom(18);
        return l;
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float v,float,float,juce::Slider& s) override {
        dial(g,Box(float(x),float(y),float(w),float(h)),s,v);
    }
    void drawLinearSlider(juce::Graphics& g,int x,int y,int w,int h,float pos,float,float,
                          juce::Slider::SliderStyle,juce::Slider& s) override {
        const float cx=float(x)+.5f*float(w);
        g.setColour(juce::Colours::black);g.fillRoundedRectangle(cx-3,float(y),6,float(h),2);
        g.setColour(juce::Colour(0xffafa89c));
        for(int i=0;i<=10;++i) {
            const float dy=float(y)+float(i*h)*.1f;
            g.drawHorizontalLine(juce::roundToInt(dy),cx-15,cx-5);
        }
        const auto cap=Box(cx-12,pos-7,24,14);
        const auto colour=juce::Colour(int(s.getProperties()["knobStyle"])==6?0xffd24835:0xffdcd9cf);
        g.setGradientFill({colour,cap.getTopLeft(),colour.darker(.6f),cap.getBottomLeft(),false});
        g.fillRoundedRectangle(cap,1.5f);g.setColour(juce::Colours::black);g.fillRect(cx-12,pos-1,24.f,2.f);
    }
    void positionComboBoxText(juce::ComboBox&,juce::Label& l) override {l.setBounds({});}
    static void inset(juce::Graphics& g,Box r,bool hot) {
        g.setColour(juce::Colour(hot?0xffe2bc78:0xff878583));g.fillRoundedRectangle(r,3);
        g.setGradientFill({juce::Colour(0xff080a0c),r.getTopLeft(),juce::Colour(0xff24272b),r.getBottomLeft(),false});
        g.fillRoundedRectangle(r.reduced(1),2);
    }
    void drawComboBox(juce::Graphics& g,int w,int h,bool down,int,int,int,int,juce::ComboBox& c) override {
        Box r(0,0,float(w),float(h));
        if(h>=48) {
            auto knob=r.removeFromTop(float(h)-16.f);
            dial(g,knob,c,float(juce::jmax(0,c.getSelectedItemIndex()))/float(juce::jmax(1,c.getNumItems()-1)));
        } else r=r.withSizeKeepingCentre(float(w),juce::jmin(24.f,float(h)));
        inset(g,r,down || c.hasKeyboardFocus(true) || c.isMouseOver());
        g.setColour(juce::Colour(0xfff5dfb4));g.setFont(juce::FontOptions(11.5f,juce::Font::bold));
        const float x=r.getRight()-9.f,y=r.getCentreY();
        juce::Path arrow;arrow.addTriangle(x-3,y-2,x+3,y-2,x,y+2);g.fillPath(arrow);
        g.drawFittedText(c.getText(),r.reduced(2,0).withTrimmedRight(10).toNearestInt(),juce::Justification::centred,1,.55f);
    }
    static Box switchCap(juce::Button& b) {
        return b.getLocalBounds().toFloat().withSizeKeepingCentre(juce::jmin(96.f,float(b.getWidth())),juce::jmin(25.f,float(b.getHeight())));
    }
    void drawButtonBackground(juce::Graphics& g,juce::Button& b,const juce::Colour&,bool hover,bool down) override {
        const auto r=switchCap(b);
        inset(g,r,hover || b.hasKeyboardFocus(true));
        auto cap=r.reduced(2);
        if(down || b.getToggleState())cap.removeFromTop(2);
        g.setGradientFill({juce::Colour(0xff52555a),cap.getTopLeft(),juce::Colour(0xff262629),cap.getBottomLeft(),false});
        g.fillRoundedRectangle(cap,2);
        auto lamp=cap.removeFromLeft(13).withSizeKeepingCentre(6,6);
        g.setColour(juce::Colours::black);g.fillEllipse(lamp.expanded(1));
        g.setColour(juce::Colour(b.getToggleState()?0xffb4f2ad:0xff615856));g.fillEllipse(lamp);
    }
    void drawButtonText(juce::Graphics& g,juce::TextButton& b,bool,bool) override {
        g.setColour(juce::Colour(0xfff3ebdb));g.setFont(juce::FontOptions(11.f,juce::Font::bold));
        g.drawFittedText(b.getButtonText(),switchCap(b).withTrimmedLeft(15).withTrimmedRight(4).toNearestInt(),juce::Justification::centred,1,.5f);
    }
};
}
