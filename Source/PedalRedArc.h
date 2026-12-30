#pragma once
#include "PedalGeometry.h"
#include <cmath>

namespace spectralforge::pedalStudio::redArc {
using Colour=juce::Colour;
using Graphics=juce::Graphics;
using Rect=juce::Rectangle<float>;
using Gradient=juce::ColourGradient;

// Physical order follows the two banks on the pitch shifter. Presets and
// automation use the original order (bend, harmony, detune). Never sort IDs.
inline constexpr std::array<const char*,21> legends{{
    "2 OCT UP","1 OCT UP","5TH UP","4TH UP","2ND DN","4TH DN","5TH DN","1 OCT DN","2 OCT DN","DIVE BOMB",
    "2 / 3 UP","b3 / 3 UP","3 / 4 UP","4 / 5 UP","5 / 6 UP","5 / 7 UP","4 / 3 DN","5 / 4 DN","OCT D/U","SHALLOW","DEEP"
}};
inline Rect key(int id) {
    if(id>=19)return {id==19?182.f:255.f,153.f,41.f,14.f};
    if(id>=10)return {182.f,29.f+float(18-id)*12.25f,41.f,12.25f};
    return {255.f,29.f+float(id)*12.25f,41.f,12.25f};
}
inline int settingAt(Bounds face,juce::Point<int> p) {
    if(!face.contains(p))return -1;
    const auto q=p-face.getPosition();
    const juce::Point<float> local{310.f*float(q.x)/float(face.getWidth()),370.f*float(q.y)/float(face.getHeight())};
    for(int i=0;i<int(legends.size());++i)if(key(i).contains(local))return i;
    return -1;
}
inline void type(Graphics& g,Rect r,const juce::String& text,float height,Colour ink) {
    g.setColour(ink);g.setFont(juce::FontOptions(height,juce::Font::bold));
    g.drawFittedText(text,r.getSmallestIntegerContainer(),juce::Justification::centred,1,.5f);
}
inline void title(Graphics& g,Rect area,const juce::String& name) {
    auto font=juce::Font(juce::FontOptions(area.getHeight()*1.04f,juce::Font::bold|juce::Font::italic));
    const auto w=juce::GlyphArrangement::getStringWidth(font,name);
    g.setFont(font.withHorizontalScale((area.getWidth()-5.f)/juce::jmax(1.f,w)));
    for(int dy:{2,1,0}) {
        g.setColour(Colour(dy==2?0xff240709:dy?0xff6f0b0b:0xffffeee4));
        g.drawText(name,area.translated(0,float(dy)),juce::Justification::centred,false);
    }
}
inline Rect lens(int id) {
    const auto box=key(id);
    const float x=(id<10 || id==20)?box.getRight()-5.2f:box.getX()+5.2f;
    return {x-3.f,box.getCentreY()-3.f,6.f,6.f};
}
inline void transform(Graphics& g,Rect face) {
    g.addTransform(juce::AffineTransform::scale(face.getWidth()/310.f,face.getHeight()/370.f)
                   .translated(face.getX(),face.getY()));
}
inline void selected(Graphics& g,Bounds face,int id) {
    if(!juce::isPositiveAndBelow(id,int(legends.size())))return;
    const Graphics::ScopedSaveState saved(g);
    transform(g,face.toFloat());
    const auto r=lens(id);
    g.setColour(Colour(0xffffaf73));g.drawRoundedRectangle(key(id).reduced(.5f,1.f),5.f,1.2f);
    Gradient glow(Colour(0xffff9a40),r.getCentreX(),r.getCentreY(),Colour(0x00ff1902),r.getCentreX()+10,r.getCentreY(),true);
    glow.addColour(.42,Colour(0xcfff2206));g.setGradientFill(glow);g.fillEllipse(r.expanded(7));
    g.setColour(Colour(0xffff471a));g.fillEllipse(r.expanded(.7f));
    g.setColour(Colour(0xfffff8c8));g.fillEllipse(r.reduced(.8f));
}
inline void deck(Graphics& g,const Layout& l) {
    const Graphics::ScopedSaveState saved(g);
    transform(g,l.body.toFloat());
    const Colour white(0xfffdf5eb),black(0xff191920);
    // Raised casting, slanted return, then the flat lower switch shelf.
    Gradient red(Colour(0xfff33c34),2,0,Colour(0xffba1218),306,367,false);
    red.addColour(.28,Colour(0xffe52622));red.addColour(.74,Colour(0xffcc171e));
    g.setGradientFill(red);g.fillRoundedRectangle(2,2,306,361,3);
    juce::Random grain(511);
    for(int i=0;i<4800;++i) {
        const float x=4+grain.nextFloat()*302,y=4+grain.nextFloat()*356;
        g.setColour(i%2?Colour(0x15080000):Colour(0x18ffcab8));g.fillRect(x,y,.92f,.85f);
    }
    g.setColour(Colour(0x6dffbfab));g.drawRoundedRectangle(3,3,304,359,3,.9f);
    Gradient fold(Colour(0x00a50006),0,211,Colour(0x00ff6e5c),0,258,false);
    fold.addColour(.13,Colour(0x53ff8b74));fold.addColour(.68,Colour(0xae70020a));
    fold.addColour(.84,Colour(0x82990706));g.setGradientFill(fold);g.fillRect(4,211,302,47);
    g.setGradientFill({Colour(0x99150000),167,0,Colour(0x00150000),193,0,false});
    g.fillRect(167,4,26,358);
    for(const auto p:std::array<juce::Point<float>,5>{{{9,91},{9,326},{301,91},{300,326},{194,10}}}) {
        g.setGradientFill({Colour(0xff591512),p.x,p.y-4,Colour(0xfffd6555),p.x,p.y+5,false});
        g.fillEllipse(p.x-5,p.y-5,10,10);g.setColour(black);g.fillEllipse(p.x-4,p.y-4,8,8);
        g.setColour(Colour(0xff797980));g.drawLine(p.x-2.5f,p.y+1.5f,p.x+2.5f,p.y-1.5f,1.2f);
    }
    const Rect legend{180,16,118,153};
    g.setColour(Colour(0xff730407));g.fillRoundedRectangle(legend.expanded(1.f),4);
    g.setColour(black);g.fillRoundedRectangle(legend,3);
    g.setColour(white);g.fillRoundedRectangle(180,16,59,152,3);
    g.fillRect(181,152,116,16);g.fillRect(237,17,2,139);
    g.setColour(black);g.fillRoundedRectangle(222,27,18,114,4);
    type(g,{181,16,43,13},"HARMONY",9.6f,black);
    type(g,{254,16,43,13},"BEND",9.8f,white);
    type(g,{222,154,34,12},"DETUNE",8.2f,black);
    for(int i=0;i<int(legends.size());++i) {
        const auto r=key(i);
        const bool right=i<10 || i==20;
        g.setColour(i<10?white:black);g.fillRoundedRectangle(r.reduced(.4f,1.1f),5);
        const auto text=right?r.withTrimmedRight(9.f):r.withTrimmedLeft(9.f);
        type(g,text.reduced(2.65f,1.f),legends[size_t(i)],8.f,i<10?Colour(0xff87191d):white);
        const auto lamp=lens(i);
        g.setColour(Colour(0xff47040b));g.fillEllipse(lamp.expanded(.6f));
        g.setColour(Colour(0xffa12123));g.fillEllipse(lamp.reduced(.45f));
        g.setColour(Colour(0xfff28063));g.fillEllipse(lamp.getX()+1,lamp.getY()+1,2.1f,1.3f);
    }
    // Printed arrow identifies the sweep direction below the harmony bank.
    g.setColour(black);g.fillRoundedRectangle(183,140,39,9,4);
    g.setColour(white);g.drawArrow({187,145,217,143},1.2f,4,4);
    g.fillRect(180,174,118,2);
}
inline void mode(Graphics& g,Rect area,bool chords,bool hover) {
    const Graphics::ScopedSaveState saved(g);
    g.addTransform(juce::AffineTransform::scale(area.getWidth()/32,area.getHeight()/40).translated(area.getX(),area.getY()));
    const Colour ivory(0xfffcf6e9),dark(0xff16161c);
    g.setColour(ivory);g.fillRoundedRectangle(0,0,32,21,3);
    g.setColour(dark);g.fillRoundedRectangle(0,19,32,21,3);
    type(g,{1,1,30,10},"CLASSIC",8.2f,dark);
    type(g,{1,29,30,10},"CHORDS",8.2f,ivory);
    juce::Path nut;nut.addPolygon({16,20},6,10,.53f);
    g.setGradientFill({ivory,10,13,Colour(0xff484545),22,28,false});g.fillPath(nut);
    g.setColour(dark);g.fillEllipse(9,13,14,14);
    float y=chords?25.f:15.f;
    g.setGradientFill({Colour(0xff5e6062),11,y,ivory,17,y,false});
    g.drawLine(16,20,16,y,8);g.fillEllipse(11,y-4,10,8);
    g.setColour(hover?Colour(0xffffb450):ivory);g.drawEllipse(11,y-4,10,8,1);
}
inline void encoder(Graphics& g,Rect r,float value,bool hover) {
    const Graphics::ScopedSaveState saved(g);
    const float size=juce::jmin(r.getWidth(),r.getHeight()*.74f);
    g.addTransform(juce::AffineTransform::scale(size/32.f).translated(r.getCentreX()-size*.5f,r.getCentreY()-size*.5f));
    g.setColour(Colour(0x970a0103));g.fillEllipse(1,4,31,30);
    g.setGradientFill({Colour(0xff787477),3,4,Colour(0xff08080a),25,20,false});
    g.fillEllipse(1,1,30,30);
    for(int i=0;i<28;++i) {
        float a=float(i)*juce::MathConstants<float>::twoPi/28;
        g.setColour(Colour(0x93060305));
        g.drawLine(16+12*std::sin(a),16+12*std::cos(a),16+15*std::sin(a),16+15*std::cos(a),.85f);
    }
    g.setGradientFill({Colour(0xff625f63),7,4,Colour(0xff1a191b),18,25,false});
    g.fillEllipse(3,2,25,25);
    g.setColour(Colour(hover?0xffffb353:0xffe3d7cf));
    const float a=(value-.5f)*4.72f;
    g.drawLine(15.5f+std::sin(a)*6,14.5f-std::cos(a)*6,15.5f+std::sin(a)*12,14.5f-std::cos(a)*12,2.2f);
}
// Cache the rubber, cast grain and printed insert once per shared editor
// artwork. A treadle sweep then needs only translation and the moving light.
inline juce::Image rubberPrint(const juce::Image& ink) {
    juce::Image result(juce::Image::ARGB,480,1059,true,juce::SoftwareImageType{});
    Graphics g(result);
    g.addTransform(juce::AffineTransform::scale(3));
    constexpr float y=0,bottom=353;
    const Rect pad{3,y,154,bottom-y};
    Gradient rubber(Colour(0xff494847),8,y,Colour(0xff1c1b1e),148,bottom,false);
    rubber.addColour(.3,Colour(0xff323133));rubber.addColour(.57,Colour(0xff252528));
    g.setGradientFill(rubber);g.fillRoundedRectangle(pad,5);
    g.setColour(Colour(0x56c4beba));g.drawRoundedRectangle(pad.reduced(1),4,.8f);
    // Fine moulded rubber grain around a long, inset red strip.
    juce::Random grain(513);
    for(int i=0;i<2350;++i) {
        const float x=7+grain.nextFloat()*146,ty=y+4+grain.nextFloat()*(pad.getHeight()-8);
        g.setColour(i%2?Colour(0x27000000):Colour(0x19bab4b0));g.fillRect(x,ty,.85f,.8f);
    }
    const Rect strip{42,y+40,76,pad.getHeight()-80};
    g.setColour(Colour(0xff535052));g.drawRoundedRectangle(strip.expanded(3),6,1.4f);
    g.setColour(Colour(0xff0c0c0f));g.fillRoundedRectangle(strip.expanded(2),5);
    g.setGradientFill({Colour(0xffe63933),44,y+44,Colour(0xffa31113),116,bottom-33,false});
    g.fillRoundedRectangle(strip,3.5f);
    const Colour cream(0xfffff5e8);
    g.setColour(cream);g.drawRoundedRectangle(strip.reduced(4),1.8f,1.5f);
    {
        const Graphics::ScopedSaveState rotated(g);
        g.addTransform(juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi,80,strip.getCentreY()));
        const Rect mark{80-strip.getHeight()*.5f,strip.getCentreY()-38,strip.getHeight(),76};
        title(g,mark.withTrimmedLeft(10).withTrimmedRight(76).reduced(0,10),"RED ARC");
        g.setOpacity(1.f);
        g.drawImage(ink,mark.withTrimmedLeft(mark.getWidth()-79).reduced(8,7),juce::RectanglePlacement::centred);
    }
    return result;
}
inline void rocker(Graphics& g,Rect r,float t,bool hover,const juce::Image& ink) {
    g.addTransform(juce::AffineTransform::scale(r.getWidth()/160,r.getHeight()/366).translated(r.getX(),r.getY()));
    const float y=1+10*(1-t),bottom=364-10*t;
    const Rect pad{3,y,154,bottom-y};
    g.setColour(Colour(0xff620606));g.fillRoundedRectangle(1,1,158,364,6);
    g.setGradientFill({Colour(0xffee3327),1,0,Colour(0xff600c10),155,0,false});
    g.fillRoundedRectangle(2,1,156,362,6);
    g.setGradientFill({Colour(0xff0c0c10),80,y,Colour(0xff373435),80,bottom,false});
    g.fillRoundedRectangle(pad.translated(0,1+9*t),5.f);
    g.setOpacity(1.f);
    g.drawImage(ink,Rect(0,y,160,bottom-y),juce::RectanglePlacement::stretchToFit);
    g.setGradientFill({Colour(0x51fff6ee).withMultipliedAlpha(1-t),80,y,Colour(0x75080002).withMultipliedAlpha(t),80,bottom,false});
    g.fillRoundedRectangle(pad,5);
    const float pos=bottom-14-t*(pad.getHeight()-28);
    g.setColour(Colour(hover?0xffffb657:0xffeb3529));g.fillRoundedRectangle(146,pos-2,10,4,1.5f);
}
} // namespace spectralforge::pedalStudio::redArc
