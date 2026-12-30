#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PedalGeometry.h"
#include <cmath>

namespace spectralforge::pedalStudio {
namespace casting {
using Colour=juce::Colour;
using Rect=juce::Rectangle<float>;
using Graphics=juce::Graphics;
using Path=juce::Path;
using Gradient=juce::ColourGradient;

// The same physical outline is used for the sole, sidewall, bevel and paint
// mask. In particular, nothing opaque fills the corners around the disc.
inline Path contour(Rect r,Shape shape,int model) {
    Path p;
    const float x=r.getX(),y=r.getY(),right=r.getRight(),bottom=r.getBottom();
    switch(shape) {
        case Shape::round: p.addEllipse(r);break;
        case Shape::square: p.addRoundedRectangle(r,model==3?2.2f:4.f);break;
        case Shape::box: p.addRoundedRectangle(r,8.f);break;
        case Shape::mini: p.addRoundedRectangle(r,5.f);break;
        case Shape::wide: p.addRoundedRectangle(r,model==19 || model==20?6.f:3.5f);break;
        case Shape::split: p.addRoundedRectangle(r,4.f);break;
        case Shape::rack: p.addRoundedRectangle(r,2.f);break;
        case Shape::compact:
            p.addRoundedRectangle(r,model==1?8.f:4.f);
            break;
        case Shape::wedge:
        case Shape::slope: {
            const float toe=shape==Shape::slope?0.f:model==2?4.f:2.f;
            const float heel=shape==Shape::slope?4.f:0.f;
            p.addQuadrilateral(x+toe,y,right-toe,y,right-heel,bottom,x+heel,bottom);
            return p.createPathWithRoundedCorners(model==2?10.f:5.f);
        }
        case Shape::bevel: {
            constexpr float cut=8.f;
            p.startNewSubPath(x+cut,y);p.lineTo(right-cut,y);
            p.lineTo(right,y+cut);p.lineTo(right,bottom-cut);
            p.lineTo(right-cut,bottom);p.lineTo(x+cut,bottom);
            p.lineTo(x,bottom-cut);p.lineTo(x,y+cut);p.closeSubPath();
            return p.createPathWithRoundedCorners(2.f);
        }
        case Shape::treadle: {
            const float dy=r.getHeight();
            const float lip=model==51?2.f:6.f;
            const float waist=model==51?0.f:model==43?3.f:5.f;
            p.startNewSubPath(x+lip,y);p.lineTo(right-lip,y);
            p.lineTo(right,y+16);p.lineTo(right-waist,y+.4f*dy);
            p.lineTo(right,y+.48f*dy);p.lineTo(right,y+.56f*dy);
            p.lineTo(right-waist,y+.62f*dy);p.lineTo(right,bottom-14);
            p.lineTo(right-lip,bottom);p.lineTo(x+lip,bottom);
            p.lineTo(x,bottom-14);p.lineTo(x+waist,y+.62f*dy);
            p.lineTo(x,y+.56f*dy);p.lineTo(x,y+.48f*dy);
            p.lineTo(x+waist,y+.4f*dy);p.lineTo(x,y+16);p.closeSubPath();
            return p.createPathWithRoundedCorners(model==51?3.f:8.f);
        }
    }
    return p;
}

inline void fastener(Graphics& g,float x,float y,float radius) {
    g.setColour(Colour(0xbe100c09));
    g.fillEllipse(x-radius-.8f,y-radius-.4f,2*radius+1.6f,2*radius+1.8f);
    Gradient chrome(Colour(0xff62534b),x-radius,y-radius,Colour(0xff201c1b),x+radius,y+radius,false);
    chrome.addColour(.26,Colour(0xfffff3d6));chrome.addColour(.57,Colour(0xff918475));
    chrome.addColour(.86,Colour(0xffd2bc9e));
    g.setGradientFill(chrome);g.fillEllipse(x-radius,y-radius,2*radius,2*radius);
    g.setColour(Colour(0xff211b18));
    const auto d=radius*.64f;
    g.drawLine(x-d,y+d*.6f,x+d,y-d*.6f,1.2f);
    g.drawLine(x-d*.6f,y-d,x+d*.6f,y+d,1.f);
}

// Local, model-seeded nicks follow the edge rather than the slot's bounding
// rectangle. They stay on the same corner after a change of lane or scale.
inline void patina(Graphics& g,const Path& rim,int model) {
    juce::Random random(6701+model);
    Path exposed,chips;
    juce::PathFlatteningIterator edges(rim);
    while(edges.next()) {
        const float dx=edges.x2-edges.x1,dy=edges.y2-edges.y1;
        const float length=std::hypot(dx,dy);
        for(float s=.33f;s<length;s+=.86f) {
            if(random.nextFloat()>.21f)continue;
            const float x=edges.x1+dx*s/length+random.nextFloat()-.5f;
            const float y=edges.y1+dy*s/length+random.nextFloat()-.5f;
            const float r=.2f+.68f*random.nextFloat();
            chips.addEllipse(x-r,y-r,2*r,2*r);
            exposed.addEllipse(x-r,y-r,.96f*r,1.3f*r);
        }
    }
    g.setColour(Colour(0x88523720));g.fillPath(chips);
    g.setColour(Colour(0xdbffe5bd));g.fillPath(exposed);
}

// Horizontal jack barrels occupy just the gap between a shell and its cable.
// The two-row treadle gets its plugs from the active lane at board level.
inline void jacks(Graphics& g,Rect body) {
    const float y=body.getCentreY();
    for(float x:{body.getX()-6.f,body.getRight()-7.f}) {
        Gradient metal(Colour(0xff17130e),x,y-9,Colour(0xff201e1c),x,y+9,false);
        metal.addColour(.13,Colour(0xffb08b5a));metal.addColour(.23,Colour(0xffffebbc));
        metal.addColour(.32,Colour(0xff977652));metal.addColour(.68,Colour(0xff35281e));
        metal.addColour(.84,Colour(0xffe0bf8f));
        g.setColour(Colour(0xb8000000));g.fillRoundedRectangle(x-.8f,y-9.7f,14.6f,21.f,2);
        g.setGradientFill(metal);g.fillRoundedRectangle(x,y-9,13,18,1.6f);
        g.setColour(Colour(0x89130e0b));
        for(float k:{2.f,10.f})g.drawLine(x+k,y-9,x+k,y+9,1.2f);
    }
}

inline void detailing(Graphics& g,int model,const Layout& l,Rect r) {
    const float x=r.getX(),y=r.getY(),right=r.getRight(),bottom=r.getBottom();
    const auto ink=print(model);
    if(l.shape==Shape::compact) {
        // Keep the printing area clear between the recessed control well
        // and the two hinge pins. Pale legends can sit on a darker tray.
        const auto tray=Rect(x+4.f,y+4.f,r.getWidth()-8.f,float(l.art.getY())-y-5.f);
        g.setColour(Colour(0x8affebc7));g.drawRoundedRectangle(tray.translated(0,1),3.f,1.f);
        g.setColour(Colour(0xbb110f0c));g.drawRoundedRectangle(tray,3.f,1.3f);
        g.setGradientFill({Colour(dark(model)?0xab111113:0x3022110f),x,y,
                           Colour(dark(model)?0x63111213:0x0514100b),x,tray.getBottom(),false});
        g.fillRoundedRectangle(tray,3.f);
        const auto sill=float(l.foot.getY());
        for(float side:{float(l.foot.getX())-3.f,float(l.foot.getRight())+3.f}) {
            g.setColour(Colour(0x85080604));g.fillRoundedRectangle(side-2.6f,sill-4,5.2f,12,2.f);
            g.setGradientFill({Colour(0xffdfd0b9),side-2.f,sill,Colour(0xff443329),side+2.f,sill,false});
            g.fillRoundedRectangle(side-2.f,sill-3,4,9,1.f);
        }
    } else if(l.shape==Shape::rack) {
        for(float side:{x+5.f,right-5.f}){
            g.setGradientFill({Colour(0x80f8ecd7),side-3.f,y,Colour(0x960a0808),side+3.f,y,false});
            g.fillRect(side-3.f,y,6.f,r.getHeight());
            for(float centre:{y+10.f,bottom-10.f})fastener(g,side,centre,2.5f);
        }
    } else if(l.shape==Shape::treadle) {
        const auto tread=l.controls[0].area.toFloat();
        const float mid=tread.getY()+.56f*tread.getHeight();
        const bool sideControls=tread.getX()-x>30.f;
        const float inboard=sideControls?tread.getX()-5.f:x+6.f;
        if(sideControls) {
            // The controls sit to the left of the moving treadle.
            g.setColour(Colour(0x66150c09));
            g.fillRoundedRectangle(inboard-1,tread.getY()-5,tread.getWidth()+12,tread.getHeight()+10,6);
        }
        for(float side:{inboard,right-6.f}) {
            const float rail=sideControls?3.f:5.f;
            g.setGradientFill({Colour(0x9dfce7ca),side-rail*.5f,y,Colour(0xe3090704),side+rail*.5f,y,false});
            g.fillRoundedRectangle(side-rail*.5f,tread.getY()-5,rail,tread.getHeight()+10,1.5f);
            g.setColour(Colour(0xff161414));g.fillRoundedRectangle(side-6.f,mid-12.f,12.f,24.f,4.f);
            fastener(g,side,mid,4.6f);
            for(float centre:{tread.getY()+4.f,tread.getBottom()-4.f})fastener(g,side,centre,2.4f);
        }
    } else if(l.shape==Shape::round) {
        g.setColour(Colour(0x8b300900));g.drawEllipse(r.reduced(6.f),1.6f);
        g.setColour(Colour(0x64ffe8cf));g.drawEllipse(r.reduced(7.f),.9f);
    } else if(model==3) {
        g.setColour(ink.withAlpha(.94f));g.drawRoundedRectangle(r.reduced(6.f),3.f,1.65f);
    } else if(l.shape==Shape::split) {
        g.setColour(enamel(design(model).accent).withAlpha(.13f));
        g.fillRect(r.withLeft(r.getCentreX()));
        g.setColour(Colour(0x650e0a08));g.drawLine(r.getCentreX(),y,r.getCentreX(),bottom,1.f);
    } else if(l.shape==Shape::wide || l.shape==Shape::bevel || model==2) {
        for(float side:{x+6.f,right-6.f})
            for(float centre:{y+7.f,bottom-7.f})fastener(g,side,centre,1.85f);
    }
    if(model==12 || model==13) {
        for(int i=0;i<3;++i) {
            g.setColour(Colour(i==0?0xff8e2917:i==1?0xffda6814:0xfff5ba42));
            for(float side:{x+4.f,right-8.f})
                g.fillRect(side,r.getCentreY()+float((model==12?i:2-i)-1)*13.f,4.f,13.f);
        }
    }
}
} // namespace casting

// Only the static metal is cached. Moving parts and their shadows are painted
// on the finished enamel by the live controls, never on a rectangular patch.
inline void paintCasting(juce::Graphics& g,int model,const Layout& l,const juce::Image& finish) {
    using namespace casting;
    const Graphics::ScopedSaveState saved(g);
    const Rect body=l.body.toFloat();
    if(body.isEmpty())return;
    const auto base=enamel(design(model).enamel);
    const auto shape=l.shape;
    const int depth=shape==Shape::round?4:shape==Shape::wedge || shape==Shape::slope?7:shape==Shape::mini?3:5;
    const auto top=body.withTrimmedBottom(float(depth));
    const auto outer=contour(top,shape,model);
    for(float spread:{4.f,2.5f,1.f}) {
        g.setColour(Colour(0x4b050302));
        g.fillPath(contour(body.expanded(spread).translated(1.f,2.6f),shape,model));
    }
    if(shape!=Shape::treadle)jacks(g,body);
    const float x=top.getX(),y=top.getY(),right=top.getRight(),bottom=top.getBottom();
    // Cast wall, exposed metal along the lower seam and a dark gasket.
    Gradient wall(base.darker(1.25f),x,y,base.darker(2.6f),right,y,false);
    wall.addColour(.04,base.interpolatedWith(Colour(0xfffae6c0),.38f));
    wall.addColour(.13,base.darker(.9f));wall.addColour(.74,base.darker(1.8f));
    wall.addColour(.96,base.darker(.4f));
    for(int dy=depth;dy>0;--dy) {
        if(dy==depth || dy==2)g.setColour(Colour(0xff160f0c));
        else g.setGradientFill(wall);
        g.fillPath(outer,juce::AffineTransform::translation(0,float(dy)));
    }
    Gradient rim(Colour(0xfff3ddbb),x,y,base.darker(2.f),right,bottom,false);
    rim.addColour(.2,base.brighter(.55f));rim.addColour(.48,base);
    rim.addColour(.85,base.darker(.55f));
    g.setGradientFill(rim);g.fillPath(outer);
    const float bevel=shape==Shape::round?5.5f:shape==Shape::wedge?3.9f:3.f;
    const auto inset=contour(top.reduced(bevel),shape,model);
    g.setGradientFill({Colour(0xfffdefd7),x,y,Colour(0x5b170c03),right,bottom,false});
    g.strokePath(contour(top.reduced(1.15f),shape,model),juce::PathStrokeType(1.15f));
    g.setColour(Colour(0x65150c07));g.strokePath(inset,juce::PathStrokeType(1.f));
    {
        const Graphics::ScopedSaveState coated(g);
        g.reduceClipRegion(inset);
        g.setColour(base);g.fillRect(top);
        if(finish.isValid()) {
            // Exclude the rectangular rim of the source texture. The new rim
            // follows the actual model silhouette, including angled corners.
            const auto crop=finish.getBounds().reduced(20,24).withTrimmedBottom(20);
            g.setOpacity(1.f);
            g.drawImage(finish.getClippedImage(crop),top,juce::RectanglePlacement::stretchToFit);
        }
        Gradient light(Colour(0x2cfff2d6),x,y,Colour(0x40100702),right,bottom,false);
        light.addColour(.42,Colour(0x00fff5e0));light.addColour(.73,Colour(0x0e2c1709));
        g.setGradientFill(light);g.fillRect(top);
    }
    if(model==43) {
        const Graphics::ScopedSaveState polished(g);
        g.reduceClipRegion(inset);
        Gradient chrome(Colour(0x88474543),x,y,Colour(0x9039332c),right,bottom,false);
        chrome.addColour(.22,Colour(0x85cdc6b5));chrome.addColour(.42,Colour(0x94251f1b));
        chrome.addColour(.65,Colour(0x857a7268));chrome.addColour(.82,Colour(0xb923201f));
        g.setGradientFill(chrome);g.fillPath(inset);
    }
    patina(g,inset,model);
    g.reduceClipRegion(outer);
    detailing(g,model,l,top);
}
} // namespace spectralforge::pedalStudio
