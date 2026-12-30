#pragma once
#include "EffectSelectionCatalog.h"
#include "PedalStudioHardware.h"
#include "PostFaceLettering.h"
#include "PostRackChassis.h"

namespace spectralforge::postMotion {
using G=juce::Graphics;
using R=juce::Rectangle<int>;
using F=juce::Rectangle<float>;
using C=juce::Colour;
using U=juce::uint32;

// The same mounting holes, printing strip and power switch stay put across
// the three time-based families. Each cell is a live NativeControlView.
struct Plan {
    int family{},model{};
    R body{0,0,700,200},title{38,9,175,38},power{598,13,64,30},lamp{568,18,20,20};
    std::array<R,9> cells{};
    U finish{},ink=0xfffff6e5;
    int count() const {return family==2?9:family==1?4:3;}
    bool stepped(int i) const {return (family==1 && i==3)||(family==2 && i==8);}
    bool fader(int i) const {return family==2 && model==1 && i<6;}
};

inline Plan plan(int family,int model) {
    Plan p;p.family=family;p.model=model;
    p.finish=modelInfo(family,model).colour;
    // DECAY, SIZE, DAMPING, MIX, PRE-DELAY, LOW CUT, TONE, WIDTH, FREEZE.
    // The six faders of Hall 224 stay on the same axes as the rotaries.
    const int count=p.count(),pitch=family==2?69:family==1?156:208;
    const int width=juce::jmin(120,pitch-3);
    const int first=p.body.getCentreX()-(count-1)*pitch/2;
    for(int i=0;i<count;++i)
        p.cells[size_t(i)]={first+pitch*i-width/2,61,width,105};
    return p;
}

// The overview shows the primary trio in the same left-to-right order.
inline int compactPosition(int,int,int index) {return index;}
inline int style(const Plan& p) {
    if(p.family==1)return p.model==3?2:p.model==1?1:0;
    if(p.family==2)return p.model==3?2:p.model==2?1:0;
    return p.model==6?3:p.model==8?2:0;
}

inline void nameplate(G& g,const Plan& p) {
    const auto area=p.title.toFloat();
    if(!g.clipRegionIntersects(p.title))return;
    if(p.family==2 && (p.model==1 || p.model==3)) {
        // Preserve both original Hall readouts in the common nameplate.
        static const auto segmented=postLettering::hallDisplay(true),raster=postLettering::hallDisplay(false);
        const auto& readout=p.model==1?segmented:raster;
        const auto b=area.reduced(13,9);
        g.setColour(C(0xff190e0e));g.fillRoundedRectangle(area,3);
        g.setColour(C(0x52fff2ce));g.drawRoundedRectangle(area,3,1);
        g.setColour(C(0x54ff351f));g.fillPath(readout,readout.getTransformToScaleToFit(b.expanded(1.5f),false));
        g.setColour(C(0xffff654e));g.fillPath(readout,readout.getTransformToScaleToFit(b,false));
        if(p.model==3) {
            g.setColour(C(0x96160d0c));
            for(float y=b.getY()+1;y<b.getBottom();y+=3)
                g.drawHorizontalLine(juce::roundToInt(y),b.getX(),b.getRight());
        }
        return;
    }
    const auto name=juce::String::fromUTF8(effectFamilyMenuName(p.family,p.model));
    postLettering::Stamp{g,area,name,C(p.ink)}.full();
}

// The etched motif identifies the family. It never represents a live meter.
inline void engraving(G& g,const Plan& p) {
    const float y=28;
    juce::Path lines;
    if(p.family==10) {
        for(int wave=0;wave<2;++wave) {
            const float a=wave==0?9.f:-9.f;
            lines.startNewSubPath(259,y);
            for(int i=0;i<4;++i) {
                const float x=259+i*16.f,dy=i%2?a:-a;
                lines.cubicTo(x+5,y+dy,x+11,y+dy,x+16,y);
            }
        }
    } else if(p.family==1) {
        for(int i=0;i<6;++i) {
            const float x=262+i*11.f,h=11.f-i*1.65f;
            lines.startNewSubPath(x-4,y);lines.lineTo(x-1,y);
            lines.lineTo(x,y-h);lines.lineTo(x+1,y+h*.75f);lines.lineTo(x+3,y);
        }
    } else {
        for(int i=0;i<8;++i)lines.addEllipse(260.f+i*6.5f,y-10.f+i,18.f,20.f-2*i);
    }
    g.setColour(C(p.ink).withAlpha(.8f));g.strokePath(lines,juce::PathStrokeType(1.3f));
    g.setFont(juce::Font(juce::FontOptions(13.f,juce::Font::bold).withKerningFactor(.12f)));
    g.drawText(modelFamilies[size_t(p.family)].category,R(338,13,163,30),juce::Justification::centredLeft);
}

inline void plate(G& g,const Plan& p) {
    const G::ScopedSaveState save(g);
    postHardware::chassis(g,p.body.toFloat(),C(p.finish));
    g.setColour(C(0x4606080a));g.fillRect(27,3,646,50);
    g.setColour(C(0x2706090c));g.fillRect(27,54,646,141);
    g.setColour(C(0x8fffead2));g.drawHorizontalLine(53,28,672);
    nameplate(g,p);engraving(g,p);
    // The end stops follow the controls rather than the window size.
    const auto group=[&](int first,int end,const char* label) {
        const int pitch=p.cells[1].getCentreX()-p.cells[0].getCentreX();
        const int x=p.cells[size_t(first)].getCentreX()-pitch/2;
        const int w=pitch*(end-first);
        g.setColour(C(p.ink).withAlpha(.36f));
        if(first)g.drawVerticalLine(x,64,187);
        g.drawHorizontalLine(175,float(x+9),float(x+w-9));
        g.setColour(C(p.ink).withAlpha(.9f));g.setFont(juce::FontOptions(11.f,juce::Font::bold));
        g.drawText(label,R(x,176,w,16),juce::Justification::centred);
    };
    if(p.family==10){group(0,2,"MOTION");group(2,3,"BLEND");}
    else if(p.family==1){group(0,2,"REPEATS");group(2,3,"BLEND");group(3,4,"CLOCK");}
    else {group(0,4,"REVERB");group(4,8,"COLOUR");group(8,9,"HOLD");}
    g.setColour(C(p.ink));g.setFont(juce::FontOptions(11.5f,juce::Font::bold));
    g.drawText("POWER",R(503,13,58,30),juce::Justification::centredRight);
}

struct PowerButton final : juce::Button {
    PowerButton():juce::Button("Bypass") {
        setTooltip("ON / OFF");setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void paintButton(G& g,bool hover,bool down) override {
        auto r=getLocalBounds().toFloat();
        g.setColour(C(0xff0b0b0c));g.fillRoundedRectangle(r,3);
        g.setColour(C(hover||hasKeyboardFocus(true)?0xffffce85:0xffa49d90));
        g.drawRoundedRectangle(r.reduced(.5f),3,1);
        auto cap=r.reduced(2.5f);
        if(down || getToggleState())cap.removeFromTop(2);
        const auto top=C(getToggleState()?0xffaa4d38:0xff525358);
        g.setGradientFill({top,cap.getTopLeft(),top.darker(.9f),cap.getBottomLeft(),false});
        g.fillRoundedRectangle(cap,2);
        g.setColour(C(0xfffff8e8));g.setFont(juce::FontOptions(13.f,juce::Font::bold));
        g.drawText(getToggleState()?"ON":"OFF",cap,juce::Justification::centred);
    }
};
} // namespace spectralforge::postMotion
