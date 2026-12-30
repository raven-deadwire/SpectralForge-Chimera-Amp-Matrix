#pragma once
#include <juce_graphics/juce_graphics.h>

namespace spectralforge::postHardware {
inline void mountingScrew(juce::Graphics& g,juce::Point<float> centre,float diameter,bool reverse) {
    using C=juce::Colour;
    auto rim=juce::Rectangle<float>(diameter,diameter).withCentre(centre);
    g.setColour(C(0xff090b0d));g.fillEllipse(rim.expanded(.13f*diameter));
    g.setGradientFill({C(0xffdfd9c9),rim.getTopLeft(),C(0xff484a4d),rim.getBottomLeft(),false});
    g.fillEllipse(rim);
    g.setGradientFill({C(0xff8b8a82),rim.getTopRight(),C(0xff242528),rim.getBottomLeft(),false});
    g.fillEllipse(rim.reduced(.09f*diameter));
    juce::Path head;head.addPolygon(centre,6,diameter*.245f,reverse?.2f:.6f);
    g.setColour(C(0xff111315));g.fillPath(head);
}

inline constexpr int holesPerRail=4;
inline float railWidth(juce::Rectangle<float> r) {
    return juce::jmin(r.getWidth()*.037f,r.getHeight()*.27f);
}
inline float mountingY(juce::Rectangle<float> r,int index) {
    const float inset=juce::jmin(railWidth(r)*.73f,r.getHeight()*.153f);
    return r.getY()+inset+(r.getHeight()-2*inset)*float(index)/float(holesPerRail-1);
}

// Shared enclosure for every POST unit and its shallow rack strip. The
// artwork stays behind live controls and never owns a pointer hit region.
inline void chassis(juce::Graphics& g,juce::Rectangle<float> r,juce::Colour base) {
    using C=juce::Colour;
    juce::Graphics::ScopedSaveState scope(g);
    if(r.isEmpty())return;
    const auto h=r.getHeight();
    const auto ear=railWidth(r);
    const auto radius=juce::jmin(4.f,ear*.22f);
    juce::ColourGradient metal(base.brighter(.22f),r.getTopLeft(),base.darker(.44f),r.getBottomLeft(),false);
    metal.addColour(.035,base.brighter(.08f));metal.addColour(.34,base);metal.addColour(.94,base.darker(.22f));
    g.setGradientFill(metal);g.fillRoundedRectangle(r,radius);
    // A few faint, uneven horizontal tool marks catch the light.
    for(int i=2;i<int(h)-2;i+=3) {
        g.setColour(C(i%4==0?0x0bffffff:0x0c000000));
        g.drawHorizontalLine(juce::roundToInt(r.getY())+i,r.getX()+ear,r.getRight()-ear);
    }
    for(bool right:{false,true}) {
        const auto bracket=right?r.withLeft(r.getRight()-ear):r.withWidth(ear);
        g.setGradientFill({C(0xff484949),bracket.getTopLeft(),C(0xff1b1c1f),bracket.getBottomLeft(),false});
        g.fillRoundedRectangle(bracket,radius);
        const float edge=right?bracket.getX():bracket.getRight();
        g.setColour(C(0x99000000));g.drawLine(edge,r.getY()+1,edge,r.getBottom()-1,1.4f);
        g.setColour(C(0x38ffffff));g.drawLine(edge+1,r.getY()+1,edge+1,r.getBottom()-1,.85f);
        for(int i=0;i<holesPerRail;++i)
            mountingScrew(g,{bracket.getCentreX(),mountingY(r,i)},ear*.48f,(i%2!=0)!=right);
    }
    g.setColour(C(0x33000000));g.drawRoundedRectangle(r.reduced(.5f),radius,1);
    g.setColour(C(0x4afff7ec));g.drawLine(r.getX()+radius,r.getY()+1,r.getRight()-radius,r.getY()+1,1);
    g.setColour(C(0x80000000));g.drawLine(r.getX()+radius,r.getBottom()-1,r.getRight()-radius,r.getBottom()-1,1);
}
}
