#pragma once
#include "PedalGeometry.h"

namespace spectralforge::pedalStudio::fuzzPanels {
using Colour=juce::Colour;
using Rect=juce::Rectangle<float>;
using Graphics=juce::Graphics;

// Ink, rolled edges and fixed mounting hardware. The active components are
// drawn separately from exactly the same Layout, including at host zoom.
inline void legend(Graphics& g,const char* text,Rect r,float height,Colour ink) {
    g.setColour(ink);g.setFont(juce::FontOptions(height,juce::Font::bold));
    g.drawFittedText(text,r.toNearestInt(),juce::Justification::centred,1,.6f);
}
inline void ports(Graphics& g,Rect r,float y,Colour ink) {
    const Graphics::ScopedSaveState save(g);
    g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi));
    legend(g,"OUTPUT",{-y-18,r.getX()+5,36,10},8,ink);
    legend(g,"INPUT",{-y-18,r.getRight()-15,36,10},8,ink);
}
inline void rail(Graphics& g,float x,float y,float w,float h) {
    juce::ColourGradient cast(Colour(0x72453625),x,y,Colour(0x871b1512),x,y+h,false);
    cast.addColour(.42,Colour(0xbefff7e6));cast.addColour(.76,Colour(0x0dfff2e5));
    g.setGradientFill(cast);g.fillRect(x,y,w,h);
}
inline void compact(Graphics& g,const Layout& l,Rect r,int model) {
    const auto ink=print(model);
    const bool dual=model==29;
    const float hinge=dual?99.f:84.f;
    auto well=r.reduced(4).withBottom(hinge);
    g.setColour(Colour(0xa5fff9d6));g.drawRoundedRectangle(well.translated(0,1),3,1.4f);
    g.setColour(Colour(0x56362812));g.drawRoundedRectangle(well,3,1.2f);
    rail(g,r.getX()+3,hinge,r.getWidth()-6,4);
    const auto pad=l.foot.toFloat();
    g.setColour(Colour(0x85201d16));g.drawRoundedRectangle(pad.expanded(1),4,1.5f);
    for(float x:{r.getX()+4,r.getRight()-4})rail(g,x-2.2f,hinge-2,4.4f,12);
    legend(g,"OUTPUT",{44,hinge+7,33,10},8,ink);
    legend(g,"INPUT",{125,hinge+7,30,10},8,ink);
    if(!dual)legend(g,"CHECK",{83,9,34,8},7,ink);
    else {
        g.setColour(ink.withAlpha(.64f));
        for(float y:{13.f,54.f})g.drawRoundedRectangle(42,y,76,42,4,.8f);
        g.drawLine(119,13,119,95,1);
    }
}
inline void paint(Graphics& g,int model,const Layout& l,Rect top) {
    const Graphics::ScopedSaveState save(g);
    const auto ink=print(model),accent=enamel(design(model).accent);
    const auto x=top.getX(),right=top.getRight(),y=top.getY();
    const auto art=l.art.toFloat(),name=l.name.toFloat();
    switch(model) {
        case 16: {
            g.setColour(ink);g.drawRoundedRectangle(17,10,166,60,9,1.4f);
            legend(g,"AMPLIFIER",{24,10,40,9},7,ink);
            legend(g,"INPUT",{135,10,40,9},7,ink);
            g.setColour(accent);g.fillRect(17,70,166,3);g.fillRect(17,96,166,3);
            g.setColour(ink);g.fillRoundedRectangle(17,101,166,120,10);
            // The pale semicircle carries the raven inside its red keyline.
            const Graphics::ScopedSaveState circle(g);
            g.reduceClipRegion(juce::Rectangle<int>(17,96,166,129));
            g.setColour(Colour(0xfff7f2e6));g.fillEllipse(41,64,118,119);
            g.setColour(accent);g.drawEllipse(44,67,112,113,2.2f);
            rail(g,x+5,225,top.getWidth()-10,3);break;
        }
        case 18: {
            // Granular, hammered metal; stable under repeated face-cache creation.
            juce::Random grain(1845);
            for(int i=0;i<2500;++i) {
                float px=48+104*grain.nextFloat(),py=14+196*grain.nextFloat();
                g.setColour(Colour(0x28fffbe5));g.fillEllipse(px,py+.55f,1.9f,1.6f);
                g.setColour(Colour(0x321d1b19));g.fillEllipse(px,py,1.9f,1.6f);
            }
            rail(g,x+9,106,top.getWidth()-18,4);
            legend(g,"P R O F E S S I O N A L",{52,110,96,11},9,ink);
            for(float pin:{72.f,128.f}) {
                g.setColour(ink);g.fillRoundedRectangle(pin-10,9,20,6,3);
                g.setColour(Colour(0xff8f928f));g.fillEllipse(pin-6,10,12,2.2f);
            }
            break;
        }
        case 19:case 20: {
            const bool wool=model==19;
            g.setColour(wool?Colour(0x66463b2d):Colour(0xff52c586));
            g.drawRoundedRectangle(top.reduced(4.5f),5,1.6f);
            if(wool) {
                g.setColour(accent.withAlpha(.72f));g.fillEllipse(15,121,52,44);
                g.setColour(Colour(0xff168597));
                for(float d:{0.f,4.f,8.f}) {
                    juce::Path wave;wave.startNewSubPath(65+d,121);
                    wave.quadraticTo(72+d,127,64+d,133);g.strokePath(wave,juce::PathStrokeType(1.6f));
                }
                legend(g,"FUZZ",{152,143,32,16},11,Colour(0xff07532c));
            } else {
                // Blistered colour blocks and factory stacks behind the twin serpents.
                g.setColour(Colour(0xff101718));
                for(int i=0;i<7;++i) {
                    const float u=121.f+float(i)*9.f, h=i==4?36.f:(i%3==0?19.f:24.f);
                    g.fillRect(u,164.f-h,8.f,h);
                }
                g.setColour(Colour(0xfff6ab32));g.fillRoundedRectangle(158,149,7,12,1);
                g.setColour(accent);g.fillRoundedRectangle(168,146,8,15,1);
                g.setColour(Colour(0xff131c1c));g.fillRoundedRectangle(name,4);
            }
            break;
        }
        case 21:
            g.setColour(ink);g.drawRoundedRectangle(top.reduced(8,10),6,1.6f);
            for(float xx:{x+5,right-13}) {
                g.setColour(enamel(design(model).enamel));g.fillRect(xx,116.f,8.f,37.f);
            }
            ports(g,top.expanded(2,0),134,ink);legend(g,"TRUE BYPASS",{60,204,80,11},8,ink);break;
        case 22: {
            g.setColour(Colour(0xff2f3235));g.fillRect(x+5,y+6,top.getWidth()-10,4.f);
            g.setColour(ink);g.drawRect(10,68,180,109,2);
            legend(g,"TREBLE BOOSTER",{20,91,105,8},8,ink);
            legend(g,"GUITAR",{131,153,46,11},9,ink);
            juce::Path nut;nut.addPolygon({154,133},6,17,.35f);
            g.setGradientFill({Colour(0xff716559),144,123,Colour(0xfffef7e4),160,145,false});
            g.fillPath(nut);g.setColour(ink);g.strokePath(nut,juce::PathStrokeType(.9f));
            g.fillEllipse(142,121,24,24);g.setColour(Colour(0xffc7bfb0));g.drawEllipse(145,124,18,18,1.3f);
            for(int i=0;i<5;++i) {
                const float v=86+float(i)*4;
                g.setColour(ink.withAlpha(.5f));g.drawLine(126,v,182,v-13,1.f);
            }
            break;
        }
        case 23:case 28:
            // Matching castings and centre-line switchgear on the M-series.
            g.setColour(ink);g.drawRoundedRectangle(art.expanded(1),5,2);
            ports(g,top,115,ink);break;
        case 24:
            g.setColour(ink);g.drawRoundedRectangle(top.reduced(6),4,1.1f);
            legend(g,"9-18 V",{78,31,44,8},7,ink);ports(g,top,141,ink);
            g.setColour(Colour(0xff40444c));g.fillRoundedRectangle(64,179,72,29,3);
            g.setColour(Colour(0xff151519));g.drawRoundedRectangle(64,179,72,29,3,1);break;
        case 25:
            g.setColour(Colour(0xff191819));g.fillRoundedRectangle(54,31,92,147,5);
            g.fillRoundedRectangle(67,179,66,35,2);
            g.setColour(accent);g.drawRect(name,2);ports(g,top.expanded(3.5f,0),121,Colour(0xff181718));
            legend(g,"9 V",{78,18,44,11},9,Colour(0xff181718));break;
        case 26:case 29:
            compact(g,l,top,model);break;
        case 27:
            for(int i=0;i<3;++i) {
                const auto r=l.controls[size_t(i)].area.toFloat();
                juce::Path arc;arc.addCentredArc(r.getCentreX(),r.getY()+19,20,20,0,-2.32f,2.32f,true);
                g.setColour(ink);g.strokePath(arc,juce::PathStrokeType(1.3f));
            }
            legend(g,"V2",{126,96,21,13},10,accent);break;
        case 42:
            // Gloss black-on-black twin lightning forms frame the tiger.
            for(float xx:{55.f,124.f}) {
                juce::Path bolt;bolt.startNewSubPath(xx,78);bolt.lineTo(xx+27,78);
                bolt.lineTo(xx+14,110);bolt.quadraticTo(xx+48,117,xx-2,171);
                bolt.quadraticTo(xx+24,114,xx-3,132);bolt.lineTo(xx+12,89);bolt.lineTo(xx,89);
                bolt.closeSubPath();g.setColour(Colour(0xff070609));g.fillPath(bolt);
                g.setColour(Colour(0x554d5159));g.strokePath(bolt,juce::PathStrokeType(.9f));
            }
            legend(g,"9 V",{80,14,40,10},9,Colour(0xff8c8987));break;
        default:break;
    }
}
} // namespace spectralforge::pedalStudio::fuzzPanels
