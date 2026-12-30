#pragma once
#include "PedalGeometry.h"
#include <cmath>

namespace spectralforge::pedalStudio::redArc {
using Colour=juce::Colour;
using Graphics=juce::Graphics;
using Rect=juce::Rectangle<float>;
using Gradient=juce::ColourGradient;
using Path=juce::Path;

// Independent heel, toe and scuffed metal contours share the same offsets.
inline Path outline(Rect f) {
    Path p;
    p.startNewSubPath(32,0);p.lineTo(148,0);p.lineTo(176,6);p.lineTo(282,6);
    p.lineTo(310,30);p.lineTo(310,187);p.lineTo(298,206);
    p.lineTo(298,243);p.lineTo(310,265);p.lineTo(310,332);
    p.lineTo(280,365);p.lineTo(190,365);p.lineTo(167,353);
    p.lineTo(152,365);p.lineTo(42,365);p.lineTo(0,331);
    p.lineTo(0,28);p.closeSubPath();
    p=p.createPathWithRoundedCorners(6.f);
    p.applyTransform(juce::AffineTransform::scale(f.getWidth()/310.f,f.getHeight()/365.f)
                       .translated(f.getX(),f.getY()));
    return p;
}

// Keep the host order stable. Five pairs of bends flank the encoder,
// harmony occupies a three by three grid, and detune has two heel keys.
inline constexpr std::array<const char*,21> legends{{
    "+2 OCT","+1 OCT","+5TH","+4TH","-2ND","-4TH","-5TH","-1 OCT","-2 OCT","DIVE",
    "+2 / +3","b3 / +3","+3 / +4","+4 / +5","+5 / +6","+5 / +7","-4 / -3","-5 / -4","OCT -/+","SHALLOW","DEEP"
}};
inline Rect key(int id) {
    if(id>=19)return {id==19?182.f:240.f,266.f,55.f,18.f};
    if(id>=10)return {181.f+float((18-id)%3)*39.f,127.f+float((18-id)/3)*15.f,38.f,14.f};
    return {id<5?181.f:258.f,29.f+float(id%5)*16.5f,39.f,16.f};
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
    g.drawFittedText(text,r.getSmallestIntegerContainer(),juce::Justification::centred,1,.56f);
}
inline Rect lens(int id) {
    const auto box=key(id);
    return {box.getX()+2.f,box.getCentreY()-2.9f,2.6f,5.8f};
}
inline void transform(Graphics& g,Rect face) {
    g.addTransform(juce::AffineTransform::scale(face.getWidth()/310.f,face.getHeight()/370.f)
                   .translated(face.getX(),face.getY()));
}
inline void choice(Graphics& g,int id,bool lit) {
    const auto r=key(id).reduced(.6f,.75f);
    const auto lamp=lens(id);
    g.setColour(Colour(0x723a4246));g.fillRoundedRectangle(r.translated(0,.7f),1.5f);
    g.setGradientFill({Colour(lit?0xffae1937:0xff0e1014),0,r.getY(),Colour(lit?0xff691427:0xff1c2026),0,r.getBottom(),false});
    g.fillRoundedRectangle(r,1.5f);
    if(lit) {
        g.setColour(Colour(0xffff7760));g.drawRoundedRectangle(r,1.5f,.9f);
        g.setGradientFill({Colour(0xffff6949),lamp.getCentreX(),lamp.getCentreY(),Colour(0x00ff1500),
                           lamp.getCentreX()+7,lamp.getCentreY(),true});
        g.fillEllipse(lamp.expanded(6.f));
    }
    g.setColour(Colour(lit?0xfffff4c6:0xff7e3443));g.fillRoundedRectangle(lamp,.8f);
    type(g,r.withTrimmedLeft(5).withTrimmedRight(1),legends[size_t(id)],id>=19?10.f:9.5f,Colour(lit?0xffffffff:0xffe4dacc));
}
inline void selected(Graphics& g,Bounds face,int id) {
    if(!juce::isPositiveAndBelow(id,int(legends.size())))return;
    const Graphics::ScopedSaveState saved(g);
    transform(g,face.toFloat());
    choice(g,id,true);
}
inline void fastener(Graphics& g,float x,float y,float radius=4.f) {
    g.setColour(Colour(0xff101014));g.fillEllipse(x-radius-1,y-radius-1,2*radius+2,2*radius+2);
    g.setGradientFill({Colour(0xffcdbeab),x,y-radius,Colour(0xff302b2c),x,y+radius,false});
    g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
    Path socket;socket.addPolygon({x,y},6,radius*.6f,.3f);
    g.setColour(Colour(0xff141316));g.fillPath(socket);
}
inline void group(Graphics& g,const char* text,float y) {
    type(g,{206,y,66,12},text,9.5f,Colour(0xffffc2a3));
    g.setColour(Colour(0xffdc3650));
    g.fillRect(196.f,y+5.f,16.f,1.2f);g.fillRect(266.f,y+5.f,16.f,1.2f);
}
inline void deck(Graphics& g,const Layout& l) {
    const Graphics::ScopedSaveState saved(g);
    transform(g,l.body.toFloat());
    const float height=370.f-1850.f/float(l.body.getHeight());
    const auto edge=outline({0,0,310,height});
    Gradient shell(Colour(0xffae1c3a),5,8,Colour(0xff350e1a),274,359,false);
    shell.addColour(.29,Colour(0xff541120));shell.addColour(.67,Colour(0xff350c19));
    shell.addColour(.82,Colour(0xff98102a));shell.addColour(.86,Colour(0xffce2243));
    g.setGradientFill(shell);g.fillPath(edge);
    Gradient bevel(Colour(0xffffb89b),16,0,Colour(0xff300713),284,365,false);
    bevel.addColour(.14,Colour(0xfffa5372));bevel.addColour(.35,Colour(0xff700928));
    bevel.addColour(.67,Colour(0xffff4560));bevel.addColour(.92,Colour(0xff541323));
    g.setGradientFill(bevel);g.strokePath(edge,juce::PathStrokeType(4));
    // The upper electronics well and the lower pushbutton have independent
    // faceplates. Their cut-away inside corners expose the crimson spine.
    Path face;
    face.startNewSubPath(176,12);face.lineTo(280,12);face.lineTo(304,33);
    face.lineTo(304,176);face.lineTo(278,210);face.lineTo(172,210);
    face.closeSubPath();face=face.createPathWithRoundedCorners(5);
    g.setColour(Colour(0xff1b060a));g.fillPath(face,juce::AffineTransform::translation(2,3));
    Gradient top(Colour(0xff41414a),170,14,Colour(0xff141417),294,193,false);
    top.addColour(.39,Colour(0xff272730));top.addColour(.71,Colour(0xff343339));
    g.setGradientFill(top);g.fillPath(face);
    g.setColour(Colour(0xff747376));g.strokePath(face,juce::PathStrokeType(.9f));
    Path heel;heel.startNewSubPath(177,252);heel.lineTo(277,252);
    heel.lineTo(305,275);heel.lineTo(305,327);heel.lineTo(277,358);
    heel.lineTo(206,358);heel.lineTo(177,338);heel.closeSubPath();
    heel=heel.createPathWithRoundedCorners(4.f);
    g.setGradientFill({Colour(0xff333238),180,247,Colour(0xff121216),270,362,false});
    g.fillPath(heel);g.setColour(Colour(0xff777477));g.strokePath(heel,juce::PathStrokeType(.9f));
    // Angled traction grooves mark the exposed drag grip.
    for(int i=0;i<10;++i) {
        const float x=176.f+float(i)*10.f;
        g.setColour(Colour(0xffe23853));g.drawLine(x,244,x+19,219,3.2f);
        g.setColour(Colour(0xff4b0b18));g.drawLine(x,243,x+19,218,3.f);
    }
    juce::Random grain(511);
    for(int i=0;i<1900;++i) {
        const float x=4+grain.nextFloat()*301,y=5+grain.nextFloat()*352;
        g.setColour(i%2?Colour(0x10000000):Colour(0x10ffdad7));g.fillRect(x,y,1.65f,.52f);
    }
    group(g,"BEND",15);group(g,"HARMONY",114);group(g,"DETUNE",253);
    for(int i=0;i<int(legends.size());++i)choice(g,i,false);
    for(float y:{57.f,177.f,309.f})fastener(g,8,y,3.5f);
    fastener(g,302,183,3.3f);fastener(g,282,232,3.4f);
    // Origin marker and a crescent that follows the bypass plunger.
    g.setColour(Colour(0xffe24855));
    Path arc;arc.addCentredArc(267.f,331.f,25.f,25.f,0.f,-1.98f,-.35f,true);
    g.strokePath(arc,juce::PathStrokeType(1.8f));
    g.setColour(Colour(0xffb6aa9f));g.drawLine(188,307,225,307,.7f);
    type(g,{185,310,46,13},"BYPASS",10.f,Colour(0xffebe2cf));
    for(int i=0;i<3;++i){
        const float x=189+float(i)*10;
        g.setColour(Colour(0xffe42e52));g.drawLine(x+8,327,x+2,335,3.4f);
    }
    g.setGradientFill({Colour(0xbd080307),167,0,Colour(0x00080306),181,0,false});
    g.fillRect(167,15,14,330);
}
inline void mode(Graphics& g,Rect area,bool chords,bool hover) {
    const Graphics::ScopedSaveState saved(g);
    g.addTransform(juce::AffineTransform::scale(area.getWidth()/32,area.getHeight()/40).translated(area.getX(),area.getY()));
    const Colour ivory(0xffffe6b8),muted(0xffb1a9a8);
    type(g,{0,0,32,10},"CLASSIC",8.4f,chords?muted:ivory);
    type(g,{0,30,32,10},"CHORDS",8.4f,chords?ivory:muted);
    g.setColour(Colour(hover?0xfff2a675:0xff090a0d));g.fillRoundedRectangle(5,10,22,20,4);
    const float y=chords?18.f:11.f;
    g.setGradientFill({Colour(0xff6c6b70),7,y,Colour(0xff1a1a20),8,y+11,false});
    g.fillRoundedRectangle(6,y,20,11,3);
    g.setColour(Colour(0xffc3123b));g.fillRoundedRectangle(8,y+3.f,16,5,2);
    g.setColour(ivory);g.fillRect(10.f,y+4.6f,12.f,1.7f);
}
inline void encoder(Graphics& g,Rect r,float value,bool hover) {
    const Graphics::ScopedSaveState saved(g);
    const float size=juce::jmin(r.getWidth(),r.getHeight()*.74f);
    g.addTransform(juce::AffineTransform::scale(size/32.f).translated(r.getCentreX()-size*.5f,r.getCentreY()-size*.5f));
    g.setColour(Colour(0xb1070206));g.fillEllipse(1,3,31,30);
    Gradient ring(Colour(0xff242328),1,4,Colour(0xff6c5c5f),30,28,false);
    ring.addColour(.23,Colour(0xfff6d8ac));ring.addColour(.6,Colour(0xff3f393a));ring.addColour(.88,Colour(0xff988884));
    g.setGradientFill(ring);g.fillEllipse(1,1,30,30);
    for(int i=0;i<28;++i) {
        float a=float(i)*juce::MathConstants<float>::twoPi/28;
        g.setColour(Colour(0xb6060305));
        g.drawLine(16+12*std::sin(a),16+12*std::cos(a),16+15*std::sin(a),16+15*std::cos(a),.85f);
    }
    g.setGradientFill({Colour(0xffb82242),6,3,Colour(0xff450715),21,27,false});
    g.fillEllipse(3.5f,2.5f,25.f,25.f);
    g.setColour(Colour(hover?0xffffb353:0xffffeccf));
    const float a=(value-.5f)*4.72f;
    g.drawLine(16.f+std::sin(a)*6,15.f-std::cos(a)*6,16.f+std::sin(a)*12,15.f-std::cos(a)*12,2.2f);
}
inline Path shoe() {
    Path p;
    p.startNewSubPath(25,1);p.lineTo(119,1);p.lineTo(155,36);p.lineTo(155,117);
    p.lineTo(143,133);p.lineTo(143,211);p.lineTo(155,234);p.lineTo(155,331);
    p.lineTo(133,351);p.lineTo(39,351);p.lineTo(4,316);p.lineTo(4,218);
    p.lineTo(12,201);p.lineTo(12,144);p.lineTo(4,130);p.lineTo(4,18);p.closeSubPath();
    return p.createPathWithRoundedCorners(9.f);
}
// The grip and emblem are drawn once per shared artwork cache.
inline juce::Image rubberPrint(const juce::Image& ink) {
    juce::Image result(juce::Image::ARGB,480,1059,true,juce::SoftwareImageType{});
    Graphics g(result);g.addTransform(juce::AffineTransform::scale(3));
    const auto pad=shoe();g.reduceClipRegion(pad);
    Gradient rubber(Colour(0xff535257),8,0,Colour(0xff141417),148,353,false);
    rubber.addColour(.28,Colour(0xff252427));rubber.addColour(.53,Colour(0xff16161a));
    rubber.addColour(.74,Colour(0xff303033));g.setGradientFill(rubber);g.fillPath(pad);
    juce::Random grain(513);
    for(int i=0;i<2800;++i) {
        const float x=5+grain.nextFloat()*148,y=1+grain.nextFloat()*351;
        g.setColour(i%2?Colour(0x23000000):Colour(0x1cbab4b0));g.fillRect(x,y,.85f,.8f);
    }
    Gradient trim(Colour(0xff554d53),6,24,Colour(0xff817371),148,320,false);
    trim.addColour(.12,Colour(0xffc8bab0));trim.addColour(.47,Colour(0xff372a2e));
    trim.addColour(.79,Colour(0xffb8ada1));
    g.setGradientFill(trim);g.strokePath(pad,juce::PathStrokeType(6));
    g.setColour(Colour(0xff07080a));g.strokePath(pad,juce::PathStrokeType(2.f));
    // Opposed chevrons, a deep machined channel along the offset spine and
    // two narrow anodised rails echo the string and limbs of the longbow.
    const auto groove=[&](float x,float y,float right,float end,bool red) {
        const juce::Line<float> line(x,y,right,end);
        g.setColour(Colour(0xff58555a));g.drawLine(x,y+1.f,right,end+1.f,5.6f);
        g.setColour(Colour(0xff07070b));g.drawLine(line,5.6f);
        if(red) {
            g.setGradientFill({Colour(0xff540d1d),x,y,Colour(0xffff3759),right,end,false});
            g.drawLine(line,4.1f);
        }
    };
    for(int i=0;i<8;++i) {
        const float y=13+float(i)*11;
        groove(i==0?31.f:16.f,y+(i==0?15.f:22.f),67,y,i==6);
        groove(76,y,i<2?119+float(i)*10:140,y+(i<2?16.f+float(i)*4.f:24.f),i==6);
        groove(143,353-y-22,92,353-y,i==6);
        groove(83,353-y,i<2?40-float(i)*10:19,353-y-(i<2?16.f+float(i)*4.f:24.f),i==6);
    }
    // Red bow limbs frame the original pale engraving.
    for(int i:{0,1}) {
        const float x=i==0?70.f:90.f;
        Path line;line.startNewSubPath(i==0?14.f:144.f,128);
        line.lineTo(x,104);line.lineTo(i==0?143.f:18.f,128);
        if(i)line.applyTransform(juce::AffineTransform::scale(1,-1).translated(0,353));
        g.setColour(Colour(0xfff23b54));g.strokePath(line,juce::PathStrokeType(2.3f));
    }
    fastener(g,22,148,2.6f);fastener(g,133,205,2.6f);
    g.setColour(Colour(0xffffe5c0));
    const auto stamp=juce::RectanglePlacement(juce::RectanglePlacement::centred)
        .getTransformToFit(ink.getBounds().toFloat(),Rect(17,124,122,105));
    g.drawImageTransformed(ink,stamp,true);
    return result;
}
inline void rocker(Graphics& g,Rect r,float t,bool hover,const juce::Image& ink) {
    g.addTransform(juce::AffineTransform::scale(r.getWidth()/160,r.getHeight()/366).translated(r.getX(),r.getY()));
    const float y=1+10*(1-t);
    const auto pad=shoe();
    g.setColour(Colour(0xc0090407));g.fillPath(pad,juce::AffineTransform::translation(2,12));
    g.setGradientFill({Colour(0xff6b162b),0,0,Colour(0xff1d0511),160,0,false});
    for(int i=0;i<3;++i)g.fillPath(pad,juce::AffineTransform::translation(0,5.f*float(i)+1));
    g.setOpacity(1.f);
    g.drawImage(ink,Rect(0,y,160,353),juce::RectanglePlacement::stretchToFit);
    g.setGradientFill({Colour(0x38fff6ee).withMultipliedAlpha(1-t),80,y,Colour(0x60080002).withMultipliedAlpha(t),80,y+353,false});
    g.fillPath(pad,juce::AffineTransform::translation(0,y));
    const float pos=320-274*t;
    g.setColour(Colour(0xff150c10));g.fillRoundedRectangle(147,42,8,283,4);
    g.setColour(Colour(hover?0xffffd28c:0xffff3753));g.fillRoundedRectangle(149,pos-3,4,7,1.6f);
}
} // namespace spectralforge::pedalStudio::redArc
