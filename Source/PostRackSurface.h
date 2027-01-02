#pragma once
#include "PostHardwareLook.h"
#include "PostRackChassis.h"
#include "PostFaceLettering.h"
#include "PostOutboardFaces.h"
#include "PostMotionFaces.h"
#include "PostStripMeter.h"
#include "HardwareArtwork.h"

namespace spectralforge::postHardware {
inline constexpr int faceX=276;
inline StripBox meter(int x,int y,int family,int model) {
    return stripFor(family,model).meter.translated(x,y);
}
inline StripBox syncBounds(int x,int y,int model) {
    return stripFor(1,model).sync().translated(x,y);
}

namespace silkscreen {
using G=juce::Graphics;
using C=juce::Colour;
using Box=juce::Rectangle<float>;
inline void trim(G& g,int id,const Strip& s,C ink) {
    const auto group=[&](int first,int last,C tint,float radius=2) {
        const auto r=s.cells[size_t(first)].getUnion(s.cells[size_t(last)]).toFloat().expanded(2,0);
        g.setColour(tint.withAlpha(.105f));g.fillRoundedRectangle(r,radius);
        g.setColour(tint.withAlpha(.52f));g.drawRoundedRectangle(r,radius,1);
    };
    const auto rule=[&](int x,int w,C tint) {
        g.setColour(tint);
        for(int y:{5,stripHeight-7})g.fillRect(x,y,w,2);
    };
    const auto pin=[&](int x,C tint) {
        g.setColour(tint);g.fillRect(x,9,1,stripHeight-18);
    };
    auto logo=s.title;
    const auto across=[&](C c){rule(logo.getX(),logo.getWidth(),c);};
    const C gold(0xffdab276),black(0xff141518),red(0xffc7332a),blue(0xff22529d),sea(0xff6fd2c2);
    switch(id) {
        case 0: pin(588,blue);break;
        case 1: group(2,3,C(0xffddd3bc));pin(619,gold);across(gold);break;
        case 2: across(C(0xff842a22));pin(672,black);break;
        case 3: group(0,2,ink);pin(601,gold);break;
        case 4: group(0,3,sea);across(sea);break;
        case 5: group(0,1,ink);group(2,3,ink);pin(440,gold);break;
        case 6: pin(236,C(0xffe7dfcd));group(1,1,ink);across(red);break;
        case 7: pin(679,ink.withAlpha(.5f));break;
        case 8: group(0,1,C(0xfff3ce46));pin(226,gold);pin(510,gold);across(C(0xffecc348));break;
        case 9: group(2,3,ink);pin(170,C(0xffea9655));break;
        case 10: pin(199,gold);pin(470,gold);group(2,2,gold);break;
        case 11: group(2,3,ink);across(ink.withAlpha(.46f));break;
        case 12: group(0,1,ink);group(2,3,ink);pin(628,gold);break;
        case 13: group(3,4,ink);pin(359,red);break;
        case 14: group(0,1,ink,9);group(3,4,ink,9);break;
        case 15: group(3,4,sea);pin(368,sea);break;
        case 16: group(0,3,C(0xffbce6ed));pin(603,gold);break;
        case 17: group(0,1,gold);group(2,3,gold);break;
        case 18:
            g.setColour(C(0xff22272c));g.fillRoundedRectangle(225.f,2.f,307.f,stripHeight-4.f,5.f);
            group(0,1,ink,5);pin(540,ink);break;
        case 19: {
            across(C(0xffbb2928));
            for(int j=0;j<4;++j) {
                g.setColour(C(j==3?0xffd34628:j==2?0xffe6ad3b:0xffe9dcc4));
                g.fillRect(390,13+j*19,11,13);
            }
            break;
        }
        case 20: across(C(0xffec581b));pin(233,red);break;
        case 21: group(1,2,C(0xff95deb2));across(C(0xff88e699));break;
        case 22: group(0,1,ink);across(C(0xff9cebe0));break;
        case 23: pin(205,red);across(black);break;
        case 24: {
            for(int i=0;i<7;++i) {
                g.setColour(C(0xff1a0f0a));
                for(float x:{33.f,815.f})g.fillRoundedRectangle(x,10.f+i*12,16.f,6.f,1);
            }
            across(gold);break;
        }
        case 25: group(2,2,C(0xffe17a45));across(C(0xffd34834));break;
        case 26: case 35: {
            // Narrow wood cheeks terminate inside the steel mounting ears.
            for(int start:{28,821})for(int i=0;i<15;++i) {
                g.setColour(C(0xff965029).darker(.24f*(1+std::sin(i*1.91f))));
                g.drawVerticalLine(start+i,2,stripHeight-2);
            }
            if(id==26)group(1,2,ink);
            else across(gold);
            break;
        }
        case 27: group(1,2,C(0xff9fabb5));pin(193,red);across(red);break;
        case 28: across(C(0xff7ed498));group(1,2,C(0xff83dfa0));break;
        case 29: across(C(0xffad2d26));pin(337,red);break;
        case 30: group(1,2,ink);pin(340,C(0xffaf935e));break;
        case 31: group(1,2,C(0xfffcc4d9),12);across(C(0xfff4b3bb));break;
        case 32: group(0,1,ink);across(C(0xff382545));break;
        case 33: pin(206,black);group(1,2,ink);break;
        case 34: group(0,2,C(0xffc2bcaf),1);pin(232,red);break;
        case 36: group(1,2,ink);pin(165,red);break;
        case 37: group(1,2,C(0xffc8a3fd));across(C(0xffb394e2));break;
        case 38: group(0,2,C(0xffe1e4d1));pin(207,red);break;
        default: break;
    }
}

inline void logo(G& g,int family,int model,Box plate,C ink) {
    if(!g.clipRegionIntersects(plate.getSmallestIntegerContainer().expanded(2)))return;
    const auto id=faceID(family,model);
    if(id==34 || id==36) {
        static const auto segmented=postLettering::hallDisplay(true),raster=postLettering::hallDisplay(false);
        const auto& path=id==34?segmented:raster;
        g.setColour(C(0xff190e0e));g.fillRoundedRectangle(plate,3);
        const auto b=plate.reduced(10,7);
        g.setColour(C(0xffff5942));g.fillPath(path,path.getTransformToScaleToFit(b,false));
        if(id==36) {
            g.setColour(C(0x82170e0e));
            for(float y=b.getY();y<b.getBottom();y+=3)g.drawHorizontalLine(juce::roundToInt(y),b.getX(),b.getRight());
        }
        return;
    }
    const auto label=juce::String::fromUTF8(outboardFamily(family)?postNativeModel(family-7,model).name:effectFamilyMenuName(family,model));
    const postLettering::Stamp mark{g,plate,label,ink};
    switch(id) {
        case 0:mark.imprint(C(0xff183c62));break;
        case 2:mark.word(plate,C(0xff832729));break;
        case 4:mark.word(plate,C(0xffaceaf4));break;
        case 6:mark.pair(.38f,C(0xfff1b28a));break;
        case 7:g.setColour(ink.withAlpha(.55f));g.drawEllipse(plate.expanded(2,3),1.f);mark.full(.82f,.86f);break;
        case 8:mark.pair(.42f,C(0xffffd441));break;
        case 9:mark.imprint(C(0xfff2ac62));break;
        case 12:mark.imprint(C(0xffe3e0d7));break;
        case 24:mark.word(plate,C(0xfff5d5a1));break;
        default:mark.full();break;
    }
}
}

// Chassis and components deliberately share the same placement data. The
// readouts are updated only from the selected live processor bank.
inline void rack(juce::Graphics& g,juce::Rectangle<float> r,int family,int model,float amount,const char* scale=nullptr) {
    using C=juce::Colour;
    const auto native=outboardFamily(family);
    model=juce::jlimit(0,(native?postNativeModelsPerSection:effectSelectableCount(family))-1,model);
    const auto id=faceID(family,model);
    const auto s=stripFor(family,model);
    const juce::Graphics::ScopedSaveState saved(g);
    g.setOrigin(r.getPosition().roundToInt());
    g.reduceClipRegion(0,0,int(r.getWidth()),int(r.getHeight()));
    if(!s.meter.contains(g.getClipBounds())) {
        C base,ink;
        if(native) {
            const auto face=outboard::layout(family-7,model);
            base=face.finish;ink=face.ink;
        } else {
            const auto face=postMotion::plan(family,model);
            base=C(face.finish);ink=C(face.ink);
        }
        chassis(g,r.withZeroOrigin(),base);
        silkscreen::trim(g,id,s,ink);
        silkscreen::logo(g,family,model,s.title.toFloat(),ink);
    }
    const float db=juce::Decibels::gainToDecibels(amount,-60.f);
    stripMeter::paint(g,s,id,native?amount:juce::jlimit(0.f,1.f,(db+60.f)/60.f),scale);
    if(!native && g.clipRegionIntersects(s.meter)) {
        g.setColour(stripMeter::phosphor(s.instrument));g.setFont(juce::FontOptions(11.5f,juce::Font::bold));
        g.drawText(juce::String(db,1)+" dBFS",
                   s.readout(),juce::Justification::centred);
    }
}

inline void layoutMotion(juce::Slider& control,juce::Label& label,int family,int model,int index,int x,int y) {
    model=juce::jlimit(0,effectSelectableCount(family)-1,model);
    const auto column=postMotion::compactPosition(family,model,index);
    auto r=stripFor(family,model).cells[size_t(column)].translated(x+faceX,y);
    label.setBounds(r.removeFromTop(18));control.setBounds(r);
}

inline void styleMotion(juce::Slider& slider,juce::Label& label,int family,int model,int index) {
    const auto face=postMotion::plan(family,model);
    const auto id=faceID(family,model);
    const auto ink=juce::Colour(id==18 && index!=2?0xfffff4dbu:face.ink);
    slider.getProperties().set("rackFader",id==34);
    slider.getProperties().set("postDial",true);
    slider.getProperties().set("knobStyle",postMotion::style(face));
    slider.getProperties().set("brightFace",ink.getBrightness()<.55f);
    slider.setColour(juce::Slider::textBoxTextColourId,juce::Colour(id==27 || id==38?0xffff806b:0xfff5e9d5));
    slider.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff101315));
    label.setFont(juce::FontOptions(12.f,juce::Font::bold));
    label.setColour(juce::Label::textColourId,ink);
    label.setColour(juce::Label::backgroundColourId,juce::Colours::transparentBlack);
}
}
