#pragma once
#include "PostStripLayout.h"

namespace spectralforge::postHardware::stripMeter {
using Box=juce::Rectangle<float>;
using Colour=juce::Colour;
using I=Instrument;
inline Colour phosphor(I kind) {
    if(kind==I::ruby)return Colour(0xffff563d);
    if(kind==I::ice || kind==I::blueArc)return Colour(0xff88e4ff);
    if(kind==I::ladder || kind==I::phosphor || kind==I::hold)return Colour(0xff97e6ad);
    return Colour(0xffffd99b);
}

inline void arc(juce::Graphics& g,Box r,I kind,int id,float value,const char* scale) {
    const bool dark=kind==I::blackArc || kind==I::centreZero || kind==I::bridge;
    const auto ground=Colour(dark?0xff1d2329:kind==I::backlit?0xfff6f1dc:kind==I::creamArc?0xffffefc5:0xffffd28c);
    const auto ink=Colour(!dark?0xff2b2019:kind==I::bridge?0xffebecea:0xffffda95);
    if(kind==I::blueArc)r.removeFromRight(11);
    const float w=r.getWidth(),h=r.getHeight(),x=r.getCentreX(),y=r.getY();
    const auto radius=kind==I::creamArc?8.f:2.f;
    g.setGradientFill({ground.darker(.30f),r.getTopLeft(),ground,r.getCentre(),false});
    if(kind==I::oval)g.fillEllipse(r);
    else g.fillRoundedRectangle(r,radius);
    auto point=[&](float v,float offset) {
        const float dx=(v-.5f)*2.f;
        return juce::Point<float>(x+dx*w*(.4f-offset*.3f),y+h*(.15f+.30f*dx*dx+offset));
    };
    const float pivot=y+h*.92f;
    for(int i=0;i<=24;++i) {
        const float t=float(i)/24;
        const bool hot=i>=20 && kind!=I::blackArc && kind!=I::bridge;
        g.setColour(hot?Colour(0xffcc422c):ink);
        g.drawLine({point(t,0),point(t,i%4==0?.21f:.095f)},i%4==0?1.15f:.72f);
        if(i)g.drawLine({point(t-1.f/24.f,0),point(t,0)},.77f);
    }
    g.setColour(ink.withAlpha(.76f));
    g.setFont(juce::FontOptions(juce::jmin(10.f,h*.25f),juce::Font::bold));
    // Print what the needle shows. FET Limiter, Optical Level and Polar Press
    // switch between gain reduction and level, so their caller passes it.
    g.drawText(scale!=nullptr?scale:kind==I::bridge?"REDUCTION":id<=5?"GR":"dBFS",
               r.withTrimmedTop(.28f*h).toNearestInt(),juce::Justification::centred);
    if(value>=0.f) {
        const auto end=point(value,-.045f);
        g.setColour(Colour(dark?0xffff9454:0xffaf311c));g.drawLine(x,pivot,end.x,end.y,1.72f);
        g.setColour(ink);g.fillEllipse(x-2.5f,pivot-2.5f,5,5);
    }
    if(kind==I::blueArc)for(int i=0;i<9;++i) {
        const auto colour=Colour(i<6?0xff87ed8b:i<8?0xffffc950:0xffff5338);
        g.setColour(value*9.f>float(i)?colour:colour.darker(3.f));
        g.fillRect(r.getRight()+3,y+h*(8-i)/9.f,7.f,h/9.f-1.f);
    }
}

// A meter always consumes a single existing reading. No simulated stereo
// channels or decorative illuminated segments when the source is inactive.
inline void paint(juce::Graphics& g,const Strip& s,int id,float value,const char* scale=nullptr) {
    if(!g.clipRegionIntersects(s.meter.expanded(2)))return;
    const auto kind=s.instrument;
    const auto box=s.meter.toFloat();
    g.setColour(Colour(0x5cffffff));g.fillRoundedRectangle(box.translated(0,1),3);
    g.setColour(Colour(0xff080a0c));g.fillRoundedRectangle(box,3);
    g.setColour(Colour(0xff151616));g.fillRoundedRectangle(box.reduced(2),2);
    auto r=box.withBottom(float(s.readout().getY())).reduced(4,4);
    if(kind<=I::blueArc){arc(g,r,kind,id,value,scale);return;}
    const float x=r.getX(),y=r.getY(),w=r.getWidth(),h=r.getHeight();
    const bool two=kind==I::hold, lamps=two || kind==I::dots || id==14 || id==10;
    const int count=two?2:id==6?6:id==10?10:id==13?8:id==14?5:id==15?10:id==17?12:
                    lamps?8:kind==I::columns?7:kind==I::ruby?18:24;
    const bool vertical=kind==I::columns;
    const float slot=(vertical?h:w)/float(count);
    const auto tint=Colour(id==10?0xffff6057:id==14?0xffffe8b6:kind==I::amber?0xffffad43:0xff66de8e);
    for(int i=0;i<count;++i) {
        const float fraction=float(i)/float(count);
        const bool peak=two?i==1:fraction>=.91f;
        const bool lit=two?value>(i?.96f:.16f):value>fraction;
        const auto colour=peak?Colour(0xffff482d):fraction>=.75f?Colour(0xffffc64b):
                          kind==I::ruby || kind==I::ice || kind==I::dots?phosphor(kind):tint;
        const auto glass=lit?colour:colour.darker(2.65f);
        if(lamps) {
            const float d=juce::jmin(two?16.f:12.f,slot*.76f,h*.53f);
            auto lens=Box(d,d).withCentre({x+(i+.5f)*slot,y+h*(two?.32f:.39f)});
            g.setColour(juce::Colours::black);g.fillEllipse(lens.expanded(1.2f));
            g.setGradientFill({glass.brighter(.28f),lens.getTopLeft(),glass.darker(.44f),lens.getBottomRight(),false});
            g.fillEllipse(lens);
            g.setColour(Colour(0x88ffffff));g.fillEllipse(lens.getX()+d*.24f,lens.getY()+d*.16f,d*.28f,d*.2f);
        } else {
            g.setColour(glass);
            if(vertical)g.fillRect(x+w*.31f,y+(count-1-i)*slot,w*.38f,slot-1.f);
            else g.fillRect(x+slot*i+1,y+h*.21f,slot-1.45f,h*(kind==I::ruby?.38f:.45f));
        }
    }
    g.setColour(Colour(0xffd5ccb0));g.setFont(juce::FontOptions(10.f,juce::Font::bold));
    if(vertical) {
        g.drawText("LO",r.withWidth(w*.28f).toNearestInt(),juce::Justification::bottomRight);
        g.drawText("HI",r.withTrimmedLeft(w*.72f).toNearestInt(),juce::Justification::topLeft);
    } else if(two) {
        g.drawText("SIG",r.withWidth(w*.5f).toNearestInt(),juce::Justification::centredBottom);
        g.drawText("PEAK",r.withTrimmedLeft(w*.5f).toNearestInt(),juce::Justification::centredBottom);
    } else {
        for(int i=0;i<=20;++i) {
            const int px=juce::roundToInt(x+2+(w-4)*float(i)/20.f);
            g.drawVerticalLine(px,y+h*.76f,y+h*(i%5==0?.96f:.86f));
        }
    }
}
}
