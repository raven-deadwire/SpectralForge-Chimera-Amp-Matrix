#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace spectralforge::studioSurface {
using Colour=juce::Colour;
using Rect=juce::Rectangle<float>;
inline const Colour ink{0xfff4ead5},legend{0xffcfc2ad},gold{0xffeec886},edge{0xff705c42};

// These views can be reparented. Resolve the active canvas at paint time so
// the mixer, detached panels and older editor retain their own finishes.
inline bool enabled(const juce::Component& component) {
    static const juce::Identifier key{"chimeraStudio"};
    for(auto* c=&component;c!=nullptr;c=c->getParentComponent())
        if(const auto* value=c->getProperties().getVarPointer(key))return bool(*value);
    return false;
}

inline void screw(juce::Graphics& g,float x,float y) {
    g.setColour(Colour(0xff080706));g.fillEllipse(x-3.7f,y-3.3f,7.4f,7.4f);
    g.setGradientFill({Colour(0xfff3dfbd),x-2,y-2,Colour(0xff44382b),x+1,y+2,false});
    g.fillEllipse(x-3,y-3,6,6);
    g.setColour(Colour(0xff201a13));g.drawLine(x-1.6f,y+1.2f,x+1.6f,y-1.2f,1.2f);
}

// The broad reflection stays fixed relative to the housing on partial
// repaints. Fine brushing only crosses exposed metal outside the displays.
inline void plate(juce::Graphics& g,Rect r,bool outer=false) {
    if(r.getWidth()<10 || r.getHeight()<10 || !g.clipRegionIntersects(r.getSmallestIntegerContainer()))return;
    const float radius=outer?0.f:4.f;
    juce::ColourGradient finish(Colour(0xff333131),r.getTopLeft(),Colour(0xff111113),r.getBottomLeft(),false);
    finish.addColour(.13,Colour(0xff252526));
    finish.addColour(.54,Colour(0xff19191b));
    finish.addColour(.95,Colour(0xff171719));
    g.setGradientFill(finish);
    if(outer)g.fillRect(r);else g.fillRoundedRectangle(r,radius);
    const auto clip=g.getClipBounds().getIntersection(r.toNearestInt());
    const int start=juce::roundToInt(r.getY())+3;
    for(int y=start+3*juce::jmax(0,(clip.getY()-start)/3);y<clip.getBottom() && y<r.getBottom()-2;y+=3) {
        g.setColour(Colour(y%5==0?0x07ffefd0:0x14050403));
        g.drawHorizontalLine(y,r.getX()+3,r.getRight()-3);
    }
    g.setColour(Colour(0xff090809));g.drawRoundedRectangle(r.reduced(.5f),radius,1.f);
    g.setGradientFill({Colour(0xffb09266),r.getTopLeft(),Colour(0xff493c2e),r.getBottomRight(),false});
    g.drawRoundedRectangle(r.reduced(1.5f),radius,1.f);
    g.setColour(Colour(0x4bffebc6));
    g.drawHorizontalLine(juce::roundToInt(r.getY()+2),r.getX()+6,r.getRight()-6);
    if(outer && r.getWidth()>160 && r.getHeight()>80) {
        for(float x:{r.getX()+6.5f,r.getRight()-6.5f}) {
            screw(g,x,r.getY()+10);
            screw(g,x,r.getBottom()-10);
        }
    }
}

// Keep the existing text layout and light/dark legend choice of each control.
// Record keeps its live red state and CREATIVE tiles retain their model stripe.
inline void button(juce::Graphics& g,juce::Button& b,bool over,bool down) {
    const auto r=b.getLocalBounds().toFloat().reduced(.65f);
    if(r.isEmpty())return;
    const auto id=b.getComponentID();
    const bool on=b.getToggleState(),record=on && id.endsWith("Capture");
    const bool pale=on && b.findColour(juce::TextButton::textColourOnId).getPerceivedBrightness()<.5f;
    const auto top=Colour(record?0xffd9644c:pale?0xfff0d5a4:on?0xff856236:0xff343334);
    const auto bottom=Colour(record?0xff8d241b:pale?0xffbb8c4c:on?0xff4b321b:0xff161618);
    const auto lift=[&](Colour c) {
        if(!b.isEnabled())return c.interpolatedWith(Colour(0xff1d1d1e),.55f);
        return down?c.darker(.15f):over?c.brighter(.12f):c;
    };
    g.setGradientFill({lift(top),r.getTopLeft(),lift(bottom),r.getBottomLeft(),false});
    g.fillRoundedRectangle(r,3.f);
    g.setColour(b.hasKeyboardFocus(true)?ink:on || over?gold:Colour(0xff625849));
    g.drawRoundedRectangle(r,3.f,b.hasKeyboardFocus(true)?1.5f:1.f);
    if(r.getWidth()>12) {
        g.setColour(Colour(0x35fff5e6));
        g.drawHorizontalLine(2,r.getX()+4,r.getRight()-4);
    }
    if(id.contains("creativeTile")) {
        g.setColour(b.findColour(juce::TextButton::buttonOnColourId));
        g.fillRoundedRectangle(r.getX()+5,r.getY()+5,3.f,juce::jmax(1.f,r.getHeight()-10),1.5f);
    }
}

inline void menu(juce::Graphics& g,juce::ComboBox& box,bool down) {
    const auto r=box.getLocalBounds().toFloat().reduced(.5f);
    g.setGradientFill({Colour(0xff111012),r.getTopLeft(),Colour(0xff242325),r.getBottomLeft(),false});
    g.fillRoundedRectangle(r,3);
    g.setColour(down || box.isMouseOver(true) || box.hasKeyboardFocus(true)?gold:edge);
    g.drawRoundedRectangle(r,3.f,1.f);
    const float x=r.getRight()-(box.getWidth()<90?9.5f:14.5f),y=r.getCentreY();
    juce::Path arrow;arrow.startNewSubPath(x-4,y-2);arrow.lineTo(x,y+2);arrow.lineTo(x+4,y-2);
    g.setColour(gold.withAlpha(box.isEnabled()?.94f:.35f));g.strokePath(arrow,juce::PathStrokeType(1.5f));
}
} // namespace spectralforge::studioSurface
