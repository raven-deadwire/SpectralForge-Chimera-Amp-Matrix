#pragma once
#include <juce_graphics/juce_graphics.h>
#include "EffectLettering.h"

namespace spectralforge::postLettering {
using Box=juce::Rectangle<float>;
using Colour=juce::Colour;
using Text=juce::String;

// The two Hall models use red instrument readouts instead of printed names.
inline juce::Path hallDisplay(bool segmented) {
    juce::Path shape;
    if(!segmented) {
        juce::GlyphArrangement glyphs;
        const auto font=juce::FontOptions(juce::Font::getDefaultMonospacedFontName(),80.f,juce::Font::bold);
        glyphs.addLineOfText(juce::Font(font.withKerningFactor(.105f)),"HALL PRIME",0,0);
        glyphs.createPath(shape);
        return shape;
    }
    juce::Path skeleton;
    float x=0;
    for(auto c:Text("HALL 224")) {
        const auto start=[&](float a,float b){skeleton.startNewSubPath(x+a,b);};
        const auto line=[&](float a,float b){skeleton.lineTo(x+a,b);};
        float width=10;
        switch(c) {
            case 'A':start(0,14);line(4,0);line(6,0);line(10,14);start(2,9);line(8,9);break;
            case 'H':start(0,0);line(0,14);start(0,7);line(10,7);start(10,0);line(10,14);break;
            case 'L':start(0,0);line(0,14);line(9,14);width=9;break;
            case '2':start(0,0);line(7,0);line(10,2);line(10,5);line(7,7);line(3,7);line(0,9);line(0,14);line(10,14);break;
            case '4':start(0,0);line(0,8);line(10,8);start(9,0);line(9,14);break;
            default:width=4;break;
        }
        x+=width+4.7f+14.f*.105f;
    }
    using Stroke=juce::PathStrokeType;
    Stroke(1.85f,Stroke::beveled,Stroke::butt).createStrokedPath(shape,skeleton);
    return shape;
}

inline Box inset(Box b,float width,float height) {
    return b.withSizeKeepingCentre(b.getWidth()*width,b.getHeight()*height);
}

struct Stamp {
    juce::Graphics& g;
    Box area;
    Text name;
    Colour ink;
    void word(Box b,Colour colour) const {
        if(b.isEmpty() || name.isEmpty() || effectLettering::draw(g,b,name,colour))return;
        g.setColour(colour);
        g.setFont(juce::FontOptions(b.getHeight(),juce::Font::bold));
        g.drawFittedText(name,b.toNearestInt(),juce::Justification::centred,1);
    }
    void full(float width=1.f,float height=1.f) const {word(inset(area,width,height),ink);}
    // Both inks follow the same complete outline, including connecting strokes.
    void pair(float divide,Colour accent) const {
        const auto b=inset(area,.96f,.96f);
        word(b,ink);
        juce::Graphics::ScopedSaveState save(g);
        if(g.reduceClipRegion(b.withTrimmedLeft(b.getWidth()*divide).toNearestInt()))
            word(b,accent);
    }
    void badge(Colour ground) const {
        g.setColour(ground);g.fillRoundedRectangle(area,2);
        word(area.reduced(3,1),Colour(ground.getBrightness()>.65f?0xff17171c:0xfffff8eb));
    }
    void tail(Colour accent) const {
        const auto b=inset(area,.90f,.90f);
        const float x=b.getX(),y=b.getBottom(),w=b.getWidth(),h=b.getHeight();
        juce::Path stroke;
        stroke.startNewSubPath(x,y);
        stroke.quadraticTo(x+w*.35f,y-h*.20f,x+w,y-h*.10f);
        stroke.quadraticTo(x+w*.18f,y-h*.06f,x,y+h*.03f);
        stroke.closeSubPath();g.setColour(accent);g.fillPath(stroke);
    }
    void flourish(Colour accent) const {
        word(area.withTrimmedBottom(area.getHeight()*.15f),ink);
        tail(accent);
    }
    void rails(Colour accent,float width,bool diamond=false) const {
        const float y=area.getCentreY(),run=(1.f-width)*.5f*area.getWidth()-5;
        const float left=area.getX(),right=area.getRight();
        g.setColour(accent);
        for(bool start:{true,false}){
            const float x=start?left:right,dir=start?1.f:-1.f;
            g.drawLine(x,y,x+dir*run,y,1.3f);
            if(diamond){
                juce::Path p;p.addPolygon({x+dir*run,y},4,3.3f);g.fillPath(p);
            }
        }
    }
};
} // namespace spectralforge::postLettering
