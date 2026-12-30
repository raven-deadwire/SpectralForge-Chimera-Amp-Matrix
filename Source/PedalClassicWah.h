#pragma once
#include "PedalGeometry.h"
#include "PedalStudioHardware.h"

// The static shoe well belongs to the chassis. Rubber, ink and position
// marker travel together on the slider, including in compact restored pairs.
namespace spectralforge::pedalStudio::classicWah {
using Rect=juce::Rectangle<float>;
using G=juce::Graphics;
using C=juce::Colour;
using Ramp=juce::ColourGradient;

inline Ramp chromeEdge(float x,float right) {
    Ramp metal(C(0xff363c41),x,0,C(0xff50555a),right,0,false);
    metal.addColour(.07,C(0xfffcfdfb));metal.addColour(.22,C(0xff888b8e));
    metal.addColour(.46,C(0xffecf2f3));metal.addColour(.72,C(0xff54585b));
    metal.addColour(.92,C(0xffffffff));
    return metal;
}

inline juce::Path outline(Rect r,int model) {
    const bool chrome=model==30;
    const float x=r.getCentreX(),y=r.getY(),b=r.getBottom(),w=r.getWidth();
    const float shoulder=w*(chrome?.487f:.456f),heel=w*(chrome?.414f:.383f);
    const float d=chrome?.052f:.024f;
    juce::Path p;
    p.startNewSubPath(x-shoulder+w*d,y);
    p.lineTo(x+shoulder-w*d,y);
    p.quadraticTo(x+shoulder,y,x+shoulder,y+w*.12f);
    p.lineTo(x+heel,b-w*.073f);
    p.quadraticTo(x+heel,b,x+heel-w*.076f,b);
    p.lineTo(x-heel+w*.076f,b);
    p.quadraticTo(x-heel,b,x-heel,b-w*.073f);
    p.lineTo(x-shoulder,y+w*.12f);
    p.quadraticTo(x-shoulder,y,x-shoulder+w*d,y);
    p.closeSubPath();
    return p;
}

inline void deck(G& g,const Layout& l,int model) {
    const auto well=l.controls[0].area.toFloat();
    const auto grip=l.art.toFloat();
    const bool chrome=model==30;
    const float w=well.getWidth(),x=well.getCentreX(),y=well.getY(),b=well.getBottom();
    g.setColour(C(0x4dffffff));g.fillRoundedRectangle(well.expanded(2,2).translated(0,1),7);
    g.setColour(C(0xff09090b));g.fillRoundedRectangle(well.expanded(2,2),7);
    const float pivot=y+(b-y)*(chrome?.61f:.68f);
    for(float sign:{-1.f,1.f}) {
        const auto s=x+sign*(.5f*w+3.f);
        const auto r=Rect(9.f,w*.15f).withCentre({s,pivot});
        g.setColour(C(0xce08080a));g.fillRoundedRectangle(r.expanded(1),2);
        g.setGradientFill(chromeEdge(r.getX(),r.getRight()));g.fillRoundedRectangle(r,1.8f);
        g.setColour(C(0xff15161a));g.fillEllipse(hardware::disc(s,pivot,3.f));
        g.setColour(C(0xffc0c0b8));g.fillEllipse(hardware::disc(s,pivot-.45f,2.25f));
        g.setColour(C(0xff262525));g.drawLine(s-1.65f,pivot+.4f,s+1.65f,pivot-1.3f,1);
    }
    // Small dark ferrules back the legends where the controls protrude
    // past the tapered side walls, independent of the board behind them.
    for(int i=1;i<frontControls(model);++i) {
        const auto wheelBounds=l.controls[size_t(i)].area.toFloat();
        auto strip=wheelBounds.withTop(wheelBounds.getBottom()-15.f);
        g.setColour(C(0xff101113));g.fillRoundedRectangle(strip,2.f);
    }
    // Recessed grip stays accessible when the whole shoe is animated.
    g.setColour(C(0x95080709));g.fillRoundedRectangle(grip,2.4f);
    for(float dx=-1;dx<=1;dx+=1.f)for(float dy:{-1.f,1.f}) {
        auto d=hardware::disc(grip.getCentreX()+dx*5,grip.getCentreY()+dy*2.35f,1.3f);
        g.setColour(C(0xff171718));g.fillEllipse(d.translated(0,.8f));
        g.setColour(C(0xff9b9993));g.fillEllipse(d);
    }
    const auto name=l.name.toFloat().expanded(3.f,1.3f);
    g.setColour(C(0x99101012));g.fillRoundedRectangle(name.translated(0,1.5f),1.6f);
    g.setColour(C(0xff0b0c10));g.fillRoundedRectangle(name,1.6f);
    g.setColour(chrome?C(0xffaaa8a2):C(0xff696a68));g.drawRoundedRectangle(name,1.6f,1.f);
    if(!chrome) {
        g.setColour(C(0xffaa332a));
        g.fillRect(name.getX()+3,name.getY()+2,2.4f,name.getHeight()-4);
        g.fillRect(name.getRight()-5.4f,name.getY()+2,2.4f,name.getHeight()-4);
    }
}

// A projecting wheel seen edge-on. Its thumb index moves with the host
// value. The large knurled range wheel additionally reads out detents 1–6.
inline void wheel(G& g,Rect bounds,float t,bool active,int model,int index) {
    const G::ScopedSaveState save(g);
    const bool selector=model==47 && index==1;
    const bool right=index==1;
    const auto r=bounds.reduced(selector?1.f:3.f,selector?3.f:5.f);
    const float x=r.getX(),e=r.getRight(),y=r.getY(),b=r.getBottom();
    const auto cx=r.getCentreX(),cy=r.getCentreY();
    g.setGradientFill(chromeEdge(r.getX(),r.getRight()));
    g.fillRect(right?cx:bounds.getX(),cy-4,bounds.getWidth()*.5f,8.f);
    g.setColour(C(0xdb0a0909));g.fillRoundedRectangle(r.expanded(.8f,1).translated(.9f,1.8f),3.f);
    Ramp cylinder(C(0xff080809),cx,y,C(0xff060607),cx,b,false);
    cylinder.addColour(.1,selector?C(0xff818180):C(0xff343437));
    cylinder.addColour(.29,selector?C(0xffffffff):C(0xff5d5d5d));
    cylinder.addColour(.65,selector?C(0xffaaa9a6):C(0xff222225));
    cylinder.addColour(.86,selector?C(0xff5c5d61):C(0xff101012));
    g.setGradientFill(cylinder);g.fillRoundedRectangle(r,2.25f);
    {
        const G::ScopedSaveState clipped(g);
        juce::Path path;path.addRoundedRectangle(r.reduced(.65f),2.f);g.reduceClipRegion(path);
        g.setColour(C(0x92000000));
        for(float v=y-3+t*3;v<b+1;v+=2.5f) {
            if(selector) {
                for(float u=x-3;u<e;u+=3.f) {
                    g.drawLine(u,v,u+2.f,v+2.2f,.75f);
                    g.drawLine(u,v,u+2.f,v-2.2f,.75f);
                }
            } else g.drawLine(x,v,e,v,1.f);
        }
        if(selector) {
            g.setColour(C(0xe514161a));g.fillEllipse(hardware::disc(cx,cy,6.8f));
            g.setColour(C(0xfff9f5eb));g.setFont(juce::FontOptions(11.8f,juce::Font::bold));
            g.drawText(juce::String(1+juce::roundToInt(5*t)),r,juce::Justification::centred);
        }
        const float mark=b-3-t*(r.getHeight()-6.f);
        g.setColour(active?C(0xffffb858):selector?C(0xffa62b1f):C(0xffe3dbcb));
        g.fillRect(x+1,mark-1,selector?4.f:r.getWidth()-2,2.f);
    }
    g.setColour(active?C(0xffffc580):C(0xff0c0c0d));g.drawRoundedRectangle(r,2.25f,.9f);
}

// The red latching boost belongs to the right side at the heel. The
// chrome toe switch is the existing independent bypass button.
inline void switchCap(G& g,Rect r,bool on,bool down,bool focus,bool boost) {
    const float x=r.getCentreX(),y=r.getCentreY(),radius=juce::jmin(r.getWidth(),r.getHeight())*.40f;
    if(boost) {
        const auto shaft=r.withSizeKeepingCentre(r.getWidth()*.68f,radius*1.07f).withX(r.getX());
        g.setGradientFill({C(0xff282626),x,shaft.getY(),C(0xff8f9092),x,shaft.getBottom(),false});
        g.fillRect(shaft);
        const auto cap=Rect(radius*1.17f,1.7f*radius).withCentre({x+(down?-1.f:on?1.f:4.f),y});
        g.setColour(C(0xaa080605));g.fillRoundedRectangle(cap.expanded(1.5f).translated(1,1),4.f);
        Ramp red(C(0xff500b0a),x,cap.getY(),C(0xff410202),x,cap.getBottom(),false);
        red.addColour(.21,C(on?0xffffb5a4:0xfff26859));red.addColour(.45,C(on?0xffff3825:0xffa71912));
        g.setGradientFill(red);g.fillRoundedRectangle(cap,3.f);
        g.setColour(C(focus?0xffffd897:0xff300100));g.drawRoundedRectangle(cap,3.f,1.f);
        g.setColour(C(on?0xffffd5a4:0xff641b12));g.fillEllipse(hardware::disc(r.getX()+4,y,2.5f));
        return;
    }
    const auto disc=hardware::disc(x,y,radius);
    g.setColour(C(0xd4000000));g.fillEllipse(disc.expanded(1).translated(1.5f,1.5f));
    g.setGradientFill(chromeEdge(disc.getX(),disc.getRight()));g.fillEllipse(disc);
    g.setColour(C(0xff1c1d20));g.fillEllipse(disc.reduced(radius*.14f));
    const auto top=hardware::disc(x,y-(down?0.f:radius*.17f),radius*.71f);
    g.setGradientFill({C(0xfffefff4),x,top.getY(),C(0xff65666a),x,top.getBottom(),false});
    g.fillEllipse(top);
    g.setColour(C(focus?0xffffc577:0xffe3dfda));g.drawEllipse(top,.9f);
}

inline void rocker(G& g,Rect r,float t,bool hover,int model,const juce::Image& print) {
    const bool chrome=model==30;
    const float x=r.getCentreX(),w=r.getWidth(),h=r.getHeight();
    const float depth=h*(.009f+.023f*t);
    const float y=r.getY()+h*(.008f+.034f*(1.f-t)),b=r.getBottom()-depth-h*.012f;
    const float toe=w*(.49f-.018f*t),heel=w*((chrome?.46f:.44f)+.019f*t);
    const auto shape=[&](float inset,float end){
        juce::Path path;
        path.addQuadrilateral(x-toe+inset,y+end,x+toe-inset,y+end,
                              x+heel-inset,b-end,x-heel+inset,b-end);
        return path.createPathWithRoundedCorners(w*(chrome?.032f:.046f));
    };
    const auto shoe=shape(0,0);
    g.setColour(C(0xc0050506));g.fillPath(shoe,juce::AffineTransform::translation(1,depth+2));
    if(chrome)g.setGradientFill(chromeEdge(x-heel,x+heel));
    else g.setColour(C(0xff101113));
    g.fillPath(shoe,juce::AffineTransform::translation(0,depth));
    Ramp edge(C(chrome?0xff9ea1a5:0xff626465),x-toe,y,C(chrome?0xff909297:0xff383a3a),x+toe,y,false);
    edge.addColour(.042,C(chrome?0xfffdfdf9:0xff303235));edge.addColour(.12,C(chrome?0xff9da3a8:0xff222324));
    edge.addColour(.71,C(chrome?0xfffaf9f3:0xff101114));edge.addColour(.961,C(chrome?0xff77787c:0xff0b0c0d));
    g.setGradientFill(edge);g.fillPath(shoe);
    g.setColour(C(hover?0xffffc976:chrome?0xfffbf9f3:0xff606063));g.strokePath(shoe,juce::PathStrokeType(1.15f));
    const float rim=w*(chrome?.056f:.043f),end=h*(chrome?.042f:.033f);
    const auto mat=shape(rim,end);
    g.setColour(C(0xff09090a));g.strokePath(mat,juce::PathStrokeType(w*.025f));
    const Rect rubber(x-heel+rim,y+end,(heel-rim)*2.f,b-y-end*2);
    {
        const G::ScopedSaveState clipped(g);
        g.reduceClipRegion(mat);
        g.setGradientFill({C(0xff3e3e41),x-toe,y,C(0xff141417),x+heel,b,false});
        g.fillPath(mat);
        // Longitudinal ribs run from toe to heel. The V-style mat has two
        // fine banks around the central cartouche. The 535 has heavier ribs.
        const float pitch=w/(chrome?27.f:20.f);
        juce::Path ribs;
        for(int i=-14;i<=14;++i) {
            const float u=x+float(i)*pitch;
            ribs.addRectangle(u,y,pitch*.34f,h);
        }
        g.setColour(C(0x685b6064));g.fillPath(ribs,juce::AffineTransform::translation(pitch*.29f,0));
        g.setColour(C(0xe007080a));g.fillPath(ribs);
        const auto mark=rubber.withSizeKeepingCentre(rubber.getWidth()*(chrome?.75f:.87f),
                                                      rubber.getHeight()*(chrome?.59f:.255f));
        g.setColour(C(0xff555556));g.fillRoundedRectangle(mark.translated(0,1.6f),2);
        g.setColour(C(0xff070709));g.fillRoundedRectangle(mark.expanded(.7f),2);
        g.setColour(C(chrome?0xff252528:0xff1b1c1e));g.fillRoundedRectangle(mark.reduced(1.4f),1.4f);
        auto emblem=mark.reduced(w*.035f);
        if(chrome) {
            // Three inlaid letters keep the vertical vintage layout without
            // replacing the product's own name or its original claw engraving.
            auto letters=emblem.removeFromTop(emblem.getHeight()*.69f);
            const float step=letters.getHeight()/3;
            for(int i=0;i<3;++i) {
                const auto box=letters.removeFromTop(step);
                g.setFont(juce::Font(juce::FontOptions(step*.94f,juce::Font::bold)).withHorizontalScale(1.27f));
                g.setColour(C(0xff08080a));g.drawText(juce::String::charToString("WAH"[i]),box.translated(0,1.6f),juce::Justification::centred,false);
                g.setColour(C(0xffedece3));g.drawText(juce::String::charToString("WAH"[i]),box,juce::Justification::centred,false);
                g.setColour(C(0xff111114));g.drawLine(box.getX(),box.getBottom(),box.getRight(),box.getBottom(),1.8f);
            }
        }
        g.setOpacity(chrome?.98f:.87f);
        g.setImageResamplingQuality(G::highResamplingQuality);
        g.drawImage(print,emblem.reduced(.5f,1.f),juce::RectanglePlacement::centred);
        g.setOpacity(1.f);
        g.setGradientFill({C(0x1cfefbf2),x,y,C(0x14000000),x,b,false});g.fillPath(mat);
    }
    g.setColour(C(0xff0a0a0b));g.strokePath(mat,juce::PathStrokeType(1.1f));
    const float point=b-end-t*(b-y-2*end),side=x+heel+(toe-heel)*t;
    g.setColour(C(0xff090a0b));g.fillRoundedRectangle(side-11,point-3.4f,11,6.8f,1.6f);
    g.setColour(C(hover?0xffffeed4:0xffffba59));g.fillRoundedRectangle(side-9,point-1.4f,8,2.8f,.9f);
}
} // namespace spectralforge::pedalStudio::classicWah
