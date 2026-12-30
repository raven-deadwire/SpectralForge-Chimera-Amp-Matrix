#pragma once
#include <juce_graphics/juce_graphics.h>
#include <cmath>

namespace spectralforge::outboard::metal
{
using Colour = juce::Colour;
using Rect = juce::Rectangle<float>;

// The main and auxiliary instruments share one reading. On Blue Channel
// the selector feeds both the moving coil and the faster-looking LED scale.
struct Dial
{
    explicit Dial(Rect b,int model)
        : pivot(b.getCentreX(),b.getBottom()-b.getHeight()*(model==7?.19f:.14f)),
          spread(model==7?1.09f:model==1?.99f:model==3?.83f:.90f),
          radius(juce::jmin(b.getHeight()*(model==7?.55f:.63f),
                            (b.getWidth()*.5f-20.f)/std::sin(spread))) {}
    juce::Point<float> at(float t,float length=1.f) const
    {
        return pivot.getPointOnCircumference(radius*length,(2*t-1.f)*spread);
    }
    juce::Point<float> pivot;
    float spread,radius;
};

inline void instrument(juce::Graphics& g,Rect b,int id,float value)
{
    const bool dark=id==0 || id==3 || id==5;
    const bool oval=id==7, arch=id==2;
    const bool reduction=id==0 || id==4 || id==5;
    const Dial dial(b,id);
    if(value>=0)
    {
        const juce::Line<float> pointer(dial.pivot,dial.at(value,1.07f));
        g.setColour(Colour(0x52000000));
        g.drawLine({pointer.getStart().translated(1,1),pointer.getEnd().translated(1,1)},2.5f);
        g.setColour(Colour(id==5?0xfff5ede1:dark || oval?0xffff623c:0xff281b14));
        g.drawLine(pointer,1.9f);
        const auto hub=Rect(10,10).withCentre(dial.pivot);
        g.setColour(Colour(0xff15171a));g.fillEllipse(hub);
        g.setColour(Colour(0xffae9b7e));g.drawEllipse(hub,.9f);
        return;
    }

    const auto glass=b.reduced(id==1?10.f:7.f);
    auto shape=[&](Rect r){
        if(oval){g.fillEllipse(r);return;}
        if(arch){
            juce::Path p;
            p.addRoundedRectangle(r.getX(),r.getY(),r.getWidth(),r.getHeight(),34.f,32.f,true,true,false,false);
            g.fillPath(p);
        }else g.fillRoundedRectangle(r,id==3?13.f:id==0 || id==5?2.f:5.f);
    };
    const bool polished=oval || id==3;
    juce::ColourGradient rim(Colour(polished?0xff787066:0xff08090a),b.getTopLeft(),
                              Colour(polished?0xffcabda5:0xff37383a),b.getBottomLeft(),false);
    if(polished){
        rim.addColour(.15,Colour(id==3?0xfff9c66e:0xfffafaf6));
        rim.addColour(.77,Colour(0xff413e3a));
    }
    g.setGradientFill(rim);shape(b);
    g.setColour(Colour(0xff0c0e12));shape(glass.expanded(2.f));
    const juce::uint32 paper[]={0xff383331,0xffffedbd,0xfffff6d9,0xff2d282b,0xfff1f5f0,0xff252b32,0,0xfffffff3,0xffffe89a};
    const Colour centre(paper[id]);
    juce::ColourGradient wash(centre,glass.getCentre(),centre.darker(.95f),glass.getTopLeft(),true);
    wash.addColour(.74,centre.darker(.11f));
    g.setGradientFill(wash);shape(glass);
    const Colour ink(id==0 || id==3?0xffffcf82:dark?0xfffaf8ec:0xff272321);
    const Colour warning(dark?0xffff7851:0xffb62d19);
    const int divisions=id==3?32:id==1?30:20;
    for(int i=0;i<=divisions;++i)
    {
        const float p=float(i)/divisions;
        const bool major=i%(id==3?4:5)==0;
        g.setColour((reduction?p<=.25f:p>.78f)?warning:ink);
        g.drawLine({dial.at(p),dial.at(p,major?.83f:.92f)},major?1.8f:1.f);
        if(i>0){
            const float prev=float(i-1)/divisions;
            g.drawLine({dial.at(prev),dial.at(p)},id==0?2.f:1.f);
            if(id==1 || id==2 || id==3)
                g.drawLine({dial.at(prev,.79f),dial.at(p,.79f)},id==3?2.2f:.75f);
        }
        // Do not print a fixed dB scale over selectable GR / VU / input meters.
        if(major && (reduction || id==7)){
            g.setFont(juce::FontOptions(10.5f,juce::Font::bold));
            const int label=reduction?20-i:(i-20)*3;
            g.drawText(juce::String(label),Rect(22,12).withCentre(dial.at(p,1.f+8.f/dial.radius)),
                       juce::Justification::centred);
        }
    }
    g.setColour(ink);g.setFont(juce::FontOptions(id==1?16.f:12.f,juce::Font::bold));
    const auto legend=reduction?"GR":id==3?"LEVEL":id==7 || id==8?"dBFS":"VU / GR";
    g.drawText(legend,Rect(63,18).withCentre(dial.at(.5f,.41f)),juce::Justification::centred);
    g.setColour(Colour(0x18ffffff));
    g.fillRoundedRectangle(glass.reduced(oval || arch?26.f:4.f,4.f).withHeight(glass.getHeight()*.32f),7.f);
}

struct Ladder
{
    int count;
    juce::uint32 phosphor;
    bool jewels;
};
inline Ladder ladder(int id)
{
    switch(id)
    {
        case 6:return {6,0xffffad50,true};
        case 8:return {12,0xff6aff84,false};
        case 9:return {7,0xff8cf056,false};
        case 10:return {8,0xffff6639,true};
        case 11:return {2,0xff80f992,true};
        case 12:return {24,0xff7ee372,false};
        case 13:return {8,0xffffb756,true};
        case 14:return {5,0xffffdf9b,true};
        case 15:return {10,0xff3deb89,false};
        case 16:return {2,0xff70fe70,true};
        default:return {12,0xfff7995e,false};
    }
}

// A negative value requests the unlit lens layer for the casework cache.
// All LED thresholds use the same -60 ... 0 dBFS span as the live readout.
inline void segments(juce::Graphics& g,Rect box,int id,float value)
{
    const auto spec=ladder(id);
    const bool vertical=id==9 || id==8;
    const bool pair=spec.count==2;
    const bool live=value>=0;
    if(!live){
        g.setColour(Colour(0x5cffffff));g.fillRoundedRectangle(box.translated(0,1),4.f);
        g.setColour(Colour(0xff0c1011));g.fillRoundedRectangle(box,4.f);
        g.setColour(Colour(0xff343536));g.drawRoundedRectangle(box.reduced(2),2.f,1.f);
        g.setFont(juce::FontOptions(10.5f,juce::Font::bold));
    }
    const auto track=box.reduced(6,5);
    const float step=(vertical?track.getHeight():track.getWidth())/spec.count;
    for(int i=0;i<spec.count;++i)
    {
        const bool last=i==spec.count-1;
        const int db=pair?(last?-3:-54):juce::roundToInt(-60.f+57.f*i/(spec.count-1));
        if(live && (value<=0 || value*60.f<db+60))continue;
        const auto hue=Colour(last?0xffff4336:db>=-12?0xffffc141:spec.phosphor);
        const float cx=vertical?track.getX()+track.getWidth()*.28f:track.getX()+(i+.5f)*step;
        const float cy=vertical?track.getBottom()-(i+.5f)*step:track.getY()+track.getHeight()*.32f;
        const float d=juce::jmin(13.f,step*.71f,track.getHeight()*.56f);
        const auto led=(spec.jewels?Rect(d,d):
                        vertical?Rect(track.getWidth()*.49f,step*.72f):
                        Rect(step*.73f,track.getHeight()*.51f)).withCentre({cx,cy});
        const auto lens=[&](Rect r){
            if(spec.jewels)g.fillEllipse(r);else g.fillRoundedRectangle(r,1.f);
        };
        if(live){
            g.setColour(hue.withAlpha(.14f));lens(led.expanded(2.f));
        }
        g.setColour(live?hue:hue.withAlpha(.19f));lens(led);
        if(spec.jewels){
            g.setColour(Colour(live?0xbaffffff:0x4affffff));
            g.fillEllipse(cx-d*.25f,cy-d*.29f,d*.31f,d*.25f);
        }
        if(live || !(pair || i==0 || last || i==spec.count/2 || (id==9 && i%2==0)))continue;
        const auto label=pair?juce::String(last?"PEAK":"SIG"):juce::String(db);
        g.setColour(Colour(0xffd8d6ca));
        const auto p=vertical?juce::Point<float>(track.getRight()-9,cy):
            juce::Point<float>(juce::jlimit(track.getX()+6,track.getRight()-6,cx),track.getBottom()-4);
        g.drawText(label,Rect(pair?35.f:21.f,11.f).withCentre(p),juce::Justification::centred);
    }
}

inline void gauge(juce::Graphics& g,Rect b,int id,float value=-1.f)
{
    if(b.isEmpty())return;
    if(id==8){
        segments(g,b.removeFromRight(49),id,value);
        b.removeFromRight(6);
    }
    if(id<=5 || id==7 || id==8)instrument(g,b,id,value);
    else segments(g,b,id,value);
}
}
