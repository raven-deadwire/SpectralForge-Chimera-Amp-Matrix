#pragma once
#include "PostMotionPlans.h"
#include <cmath>

namespace spectralforge::postMotion {
// The horizontal and vertical arrays run from -60 dBFS to full scale.
// Both the live peak and the parameter text come from the selected POST slot.
inline void glass(G& g,F bounds) {
    g.setColour(C(0xff07090a));g.fillRoundedRectangle(bounds,3);
    g.setColour(C(0x78dfd9cd));g.drawRoundedRectangle(bounds.reduced(.5f),3,1);
    const auto inset=bounds.reduced(2);
    g.setGradientFill({C(0xff292727),inset.getTopLeft(),C(0xff0d1012),inset.getBottomLeft(),false});
    g.fillRoundedRectangle(inset,2);
}
inline void digital(G& g,F r,const juce::String& text,U colour) {
    glass(g,r);
    const auto area=r.reduced(6,4);
    const auto font=juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),
                                      juce::jmin(area.getHeight(),area.getWidth()*1.4f/float(juce::jmax(1,text.length()))),juce::Font::bold);
    g.setFont(font);g.setColour(C(colour).withAlpha(.25f));
    g.drawText(text,area.translated(1,1),juce::Justification::centred,false);
    g.setColour(C(colour));g.drawText(text,area,juce::Justification::centred,false);
}
inline void movingCoil(G& g,F r,float level,const Plan& p) {
    glass(g,r);
    auto dial=r.reduced(6);
    const bool walnut=p.family==10 && p.model==6;
    g.setGradientFill({C(walnut?0xffffe7b1:0xfffff6da),dial.getCentre(),
                       C(walnut?0xffb77840:0xffcca86b),dial.getTopLeft(),true});
    g.fillRoundedRectangle(dial,walnut?8.f:2.f);
    const auto pivot=dial.getBottomLeft().translated(dial.getWidth()*.5f,-7);
    const auto radius=juce::jmin(59.f,dial.getHeight()-24);
    auto point=[&](float t,float extra=0.f){return pivot.getPointOnCircumference(radius+extra,(2*t-1)*1.04f);};
    g.setFont(juce::FontOptions(10.5f,juce::Font::bold));
    for(int i=0;i<=24;++i) {
        const auto t=float(i)/24;
        g.setColour(C(i>20?0xffb0391f:0xff352721));
        if(i)g.drawLine(juce::Line<float>(point(t-1.f/24),point(t)),1.4f);
        g.drawLine(juce::Line<float>(point(t),point(t,i%6?-3.f:-6.f)),i%6?1.f:1.6f);
        if(i%6==0)g.drawText(juce::String(i*5/2-60),F(20,12).withCentre(point(t,8)),juce::Justification::centred);
    }
    g.setColour(C(0xff31251d));g.drawText("dBFS",F(42,12).withCentre(pivot.translated(0,-17)),juce::Justification::centred);
    g.setColour(C(0x52190c06));g.drawLine(juce::Line<float>(pivot,point(level,2).translated(2,1)),2);
    g.setColour(C(walnut?0xff421716:0xffbc3223));g.drawLine(juce::Line<float>(pivot,point(level,2)),1.7f);
    g.setColour(C(inkBlack));g.fillEllipse(F(12,12).withCentre(pivot));
    g.setColour(C(0xffffdeae));g.fillEllipse(F(4,4).withCentre(pivot));
}
inline void readouts(G& g,const Plan& p,float db,const juce::String& value) {
    if(!p.display.isEmpty() && g.clipRegionIntersects(p.display))digital(g,p.display.toFloat(),value,p.accent);
    if(!g.clipRegionIntersects(p.meter))return;
    const auto r=p.meter.toFloat();
    const auto level=juce::jlimit(0.f,1.f,1.f+db/60.f);
    if(p.gauge==Gauge::needle){movingCoil(g,r,level,p);return;}
    if(p.gauge==Gauge::digits) {
        digital(g,r,db<=-60?juce::String("-- dBFS"):juce::String(db,1)+" dBFS",p.accent);return;
    }
    glass(g,r);
    const bool vertical=p.gauge==Gauge::column;
    const bool dots=p.gauge==Gauge::dots;
    auto track=r.reduced(4);
    const auto length=vertical?track.getHeight():track.getWidth();
    const int count=juce::jmax(6,int(length/(dots?10.f:6.f)));
    const float pitch=length/float(count);
    for(int i=0;i<count;++i) {
        const auto segment=vertical?F(track.getX(),track.getBottom()-(i+1)*pitch,track.getWidth(),pitch-1.6f)
                                   :F(track.getX()+i*pitch,track.getY(),pitch-1.6f,track.getHeight());
        const auto led=i==count-1?C(0xffff5631):i>=count-3?C(0xffffb246):C(p.accent);
        g.setColour(level*count>=i+1?led:led.withAlpha(.15f));
        if(dots) {
            const auto size=juce::jmin(segment.getWidth(),segment.getHeight());
            g.fillEllipse(segment.withSizeKeepingCentre(size,size));
        } else g.fillRoundedRectangle(segment,1);
    }
}
} // namespace spectralforge::postMotion
