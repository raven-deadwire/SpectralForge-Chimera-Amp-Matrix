#pragma once
#include "PedalGeometry.h"
#include <cmath>

namespace spectralforge::pedalStudio::drivePanels {
using G=juce::Graphics;
using R=juce::Rectangle<float>;
using C=juce::Colour;
using Gradient=juce::ColourGradient;

inline R disc(float x,float y,float radius) {
    return {x-radius,y-radius,2*radius,2*radius};
}
inline Gradient bolt(float left,float right) {
    Gradient steel(C(0xff5e6063),left,0,C(0xff332c28),right,0,false);
    steel.addColour(.3,C(0xfffff4e7));steel.addColour(.79,C(0xffa1a09b));
    return steel;
}

inline void lettering(G& g,const char* legend,R area,float size,C c) {
    g.setColour(c);
    g.setFont(juce::FontOptions(size,juce::Font::bold));
    g.drawFittedText(legend,area.toNearestInt(),juce::Justification::centred,1,.6f);
}

inline void squarePad(G& g,R bounds,bool pressed,bool hover) {
    const G::ScopedSaveState save(g);
    const auto seat=bounds.reduced(1.6f);
    const float x=seat.getX(),y=seat.getY();
    g.setColour(C(0xb107140d));g.fillRoundedRectangle(bounds,4);
    Gradient rim(C(0xfffaeedc),x,y,C(0xff79634c),seat.getRight(),seat.getBottom(),false);
    rim.addColour(.32,C(0xffb5aa93));rim.addColour(.65,C(0xffeee3cc));
    g.setGradientFill(rim);g.fillRoundedRectangle(seat,3);
    g.setColour(C(0xff18191a));g.fillRoundedRectangle(seat.reduced(4.f),2.4f);
    const auto key=seat.reduced(5.5f).translated(0,pressed?1.f:-1.f);
    g.setColour(C(0xff6d624f));g.fillRoundedRectangle(key.translated(0,2),2);
    g.setGradientFill({C(pressed?0xffa59782:0xffefebdd),x,y,C(0xffb7b4a7),x,key.getBottom(),false});
    g.fillRoundedRectangle(key,2);
    g.setColour(C(hover?0xffffcd78:0x8ffffae1));g.drawRoundedRectangle(key,2,1.2f);
    g.setColour(C(0x19514738));
    for(float yy=key.getY()+2;yy<key.getBottom()-1;yy+=1.3f)
        g.drawLine(key.getX()+2,yy,key.getRight()-2,yy,.4f);
}

// The binding remains a two-position control. The bass DI uses recessed
// pushbuttons, while the envelope filters have coloured, rocking paddles.
inline void slider(G& g,R bounds,int model,int index,bool enabled,bool hover) {
    const G::ScopedSaveState save(g);
    const auto x=bounds.getCentreX(),y=bounds.getCentreY();
    if(model==4) {
        const auto d=juce::jmin(bounds.getWidth(),bounds.getHeight())*.37f;
        g.setColour(C(0xff080909));g.fillEllipse(disc(x,y,d+1));
        const auto cap=disc(x,y+(enabled?0.f:-1.7f),d*.86f);
        g.setGradientFill({C(enabled?0xffdcac38:0xff77777b),x,cap.getY(),C(0xff222123),x,cap.getBottom(),false});
        g.fillEllipse(cap);
        g.setColour(C(hover?0xffffcd78:0xff9e9788));g.drawEllipse(cap,.8f);
        return;
    }
    const auto key=bounds.reduced(bounds.getWidth()*.19f,bounds.getHeight()*.18f);
    const C resin(index==3?0xff91d0f1:0xff8d8d88);
    g.setColour(C(0xff08080a));g.fillRoundedRectangle(key.expanded(2),2);
    const auto a=enabled?key.getX():key.getRight(),b=enabled?key.getRight():key.getX();
    Gradient wrap(resin.brighter(.44f),a,y,resin.darker(.85f),b,y,false);
    wrap.addColour(.44,resin);wrap.addColour(.49,resin.darker(.55f));wrap.addColour(.55,resin);
    g.setGradientFill(wrap);g.fillRoundedRectangle(key,1.1f);
    g.setColour(C(hover?0xfff9c973:0xfff5f5f2));g.drawLine(a,key.getY(),a,key.getBottom(),1.4f);
    g.fillEllipse(disc(b+(enabled?4.f:-4.f),y,1.6f));
}

// Unlit lenses and glass are part of the chassis. reduction() lights them
// from the gain reduction the pedal applies.
inline float lensX(int i,bool compact) {return 100.f+(compact?5.f:10.f)*(float(i)-4.5f);}
inline void lenses(G& g,float y,bool compact) {
    if(compact) {
        g.setColour(C(0xff0e1316));g.fillRoundedRectangle(73,y-3.8f,54,7.6f,2);
        lettering(g,"20    10     5     3    1",{73,y-12,54,8},5.7f,C(0xff16171a));
        lettering(g,"REDUCTION",{74,y+4,52,8},6.f,C(0xff16171a));
    }
    for(int i=0;i<10;++i) {
        const auto x=lensX(i,compact);
        const auto lens=disc(x,y,compact?1.7f:3.3f);
        g.setColour(C(0xff202023));g.fillEllipse(lens);
        g.setGradientFill({C(compact?0xff465449:0xff9a8663),x,lens.getY(),C(0xff231f1a),x,lens.getBottom(),false});
        g.fillEllipse(lens.reduced(.45f));
        g.setColour(C(0x9afff9de));g.fillEllipse(disc(x-.6f,y-.9f,.52f));
    }
}

inline void meter(G& g,float x) {
    const R glass{x-17.f,88,34,27};
    g.setColour(C(0xff11141e));g.fillRoundedRectangle(glass.expanded(2.5f),2);
    g.setGradientFill({C(0xffad9d7f),x,88,C(0xfffff6c9),x,114,false});g.fillRect(glass);
    for(int i=-7;i<=7;++i) {
        const auto angle=float(i)*.092f;
        const float r=i%3==0?19.f:21.f;
        g.setColour(C(i>3?0xffa23921:0xff252224));
        g.drawLine(x+r*std::sin(angle),115-r*std::cos(angle),
                   x+23*std::sin(angle),115-23*std::cos(angle),.8f);
    }
    lettering(g,"GR",{x-10,99,20,10},7.5f,C(0xff332b23));
    g.setColour(C(0x40ffffff));g.fillRect(glass.withHeight(9));
    g.setColour(C(0xff171720));g.fillEllipse(disc(x,115,4));
}

// Steps from right to left follow the printed 1, 3, 5, 10 and 20 dB.
inline int reductionSteps(float db) noexcept {
    int lit=0;for(float step:{1.f,2.f,3.f,4.f,5.f,7.f,10.f,13.f,16.f,20.f})lit+=db>=step;
    return lit;
}
// A needle rests at the start of the red zone and falls in proportion to the
// gain, like the scale of a VU meter.
inline float reductionAngle(float db) noexcept {
    return -.736f+1.012f*std::pow(10.f,-juce::jlimit(0.f,60.f,db)/20.f);
}
inline bool hasReductionMeter(int model) noexcept {return model==6 || model==9 || model==10;}
inline juce::Rectangle<int> reductionArea(int model) noexcept {
    if(model==6)return {72,20,56,10};
    if(model==9)return {49,137,102,10};
    return model==10?juce::Rectangle<int>{12,85,176,36}:juce::Rectangle<int>{};
}
// Smallest change worth a repaint: one lens, or about a third of a pixel.
inline int reductionKey(int model,float db) noexcept {
    return model==10?juce::roundToInt(70.f*reductionAngle(db)):hasReductionMeter(model)?reductionSteps(db):0;
}
inline void reduction(G& g,int model,float db) {
    if(model==10) {
        for(float x:{32.f,168.f}) {
            const float angle=reductionAngle(db);
            g.setColour(C(0xff3c3121));
            g.drawLine(x+4*std::sin(angle),115-4*std::cos(angle),x+21*std::sin(angle),115-21*std::cos(angle),.95f);
        }
        return;
    }
    if(!hasReductionMeter(model))return;
    const bool compact=model==6;
    for(int i=0,lit=reductionSteps(db);i<lit;++i) {
        const auto lens=disc(lensX(9-i,compact),compact?25.f:142.f,compact?1.7f:3.3f);
        g.setColour(C(0x50ff4a30));g.fillEllipse(lens.expanded(compact?.9f:1.6f));
        g.setColour(C(0xffff4a30));g.fillEllipse(lens);
        g.setColour(C(0xffffd0b8));g.fillEllipse(lens.reduced(compact?.9f:1.9f));
    }
}

inline void paint(G& g,int model,const Layout& l,R top) {
    const G::ScopedSaveState save(g);
    const auto ink=print(model);
    const auto left=top.getX(),right=top.getRight();
    const auto plinth=l.art.toFloat();
    const C darkInk(0xff101116),ivory(0xfffcf5e3);
    const auto portText=[&](float y) {
        for(bool input:{false,true}) {
            const G::ScopedSaveState turn(g);
            const float x=input?right-9:left+9;
            g.addTransform(juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi*(input?1.f:-1.f),x,y));
            lettering(g,input?"INPUT":"OUTPUT",{x-17,y-4,34,8},7.f,ink);
        }
    };
    switch(model) {
        case 1: {
            // A low folded step, then the white pinline around the green deck.
            Gradient fold(C(0x50d8ffc3),100,90,C(0x73001b13),100,105,false);
            fold.addColour(.2,C(0x760c5631));fold.addColour(.86,C(0x5913382b));
            g.setGradientFill(fold);g.fillRect(left,90.f,top.getWidth(),15.f);
            g.setColour(C(0x71e5ffde));g.drawLine(left+4,106,right-4,106,1.4f);
            g.setColour(ink);g.drawRoundedRectangle(44,110,112,114,2,1.9f);
            for(float x:{44.f,156.f}) {
                g.setColour(enamel(design(1).enamel));g.fillRect(x-4,113.f,8.f,37.f);
            }
            portText(131);
            break;
        }
        case 2: {
            // Hand-polished perimeter and the four high shoulders of the casting.
            const auto face=top.reduced(9,6);
            g.setColour(C(0x90522909));g.drawRoundedRectangle(face,3,1.1f);
            g.setColour(C(0xbbfff0a1));g.drawRoundedRectangle(face.translated(.6f,.9f),3,1.2f);
            for(float x:{left+8.f,right-8.f})for(float y:{top.getY()+7.f,top.getBottom()-7.f}) {
                g.setGradientFill({C(0xfffce49e),x-4,y-2,C(0xff976122),x+4,y+3,false});
                g.fillRoundedRectangle(x-4,y-4,8,8,1.3f);
            }
            g.setColour(ink);g.drawLine(110,136,170,136,.8f);
            break;
        }
        case 3: {
            for(float x:{left+4,right-5}) {
                g.setGradientFill({C(0xff555557),x-4,22,C(0xff050404),x+4,22,false});
                g.fillRect(x-4,top.getY(),8.f,top.getHeight());
            }
            g.setColour(ink);g.drawRect(22.f,21.f,156.f,15.f,.85f);
            for(float x:{74.f,126.f})g.drawLine(x,21,x,36,.9f);
            for(int k=0;k<3;++k) {
                const float x=float(l.controls[size_t(k)].area.getCentreX());
                lettering(g,k==0?"DISTORTION":k==1?"FILTER":"VOLUME",{x-25,22,50,13},7.8f,ink);
                juce::Path arc;arc.addCentredArc(x,58,24,22,0,-2.35f,2.35f,true);
                g.strokePath(arc,juce::PathStrokeType(.84f));
            }
            g.drawRect(l.name.toFloat().expanded(2),1.6f);
            g.setColour(C(0x60000000));g.fillRect(left+8,219.f,top.getWidth()-16,7.f);
            break;
        }
        case 4: {
            // Gold routing diagram, omitting the phantom and jack pads.
            g.setColour(ink);
            juce::Path route;route.startNewSubPath(12,96);route.lineTo(52,96);route.lineTo(52,102);
            route.startNewSubPath(29,96);route.lineTo(29,102);route.startNewSubPath(139,124);
            route.lineTo(185,124);route.startNewSubPath(139,113);route.lineTo(139,124);
            route.startNewSubPath(68,135);route.lineTo(147,135);route.lineTo(147,140);route.lineTo(189,140);
            g.strokePath(route,juce::PathStrokeType(1.25f));
            lettering(g,"BASS DRIVER",{67,168,72,11},8.f,ink);
            lettering(g,"INPUT",{147,102,39,12},8.f,ink);
            break;
        }
        case 5: {
            // Pale machined rim around a single, flush black faceplate.
            const auto bezel=top.reduced(3.8f);
            g.setColour(C(0xffedece7));g.drawRoundedRectangle(bezel,6,4.6f);
            g.setColour(C(0xff9a9b9e));g.drawRoundedRectangle(bezel.reduced(2.7f),4,1.f);
            g.setColour(ink);g.drawLine(53,145,147,145,.8f);
            lettering(g,"OUTPUT",{44,161,32,11},7.5f,ink);
            lettering(g,"INPUT",{124,161,32,11},7.5f,ink);
            lettering(g,"9V DC",{122,201,32,11},7.5f,ink);
            break;
        }
        case 6:case 7:case 14: {
            // The illustrated die stamp replaces the maker's lozenge.
            g.setColour(ink);g.drawRoundedRectangle(plinth.expanded(3,.7f),7,1.75f);
            g.setColour(ink.withAlpha(.45f));g.drawRoundedRectangle(plinth.expanded(5,2.1f),8,.7f);
            portText(121);
            if(model==6) {
                lenses(g,25,true);
                lettering(g,"4   8  12  20",{80,41,40,10},6.f,ink);
            }
            if(model==14) {
                juce::Random glitter(8214);
                for(int i=0;i<1900;++i) {
                    g.setColour(C(i%2?0x4ed991dc:0x50e6d8ac));
                    g.fillEllipse(45+glitter.nextFloat()*110,15+glitter.nextFloat()*207,.78f,.78f);
                }
            }
            break;
        }
        case 8: {
            for(float x:{46.f,154.f}) {
                g.setColour(C(0x2c413011));g.fillRoundedRectangle(x-18,106,36,43,4);
                g.setColour(ink);g.drawRoundedRectangle(x-18,106,36,43,4,.85f);
            }
            for(float x:{88.f,99.f,110.f}) {
                juce::Path diamond;diamond.addQuadrilateral(x,89,x+10,116,x,143,x-10,116);
                g.setColour(C(0x8a1c3451));g.strokePath(diamond,juce::PathStrokeType(1.7f));
            }
            lettering(g,"ON",{54,186,24,12},8.f,ink);lettering(g,"OFF",{123,186,26,12},8.f,ink);
            break;
        }
        case 9: {
            // Brushed aluminium, black screen-printed control island.
            for(float y=9;y<top.getBottom()-3;y+=1.6f) {
                g.setColour(C(0x23dedfdf));g.drawLine(left+4,y,right-4,y,.77f);
            }
            g.setColour(darkInk);g.fillRoundedRectangle(40,17,120,118,5);
            g.setColour(ink);g.drawRoundedRectangle(41.6f,18.6f,116.8f,114.8f,4,.8f);
            g.drawLine(47,68,153,68,.7f);
            lenses(g,142,false);
            g.setColour(darkInk);g.fillRoundedRectangle(plinth.expanded(6,.2f),13.f);
            lettering(g,"AMP",{49,7,27,9},6.f,darkInk);lettering(g,"9V DC",{80,7,40,9},6.f,darkInk);
            lettering(g,"INSTR",{124,7,28,9},6.f,darkInk);
            break;
        }
        case 10: {
            for(float x:{7.f,193.f}) {
                g.setColour(C(0x933f4355));g.fillRect(x-6,65.f,12.f,106.f);
                for(float y:{74.f,162.f}) {
                    g.setColour(darkInk);g.fillRoundedRectangle(x-4,y-2,8,4,2);
                    g.setGradientFill(bolt(x-2,x+2));g.fillEllipse(disc(x,y,2));
                }
                meter(g,x<100?32.f:168.f);
            }
            g.setColour(C(0x7a0e1018));g.fillRoundedRectangle(51,85,98,43,3);
            g.setColour(ink);g.drawRoundedRectangle(51,85,98,43,3,.8f);
            lettering(g,"LEFT",{17,119,29,9},6.f,ink);lettering(g,"RIGHT",{154,119,29,9},6.f,ink);
            break;
        }
        case 11: {
            const auto face=top.reduced(5);
            g.setColour(darkInk);g.fillRoundedRectangle(face,5);
            g.setColour(C(0xffdfdfda));g.drawRoundedRectangle(face,5,.85f);
            lettering(g,"LP BP HP MIX",{10,44,30,9},5.5f,ivory);
            lettering(g,"UP  DN",{40,44,30,9},6.f,ivory);lettering(g,"HI  LO",{70,44,30,9},6.f,ivory);
            lettering(g,"OFF  ON",{160,44,30,9},6.f,ivory);
            for(int i=0;i<4;++i) {
                juce::Path flourish;
                flourish.startNewSubPath(127,181-float(i)*9);
                flourish.cubicTo(173,193-float(i)*11,127,110,181,139+float(i)*8);
                g.setColour(C(i%2?0xffb3d836:0xffbc217c));g.strokePath(flourish,juce::PathStrokeType(5.f));
            }
            lettering(g,"ENVELOPE FILTER",{119,122,66,10},7.5f,ivory);
            break;
        }
        case 12:case 13: {
            const auto panel=top.reduced(6).withBottom(157);
            const C lacquer(model==12?0xff153d85:0xff17395d);
            g.setGradientFill({lacquer.brighter(.55f),53,18,lacquer,95,147,false});
            g.fillRoundedRectangle(panel,10);
            g.setColour(C(0xff0e1115));g.fillRoundedRectangle(panel.withLeft(97).withTop(59),9);
            g.setColour(C(0xff152129));g.drawRoundedRectangle(panel,10,1.f);
            lettering(g,"LP    BP    HP",{48,9,40,9},6.f,ink);
            lettering(g,"LO",{100,69,14,9},6.f,ink);lettering(g,"HI",{148,69,14,9},6.f,ink);
            lettering(g,"DN",{100,110,14,9},6.f,ink);lettering(g,"UP",{148,110,14,9},6.f,ink);
            const auto bevel=l.name.toFloat().expanded(10,.5f);
            g.setGradientFill({C(0xff34353a),100,159,C(0xff131317),100,178,false});
            g.fillRect(bevel);
            g.setColour(ivory);g.drawLine(left+3,179,right-3,179,1.3f);
            for(float x:{left+10,right-10})for(float y:{83.f,201.f}) {
                g.setGradientFill(bolt(x-3,x+3));g.fillEllipse(disc(x,y,3));
                g.setColour(darkInk);g.drawLine(x-1.6f,y+1,x+1.6f,y-1,.8f);
            }
            break;
        }
        default:break;
    }
}
} // namespace spectralforge::pedalStudio::drivePanels
