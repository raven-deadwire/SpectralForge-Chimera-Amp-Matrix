#pragma once

#include <juce_graphics/juce_graphics.h>
#include "PedalDesigns.h"
#include <cmath>

namespace spectralforge::pedalStudio {
namespace hardware {
using Colour=juce::Colour;
using Rect=juce::Rectangle<float>;
using Graphics=juce::Graphics;

// Fixed studio light and machining are independent of the live dial angle.
// JUCE owns and expires the small supersampled images, even across editors.
template<typename Paint>
inline void part(Graphics& g,Rect bounds,int id,int width,int height,Paint paint) {
    const juce::int64 key=0x5346505245485700LL+id;
    auto image=juce::ImageCache::getFromHashCode(key);
    if(image.isNull()) {
        image=juce::Image(juce::Image::ARGB,width*3,height*3,true,juce::SoftwareImageType{});
        {
            Graphics layer(image);
            layer.addTransform(juce::AffineTransform::scale(3.f));
            paint(layer);
        }
        juce::ImageCache::addImageToCache(image,key);
    }
    g.drawImage(image,bounds,juce::RectanglePlacement::stretchToFit);
}

inline Rect disc(float x,float y,float radius) {
    return {x-radius,y-radius,2*radius,2*radius};
}

inline void shadow(Graphics& g,float x,float y,float radius) {
    const float spread=radius*1.29f;
    const float cx=x+radius*.085f;
    juce::ColourGradient shade(Colour(0xe4090403),cx,y,Colour(0x00090403),cx+spread,y,true);
    shade.addColour(.69,Colour(0xd6090403));
    shade.addColour(.81,Colour(0x80090403));
    shade.addColour(.92,Colour(0x20090403));
    g.setGradientFill(shade);
    g.fillEllipse(disc(cx,y,spread));
}

// Alternating reflections from the warm left softbox, dark room and rim light.
inline juce::ColourGradient nickel(float left,float right) {
    juce::ColourGradient grad(Colour(0xff402514),left,0,Colour(0xff281b13),right,0,false);
    grad.addColour(.065,Colour(0xffe9be90));
    grad.addColour(.14,Colour(0xff734726));
    grad.addColour(.23,Colour(0xffffecd2));
    grad.addColour(.31,Colour(0xfffffff4));
    grad.addColour(.39,Colour(0xffbd926c));
    grad.addColour(.56,Colour(0xff805537));
    grad.addColour(.74,Colour(0xff23160f));
    grad.addColour(.86,Colour(0xffd3a477));
    grad.addColour(.91,Colour(0xfff5d7ac));
    return grad;
}

inline void plug(Graphics& g) {
    const auto sleeve=[&](float y,float w,float h,float r) {
        const Rect box{14-w*.5f,y,w,h};
        g.setColour(Colour(0xff110c08));
        g.fillRoundedRectangle(box.expanded(.7f),r+.7f);
        g.setGradientFill(nickel(box.getX(),box.getRight()));
        g.fillRoundedRectangle(box,r);
        g.setColour(Colour(0xc4fff0d5));
        g.drawHorizontalLine(juce::roundToInt(y),box.getX()+r,box.getRight()-r);
        g.setColour(Colour(0x990d0601));
        g.fillRect(box.getX()+.5f,box.getBottom()-1.4f,w-1,1.4f);
    };
    sleeve(1,17,12,2);
    sleeve(26,19,9,1);
    sleeve(35,15,7,1);
    sleeve(40,24,5,2);
    sleeve(10,24,18,2);
    // Two crossing sets of cuts, each with a lit and a recessed edge.
    const Graphics::ScopedSaveState clipped(g);
    g.reduceClipRegion(juce::Rectangle<int>{2,11,24,16});
    for(const float slope:{-1.f,1.f}) {
        juce::Path cuts;
        for(float x=-14;x<43;x+=3.2f) {
            cuts.startNewSubPath(x,10);
            cuts.lineTo(x+slope*13.f,28);
        }
        g.setColour(Colour(0xcb1e0e06));
        g.strokePath(cuts,juce::PathStrokeType(1.3f));
        g.setColour(Colour(0xbaffedd4));
        g.strokePath(cuts,juce::PathStrokeType(.72f),juce::AffineTransform::translation(0,-.92f));
    }
    g.setGradientFill({Colour(0x00ffeddc),15,0,Colour(0x990d0703),26,0,false});
    g.fillRect(2,11,24,16);
}

inline void cap(Graphics& g) {
    shadow(g,33,35,21.9f);
    g.setColour(Colour(0xff080605));
    g.fillEllipse(disc(32,34.6f,23));
    // A foreshortened ribbed wall below the raised cap.
    for(int i=-9;i<=9;++i) {
        const float theta=i*juce::MathConstants<float>::pi/19.f;
        const float x=32+22.4f*std::sin(theta),y=34+21.8f*std::cos(theta);
        const float width=2.65f*std::cos(theta);
        g.setGradientFill({Colour(0xff494039),x,y-9,Colour(0xff100e0c),x,y,false});
        g.drawLine(x,y-9,x,y,width);
        g.setColour(Colour(0x706e6153));
        g.drawLine(x-width*.4f,y-8,x-width*.4f,y-1,.52f);
    }
    g.setColour(Colour(0xff090807));
    g.fillEllipse(disc(32,29,22.65f));
    juce::ColourGradient shoulder(Colour(0xffe3c7a1),17,11,Colour(0xff060505),46,45,false);
    shoulder.addColour(.055,Colour(0xff5d5045));
    shoulder.addColour(.27,Colour(0xff24201e));
    shoulder.addColour(.53,Colour(0xff12110f));
    shoulder.addColour(.91,Colour(0xff2b2420));
    g.setGradientFill(shoulder);
    g.fillEllipse(disc(32,28.5f,22.1f));
    g.setColour(Colour(0xff090706));
    g.fillEllipse(disc(32,28.3f,20.6f));
    g.setGradientFill({Colour(0xff3c3735),20,14,Colour(0xff100f10),41,47,true});
    g.fillEllipse(disc(32,28.3f,20));
    // Fine fixed grain on the moulded face.
    juce::Random random(551);
    juce::Path grain;
    for(int i=0;i<1350;++i) {
        const float radius=19.65f*std::sqrt(random.nextFloat());
        const auto p=juce::Point<float>(32,28.3f).getPointOnCircumference(
            radius,juce::MathConstants<float>::twoPi*random.nextFloat());
        grain.addRectangle(p.x,p.y,.52f,.48f);
    }
    g.setColour(Colour(0x24c5ac95));
    g.fillPath(grain);
}

inline void lamp(Graphics& g,bool enabled) {
    const Rect bezel=disc(34,11,9.6f);
    shadow(g,34,12,9.2f);
    g.setGradientFill(nickel(bezel.getX(),bezel.getRight()));
    g.fillEllipse(bezel);
    g.setColour(Colour(0xff21110c));
    g.fillEllipse(bezel.reduced(1.f));
    if(enabled) {
        g.setGradientFill({Colour(0xeaff2a04),34,11,Colour(0x00ff4c06),34,22,true});
        g.fillEllipse(disc(34,11,11));
    }
    juce::ColourGradient glass(Colour(enabled?0xfffffbc5:0xff6d382d),33,10,
                               Colour(enabled?0xff810701:0xff190707),33,18,true);
    glass.addColour(.3,Colour(enabled?0xffffcd69:0xff4d1910));
    glass.addColour(.66,Colour(enabled?0xffff2911:0xff290e0e));
    g.setGradientFill(glass);
    g.fillEllipse(bezel.reduced(2.1f));
    g.setColour(Colour(enabled?0xfffff3ce:0x91fff5e9));
    g.fillEllipse(29.5f,5.8f,5.6f,2.6f);
    g.setColour(Colour(0x9efff7e3));
    g.fillEllipse(29.f,9.f,1.3f,1.3f);
}

inline void stomp(Graphics& g,bool pressed) {
    shadow(g,35,48,19.8f);
    // Mounting washer and the six bevels of the locknut.
    g.setColour(Colour(0xff140d08));
    g.fillEllipse(disc(34,48.7f,21.9f));
    g.setGradientFill(nickel(12,56));
    g.fillEllipse(disc(34,48,21.3f));
    g.setColour(Colour(0xff140c05));
    g.fillEllipse(disc(34,47.5f,20.1f));
    const auto vertex=[](int i,float radius) {
        return juce::Point<float>(34,46).getPointOnCircumference(radius,float(i)*juce::MathConstants<float>::pi/3.f);
    };
    constexpr juce::uint32 facets[]={0xffc89463,0xff6e4025,0xff241811,0xff916947,0xffe3b883,0xfffff5db};
    for(int i=0;i<6;++i) {
        juce::Path face;
        face.startNewSubPath(vertex(i,22));face.lineTo(vertex(i+1,22));
        face.lineTo(vertex(i+1,16));face.lineTo(vertex(i,16));face.closeSubPath();
        g.setColour(Colour(facets[i]));
        g.fillPath(face);
        g.setColour(Colour(0xff211409));
        g.drawLine({vertex(i,22),vertex(i+1,22)},.9f);
        g.setColour(Colour(0xaffff3dd));
        g.drawLine({vertex(i,21),vertex(i+1,21)},.65f);
    }
    g.setColour(Colour(0xff1a100a));
    g.fillEllipse(disc(34,46,18.5f));
    g.setGradientFill(nickel(16,52));
    g.fillEllipse(disc(34,45,17.7f));
    g.setColour(Colour(0xff130d08));
    g.fillEllipse(disc(34,45,16.1f));
    const float top=pressed?45.f:41.4f;
    g.setGradientFill(nickel(19,49));
    g.fillEllipse(disc(34,46,14.8f));
    g.fillRect(19.2f,top,29.6f,46.f-top);
    g.setGradientFill({Colour(0xfffffae9),24,top-11,Colour(0xff3b2110),42,top+12,false});
    g.fillEllipse(disc(34,top,15.4f));
    g.setColour(Colour(0xff42291b));
    g.fillEllipse(disc(34,top,14.1f));
    g.setGradientFill({Colour(0xffefd7b8),24,top-11,Colour(0xff886447),43,top+10,false});
    g.fillEllipse(disc(34,top,13.4f));
    // Non-periodic marks keep the brushed top free of moiré at 1x.
    juce::Random random(256);
    for(int i=0;i<2;++i) {
        juce::Path grain;
        for(int n=0;n<410;++n) {
            const float radius=12.6f*std::sqrt(random.nextFloat());
            const auto p=juce::Point<float>(34,top).getPointOnCircumference(
                radius,juce::MathConstants<float>::twoPi*random.nextFloat());
            grain.addRectangle(p.x-.5f,p.y-.23f,1.f,.46f);
        }
        g.setColour(Colour(i==0?0x411b100b:0x57fff7de));
        g.fillPath(grain);
    }
    g.setColour(Colour(0x96fff3d9));
    g.drawEllipse(disc(34,top,13.f),.72f);
}
} // namespace hardware

inline void cable(juce::Graphics& g,float x1,float x2,float y,float height) {
    if(height<=0 || std::abs(x2-x1)<.01f)return;
    const juce::Graphics::ScopedSaveState saved(g);
    const float scale=height/63.f;
    g.addTransform(juce::AffineTransform::scale(scale).translated(juce::jmin(x1,x2),y-height));
    const float span=std::abs(x2-x1)/scale;
    juce::Path arch;
    arch.startNewSubPath(0,25);
    arch.cubicTo(1,13,span*.24f,8,span*.5f,8);
    arch.cubicTo(span*.76f,8,span-1,13,span,25);
    const auto stroke=[&](float width,float offset,juce::uint32 colour) {
        g.setColour(juce::Colour(colour));
        g.strokePath(arch,juce::PathStrokeType(width,juce::PathStrokeType::curved,juce::PathStrokeType::rounded),
                     juce::AffineTransform::translation(0,offset));
    };
    stroke(23,6,0x34000000);
    stroke(20,5,0x55000000);
    stroke(18,4,0x70000000);
    stroke(16,0,0xff090809);
    stroke(14.5f,-.65f,0xff151315);
    stroke(13,-1,0xff1b191a);
    stroke(11,-1.8f,0xff211f20);
    stroke(9,-2.5f,0xff272526);
    stroke(7,-3,0xff2c2a2b);
    stroke(5,-3.5f,0xff313031);
    stroke(3,-4,0xff383738);
    juce::ColourGradient glint(juce::Colour(0xff99775a),0,0,juce::Colour(0xff574841),span,0,false);
    glint.addColour(.2,juce::Colour(0xff4e4b4a));
    glint.addColour(.64,juce::Colour(0xff363638));
    glint.addColour(.85,juce::Colour(0xff555356));
    g.setGradientFill(glint);
    g.strokePath(arch,juce::PathStrokeType(1.6f),juce::AffineTransform::translation(0,-5));
    g.setOpacity(1.f);
    for(float x:{0.f,span})hardware::part(g,{x-14.f,18.f,28.f,45.f},0,28,45,hardware::plug);
}

inline void dial(juce::Graphics& g,juce::Rectangle<float> bounds,float normalized,bool darkFace,bool highlight,Knob finish=Knob::black) {
    const float size=juce::jmin(bounds.getWidth(),bounds.getHeight());
    if(size<=0)return;
    const juce::Graphics::ScopedSaveState saved(g);
    g.addTransform(juce::AffineTransform::scale(size/64.f).translated(bounds.getCentreX()-size*.5f,bounds.getCentreY()-size*.5f));
    const juce::Point<float> centre(32,32);
    constexpr float sweep=juce::MathConstants<float>::pi*1.5f;
    const auto ink=juce::Colour(darkFace?0xffffeccb:0xff1a100a);
    for(int i=0;i<=16;++i) {
        const float angle=(float(i)/16.f-.5f)*sweep;
        const bool major=i%4==0;
        g.setColour(ink);
        g.drawLine({centre.getPointOnCircumference(25,angle),centre.getPointOnCircumference(major?31.6f:29.2f,angle)},major?1.95f:1.35f);
    }
    g.setOpacity(1.f);
    hardware::part(g,{0,0,64,64},1,64,64,hardware::cap);
    if(finish!=Knob::black) {
        constexpr juce::uint32 palette[]{0,0xfffae4b9,0xffd5a359,0xffcbd0d3,0xff467dc9,0xffc13c27,0xffdf8734,0xff842e1e};
        const auto metal=juce::Colour(palette[size_t(finish)]);
        g.setGradientFill({metal.brighter(.8f),22,12,metal.darker(.68f),42,45,false});
        g.fillEllipse(hardware::disc(32,28.3f,18.5f));
        g.setColour(metal);g.fillEllipse(hardware::disc(32,28.3f,15.6f));
    }
    const float angle=(juce::jlimit(0.f,1.f,normalized)-.5f)*sweep;
    const juce::Point<float> hub(32,28.3f);
    const juce::Line<float> index(hub.getPointOnCircumference(4,angle),hub.getPointOnCircumference(21.45f,angle));
    g.setColour(juce::Colour(0xff0b0805));
    g.drawLine(index,4.4f);
    const bool pale=finish==Knob::ivory || finish==Knob::chrome || finish==Knob::brass;
    g.setColour(juce::Colour(highlight?0xffffcf76:pale?0xff171413:0xfffff0d9));
    g.drawLine(index,3.1f);
    if(highlight)g.drawEllipse(hardware::disc(32,28.5f,21.6f),.85f);
}

inline void fader(juce::Graphics& g,juce::Rectangle<float> r,float value,bool hover) {
    using namespace hardware;
    if(r.getWidth()<4 || r.getHeight()<10)return;
    // Size the black cap from its own bay. The ten-band rack can have a
    // fractional pitch, so adjacent controls can differ by one pixel.
    const float width=juce::jmin(13.f,r.getWidth()-2.5f);
    const float height=juce::jmin(9.f,5.f+width*.31f);
    const float x=r.getCentreX(),travel=juce::jmax(0.f,r.getHeight()-height-3.f);
    const float y=r.getCentreY()+(.5f-juce::jlimit(0.f,1.f,value))*travel;
    for(int step=-4;step<=4;++step) {
        const float tickY=r.getCentreY()+float(step)*travel/8.f;
        const float half=r.getWidth()*(step==0?.49f:step%2==0?.39f:.31f);
        const auto tick=juce::Line<float>(x-half,tickY,x+half,tickY);
        g.setColour(Colour(0xbffce6ba));g.drawLine(tick,step==0?3.f:1.8f);
        g.setColour(Colour(0xff251912));g.drawLine(tick,step==0?1.5f:.8f);
    }
    const auto track=r.withSizeKeepingCentre(juce::jmin(4.f,width*.4f),travel+4);
    g.setColour(Colour(0xb6fff4de));g.fillRoundedRectangle(track.expanded(.7f),2);
    g.setColour(Colour(0xff0f0e0f));g.fillRoundedRectangle(track,1.5f);
    const Rect capFace(x-width*.5f,y-height*.5f,width,height);
    g.setColour(Colour(0xa4090503));g.fillRoundedRectangle(capFace.translated(0,1.2f),1.4f);
    g.setGradientFill({Colour(0xff5d5853),x,capFace.getY(),Colour(0xff100d0c),x,capFace.getBottom(),false});
    g.fillRoundedRectangle(capFace,1.3f);
    g.setColour(Colour(0xff16120f));g.drawRoundedRectangle(capFace,1.3f,.9f);
    g.setColour(Colour(0xcff5dbc1));g.drawLine(capFace.getX()+1,capFace.getY()+1,capFace.getRight()-1,capFace.getY()+1,.7f);
    g.setColour(Colour(hover?0xffffab3c:0xffffedc4));
    g.fillRoundedRectangle(capFace.withSizeKeepingCentre(width-1.3f,1.9f),.6f);
}

} // namespace spectralforge::pedalStudio

#include "PedalActuators.h"
