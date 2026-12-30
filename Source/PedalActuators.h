#pragma once
#include "PedalGeometry.h"
#include "PedalStudioHardware.h"

namespace spectralforge::pedalStudio {
inline void pilot(juce::Graphics& g,juce::Rectangle<float> bounds,bool enabled) {
    using namespace hardware;
    const float size=juce::jmin(bounds.getWidth(),bounds.getHeight());
    if(size<=0)return;
    const Graphics::ScopedSaveState saved(g);
    g.setOpacity(1.f);
    part(g,disc(bounds.getCentreX(),bounds.getCentreY(),size*.5f),6+int(enabled),26,26,
         [enabled](Graphics& layer){
             layer.addTransform(juce::AffineTransform::translation(-21.f,2.f));
             lamp(layer,enabled);
         });
}

namespace hardware {
// Pressed rubber, with a recessed grip and individual raised ribs.
inline void grip(Graphics& g,Rect face,float spacing,bool vertical) {
    g.setColour(Colour(0xff080808));g.fillRoundedRectangle(face,3);
    const auto inner=face.reduced(1.5f);
    g.setGradientFill({Colour(0xff3a3733),inner.getX(),inner.getY(),
                       Colour(0xff0e0d0d),inner.getRight(),inner.getBottom(),false});
    g.fillRoundedRectangle(inner,2);
    juce::Path grooves;
    if(vertical) {
        for(float x=inner.getX()+3;x<inner.getRight()-2;x+=spacing)
            grooves.addRectangle(x,inner.getY()+2,spacing*.5f,inner.getHeight()-4);
    } else {
        for(float y=inner.getY()+3;y<inner.getBottom()-2;y+=spacing)
            grooves.addRectangle(inner.getX()+2,y,inner.getWidth()-4,spacing*.5f);
    }
    g.setColour(Colour(0x935c5853));
    g.fillPath(grooves,juce::AffineTransform::translation(.8f,.9f));
    g.setColour(Colour(0xcf060507));g.fillPath(grooves);
}

inline void hinged(Graphics& g,Rect bounds,Actuator kind,int model,bool enabled,bool pressed,bool highlight) {
    const bool rocker=kind==Actuator::rocker;
    const bool toe=kind==Actuator::toe;
    const float depth=pressed?1.f:rocker?3.f:5.f;
    const auto shell=bounds.reduced(1);
    const auto lid=shell.withTrimmedBottom(5).translated(0,5-depth);
    g.setColour(Colour(0xcc0b0705));g.fillRoundedRectangle(shell.expanded(1),5);
    g.setGradientFill(nickel(shell.getX(),shell.getRight()));g.fillRoundedRectangle(shell,4);
    g.setColour(Colour(0x960d0806));g.fillRoundedRectangle(shell,4);
    const auto paint=kind==Actuator::pad?enamel(design(model).enamel):Colour(0xff514b46);
    g.setGradientFill({paint.brighter(.52f),lid.getX(),lid.getY(),paint.darker(.75f),lid.getRight(),lid.getBottom(),false});
    g.fillRoundedRectangle(lid,4);
    const auto face=lid.reduced(rocker || toe?2.f:4.f);
    if(rocker) {
        const float x=face.getCentreX(),y=face.getCentreY();
        const auto red=Colour(enabled?0xffad2c1d:0xff272322);
        g.setGradientFill({red.brighter(.6f),x,enabled?face.getY():face.getBottom(),
                           red.darker(.75f),x,enabled?face.getBottom():face.getY(),false});
        g.fillRoundedRectangle(face,2);
        g.setColour(Colour(0xffeadfc8));g.drawLine(x,y-7,x,y-1,1.4f);
        g.drawEllipse(disc(x,y+4,2.7f),1.25f);
    } else {
        grip(g,face,kind==Actuator::bar?4.f:5.f,kind==Actuator::bar || model==26 || model==38);
        if(kind==Actuator::pad) {
            const auto latch=disc(shell.getCentreX(),shell.getBottom()-3.2f,3.8f);
            g.setColour(Colour(0xff100c08));g.fillEllipse(latch.expanded(1));
            g.setGradientFill(nickel(latch.getX(),latch.getRight()));g.fillEllipse(latch);
            g.setColour(Colour(0xff281908));
            g.drawLine(latch.getCentreX()-2,latch.getCentreY()+1,latch.getCentreX()+2,latch.getCentreY()-1,1.2f);
        }
    }
    g.setColour(Colour(highlight?0xffffd891:0x70f2dcb7));
    g.drawRoundedRectangle(lid,4,highlight?1.5f:.8f);
}
} // namespace hardware

inline void foot(juce::Graphics& g,juce::Rectangle<float> bounds,bool enabled,bool pressed,bool highlight,
                 int model,bool auxiliary=false) {
    using namespace hardware;
    const float size=juce::jmin(bounds.getWidth(),bounds.getHeight());
    if(size<=0)return;
    const Graphics::ScopedSaveState saved(g);
    const auto kind=auxiliary?Actuator::soft:layout(model).actuator;
    if(kind==Actuator::pad || kind==Actuator::bar || kind==Actuator::rocker || kind==Actuator::toe) {
        hinged(g,bounds,kind,model,enabled,pressed,highlight);
        return;
    }
    // The washer sits at (34,48) in the original metal drawing. Crop its
    // transparent margin independently from the pilot, which has its own bay.
    g.addTransform(juce::AffineTransform::scale(size/54.f).translated(bounds.getCentreX()-size*.5f,bounds.getCentreY()-size*.5f));
    g.setOpacity(1.f);
    part(g,{0,0,54,54},8+int(pressed),54,54,[pressed](Graphics& layer){
        layer.addTransform(juce::AffineTransform::translation(-7.f,-20.f));
        stomp(layer,pressed);
    });
    const float y=pressed?25.f:21.4f;
    if(kind==Actuator::soft) {
        g.setColour(Colour(0xff171516));g.fillEllipse(disc(27,y,14.4f));
        g.setGradientFill({Colour(0xff555251),18,y-9,Colour(0xff100f10),35,y+10,false});
        g.fillEllipse(disc(27,y,13.f));
        g.setColour(Colour(0xff161315));g.drawEllipse(disc(27,y,10.5f),1.f);
    } else if(kind==Actuator::plunger) {
        const auto capFace=disc(27,y,11.2f);
        g.setGradientFill(nickel(capFace.getX(),capFace.getRight()));g.fillEllipse(capFace);
        g.setGradientFill({Colour(0xfffffaf1),23,y-6,Colour(0xff846957),30,y+9,false});
        g.fillEllipse(capFace.reduced(1.75f));
    }
    if(highlight) {
        g.setColour(Colour(0xffffd891));g.drawEllipse(disc(27,y,15.2f),1.6f);
    }
    if(auxiliary)pilot(g,disc(27,y,9),enabled);
}

inline void treadle(juce::Graphics& g,juce::Rectangle<float> bounds,float value,bool hover,int model) {
    using namespace hardware;
    if(bounds.isEmpty())return;
    const Graphics::ScopedSaveState saved(g);
    const float t=juce::jlimit(0.f,1.f,value);
    const float x=bounds.getCentreX(),w=bounds.getWidth();
    const float top=bounds.getY()+4.f+12.f*(1.f-t),bottom=bounds.getBottom()-4.f-12.f*t;
    const float toe=w*(.47f-.049f*t),heel=w*(.416f+.05f*t);
    const auto outline=[&](float inset) {
        juce::Path shape;
        shape.addQuadrilateral(x-toe+inset,top+inset,x+toe-inset,top+inset,
                               x+heel-inset,bottom-inset,x-heel+inset,bottom-inset);
        return shape.createPathWithRoundedCorners(8.f-inset);
    };
    const auto plate=outline(0.f);
    const float lift=3.f+10.f*t;
    g.setColour(Colour(0xcc050303));g.fillPath(plate,juce::AffineTransform::translation(2,lift+2));
    g.setGradientFill(nickel(x-w*.5f,x+w*.5f));
    g.fillPath(plate,juce::AffineTransform::translation(0,lift));
    g.setGradientFill({Colour(0xffb3a38e),bounds.getX(),top,Colour(0xff24201e),bounds.getRight(),bottom,false});
    g.fillPath(plate);
    g.setColour(Colour(hover?0xffffcb79:0xffe7d1ac));g.strokePath(plate,juce::PathStrokeType(1.4f));
    {
        const Graphics::ScopedSaveState clipped(g);
        g.reduceClipRegion(outline(4.f));
        const float inset=4.f+.5f*w-juce::jmax(toe,heel);
        const auto mat=Rect(bounds.getX()+inset,top+5,w-2*inset,bottom-top-10);
        // A low-profile centre rib divides the rubber dies. The position
        // indicator lives on the edge, clear of the tread under the foot.
        if(model==43) {
            grip(g,mat,5.2f,true);
        } else {
            const float gap=model==51?3.f:1.7f;
            const float pivot=mat.getY()+mat.getHeight()*(model==51?.55f:.48f);
            grip(g,mat.withBottom(pivot-gap),model==51?4.f:5.f,false);
            grip(g,mat.withTop(pivot+gap),model==51?4.f:5.f,false);
        }
        const Colour light(0x3953473c),shade(0x99010000);
        g.setGradientFill({light.interpolatedWith(shade,t),x,top,shade.interpolatedWith(light,t),x,bottom,false});
        g.fillPath(plate);
    }
    const float from=top+12.f,to=bottom-12.f,indicator=to-t*(to-from);
    const float edge=x+(toe+(heel-toe)*(indicator-top)/(bottom-top))-4.f;
    g.setColour(Colour(0xd912100d));g.fillRoundedRectangle(edge-11,indicator-4,14,8,2);
    g.setColour(Colour(hover?0xffffefc2:0xffffb553));
    g.fillRoundedRectangle(edge-9,indicator-1.5f,11,3,1.2f);
}
} // namespace spectralforge::pedalStudio
