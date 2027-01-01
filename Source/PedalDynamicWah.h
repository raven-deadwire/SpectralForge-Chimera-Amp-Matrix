#pragma once
#include "PedalGeometry.h"

namespace spectralforge::pedalStudio::dynamicWah {
using Colour=juce::Colour;
using Rect=juce::Rectangle<float>;
using Gradient=juce::ColourGradient;
using Graphics=juce::Graphics;

// The top third is a fixed control well. The large hinged section below
// carries the artwork, model name and a separate, pressable rubber pad.
inline void panel(Graphics& g,const Layout& l,Rect top) {
    const Graphics::ScopedSaveState saved(g);
    const auto padBounds=l.foot.toFloat();
    const auto led=l.led.toFloat();
    const auto x=top.getX(),right=top.getRight(),cx=top.getCentreX();
    const float axis=float(l.art.getY())-4.f;
    const auto tray=top.reduced(5.f).withBottom(axis-1.6f);
    const Colour aluminium(0xfffbedd7),ink(0xff242129);
    g.setColour(aluminium);g.drawRoundedRectangle(tray.translated(0,.8f),3.2f,2.f);
    g.setColour(Colour(0xff735f4f));g.drawRoundedRectangle(tray,3.f,1.7f);
    Gradient black(Colour(0xff333336),cx,tray.getY(),Colour(0xff141519),cx,axis,false);
    black.addColour(.49,Colour(0xff24252a));black.addColour(.97,Colour(0xff252529));
    g.setGradientFill(black);g.fillRoundedRectangle(tray,2.8f);
    g.setColour(Colour(0xff101015));g.fillEllipse(led.expanded(1.f));
    g.setColour(Colour(0xfff3f0e5));
    g.setFont(juce::FontOptions(6.4f,juce::Font::bold));
    g.drawText("CHECK",int(cx)-19,int(led.getY())-6,38,7,juce::Justification::centred);
    // The paired boxes echo the original nested markings. No inactive
    // alternate modes or extra signal jacks are presented as controls.
    for(int k=1;k<=2;++k) {
        const auto control=l.controls[size_t(k)].area.toFloat();
        const auto frame=control.withTop(control.getBottom()-1.5f).withHeight(10.f).reduced(.5f,.7f);
        g.setColour(Colour(0xffb6b6b4));g.drawRect(frame,.7f);
        g.drawText(k==1?"FREQ":"DEPTH",frame.toNearestInt(),juce::Justification::centred);
    }
    const auto mode=l.controls[3].area.toFloat();
    g.setColour(Colour(0xffa2a2a4));
    for(int i=0;i<5;++i)
        g.fillRect(mode.getX()+5.f+float(i)*4.6f,mode.getBottom()+2.f,1.2f,float(i+2));

    // Recess between the hinged cover and the stationary chassis.
    g.setColour(Colour(0xff453933));g.fillRect(x,axis-1.6f,top.getWidth(),4.f);
    g.setColour(Colour(0xffa78a68));g.fillRect(x,axis+.4f,top.getWidth(),1.5f);
    const auto lid=top.reduced(2.7f).withTop(axis+1.8f);
    g.setColour(Colour(0x470f0906));g.drawRoundedRectangle(lid,2.5f,1.3f);
    g.setColour(Colour(0xbffff4d9));g.drawRoundedRectangle(lid.reduced(.9f),2.f,1.1f);
    Gradient flash(Colour(0x75fffbe8),x,axis,Colour(0x60412c22),right,lid.getBottom(),false);
    flash.addColour(.4,Colour(0x14ffffec));flash.addColour(.62,Colour(0x0044332e));
    g.setGradientFill(flash);g.fillRoundedRectangle(lid,2.5f);
    for(float side:{-1.f,1.f}) {
        const bool left=side<0.f;
        const float pin=left?x+1.75f:right-1.75f;
        Gradient hinge(Colour(0xff30261f),pin,axis+3.f,Colour(0xff544437),pin,axis+14.f,false);
        hinge.addColour(.34,aluminium);hinge.addColour(.55,Colour(0xff91775a));
        g.setGradientFill(hinge);g.fillRoundedRectangle(pin-1.55f,axis+3.f,3.1f,11.f,.7f);
        const auto tip=left?x+8.f:right-34.f;
        const float y=axis+20.f;
        g.setColour(ink);
        g.drawLine(tip,y,tip+7.f,y,1.8f);
        for(float d:{-1.f,1.f})g.drawLine(tip,y,tip+3.6f,y+3.6f*d,1.8f);
        g.setFont(juce::FontOptions(8.5f,juce::Font::bold));
        g.drawText(left?"OUT":"IN",int(tip)+9,int(y)-6,20,12,juce::Justification::centredLeft);
    }
    // The large pad is bonded into a shallow pocket in the gold tread.
    g.setColour(aluminium);g.drawRoundedRectangle(padBounds.translated(0,1),4,1.5f);
    g.setColour(Colour(0xff715c49));g.drawRoundedRectangle(padBounds,4,1.4f);
    const float screw=top.getBottom()-6.f;
    g.setColour(Colour(0xff181616));g.fillRoundedRectangle(cx-9.f,screw,18.f,10.f,2.f);
    for(int i=-4;i<=4;++i) {
        g.setColour(Colour(i<0?0xff615957:0xff413c3a));
        g.fillRect(cx+float(i)*1.9f,screw+.5f,.8f,8.5f);
    }
}

inline void pad(Graphics& g,Rect bounds,bool pressed,bool highlight) {
    const Graphics::ScopedSaveState saved(g);
    const auto face=bounds.reduced(1.f).withTrimmedTop(pressed?1.2f:0.f);
    const auto x=face.getX(),y=face.getY(),w=face.getWidth(),h=face.getHeight();
    g.setColour(Colour(0xff080809));g.fillRoundedRectangle(bounds,3.5f);
    Gradient rubber(Colour(0xff414247),x,y,Colour(0xff18191e),x+w*.38f,y+h,false);
    rubber.addColour(.12,Colour(0xff2a2b31));rubber.addColour(.67,Colour(0xff232328));
    g.setGradientFill(rubber);g.fillRoundedRectangle(face,2.7f);
    // Fine mould lines and a low-relief maker stamp in the upper third.
    g.setColour(Colour(0x3207070b));
    for(float yy=y+2.5f;yy<face.getBottom()-2.f;yy+=1.6f)
        g.drawLine(x+2.f,yy,x+w-2.f,yy,.55f);
    auto mark=face.withTrimmedTop(h*.08f).withHeight(h*.3f).reduced(w*.09f,0.f).toNearestInt();
    auto type=juce::Font(juce::FontOptions(h*.216f,juce::Font::bold));
    type.setExtraKerningFactor(.04f);
    g.setFont(type);
    g.setColour(Colour(0xff46454b));g.drawFittedText("SPECTRALFORGE",mark.translated(0,1),juce::Justification::centred,1,.65f);
    g.setColour(Colour(0xff111116));g.drawFittedText("SPECTRALFORGE",mark,juce::Justification::centred,1,.65f);
    g.setColour(Colour(highlight?0xffffd891:pressed?0x48000000:0x584e4d52));
    g.drawRoundedRectangle(face.reduced(.7f),2.f,highlight?1.35f:.8f);
}

inline void knob(Graphics& g,Rect bounds,float value,bool highlight,bool enabled) {
    const Graphics::ScopedSaveState saved(g);
    const float size=juce::jmin(bounds.getWidth(),bounds.getHeight());
    if(size<=0)return;
    const auto c=bounds.getCentre().translated(0.f,-size*.04f);
    const float r=size*.423f;
    const auto disc=Rect(2.f*r,2.f*r).withCentre(c);
    g.setColour(Colour(0xb509080d));g.fillEllipse(disc.expanded(1.35f).translated(.4f,2.1f));
    Gradient rim(Colour(0xff706f74),disc.getX(),disc.getY(),Colour(0xff090809),disc.getRight(),disc.getBottom(),false);
    rim.addColour(.32,Colour(0xff282930));rim.addColour(.77,Colour(0xff050508));
    g.setGradientFill(rim);g.fillEllipse(disc);
    Gradient cap(Colour(0xff45464d),c.x-r*.5f,c.y-r*.56f,Colour(0xff121318),c.x+r*.52f,c.y+r*.8f,true);
    cap.addColour(.42,Colour(0xff303139));
    g.setGradientFill(cap);g.fillEllipse(disc.reduced(.94f));
    const float angle=(value-.5f)*1.5f*juce::MathConstants<float>::pi;
    const auto ivory=Colour(!enabled?0xff89898d:highlight?0xffffd593:0xfffaf8ef);
    g.setColour(ivory);
    g.drawLine({c.getPointOnCircumference(r*.55f,angle),c.getPointOnCircumference(r*.98f,angle)},r*.15f);
    if(enabled)for(float a:{-2.35f,2.35f}) {
        const auto dot=c.getPointOnCircumference(r*1.25f,a);
        g.fillEllipse(dot.x-.91f,dot.y-.91f,1.82f,1.82f);
    }
    if(highlight)g.drawEllipse(disc.expanded(.7f),1.f);
}
} // namespace spectralforge::pedalStudio::dynamicWah
