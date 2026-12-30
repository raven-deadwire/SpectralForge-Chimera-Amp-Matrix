#pragma once
#include "PedalGeometry.h"
#include "PedalClassicWah.h"
#include "PedalDynamicWah.h"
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
// The long chrome pedal has a real toggle above the toe and two silver
// latching switches at the heel. The pilot beside each latch follows its bank.
inline juce::ColourGradient steel(float x,float right) {
    juce::ColourGradient metal(Colour(0xff323438),x,0,Colour(0xff232a2e),right,0,false);
    metal.addColour(.05,Colour(0xffd3d6d7));metal.addColour(.19,Colour(0xff7d8384));
    metal.addColour(.29,Colour(0xfffafcf9));metal.addColour(.46,Colour(0xffe8e7df));
    metal.addColour(.54,Colour(0xff85888b));metal.addColour(.68,Colour(0xff353b41));
    metal.addColour(.79,Colour(0xffb8c1c6));metal.addColour(.9,Colour(0xffffffff));
    return metal;
}
inline void powerSwitch(Graphics& g,Rect bounds,bool on,bool down,bool highlight,bool stompSwitch) {
    const float size=juce::jmin(bounds.getWidth(),bounds.getHeight());
    g.addTransform(juce::AffineTransform::scale(size/40.f).translated(bounds.getCentreX(),bounds.getCentreY()));
    const float cy=stompSwitch?3.f:0.f;
    const float r=stompSwitch?14.4f:11.2f;
    shadow(g,1,cy+1,r);
    juce::Path nut;
    nut.addPolygon({0,cy},6,r,juce::MathConstants<float>::pi*.15f);
    g.setGradientFill(steel(-r,r));g.fillPath(nut);
    g.setColour(Colour(0xff4e504d));g.strokePath(nut,juce::PathStrokeType(.85f));
    g.setColour(Colour(0xff16191b));g.fillEllipse(disc(0,cy,.75f*r));
    if(stompSwitch) {
        const float y=down?cy:cy-4.5f;
        g.setGradientFill(steel(-10,10));g.fillRoundedRectangle(-10,y-5,20,cy-y+14,6.f);
        g.setColour(Colour(0xff363637));g.fillEllipse(disc(0,y,10.8f));
        g.setGradientFill(steel(-10,10));g.fillEllipse(disc(0,y,10.2f));
        g.setGradientFill({Colour(0xfffffdf5),-6,y-6,Colour(0xff87847a),5,y+10,false});
        g.fillEllipse(disc(0,y,8.4f));
        g.setColour(Colour(0xff666258));g.drawEllipse(disc(0,y,8.6f),.6f);
        if(highlight) {g.setColour(Colour(0xffffc168));g.drawEllipse(disc(0,y,10.4f),1.4f);}
        pilot(g,disc(0,-15.1f,4.5f),on);
    } else {
        const float y=on?-11.f:11.f;
        g.setGradientFill(steel(-4,4));g.fillRoundedRectangle(-3.5f,juce::jmin(0.f,y)-2,7,15,3);
        g.fillEllipse(disc(0,y,5.2f));
        g.setColour(Colour(0xff232320));g.drawEllipse(disc(0,y,5.3f),.8f);
        g.setColour(Colour(highlight?0xffffd788:0xffe8e6d9));g.fillEllipse(disc(-.6f,y-.8f,3.7f));
    }
}

// Both the ink and the fine transverse ribs are attached to the treadle.
// Let the toe recede with the pedal and reveal the polished heel edge.
inline void powerRocker(Graphics& g,Rect bounds,float t,bool hover,const juce::Image& ink) {
    const float w=bounds.getWidth(),h=bounds.getHeight(),x=bounds.getCentreX();
    const float top=bounds.getY()+1.f+h*.038f*(1.f-t);
    const float bottom=bounds.getBottom()-h*(.017f+.037f*t);
    const float toe=w*(.498f-.016f*t),heel=w*(.31f+.024f*t);
    const float lift=h*(.012f+.033f*t);
    const float bevel=w*.022f;
    const auto outline=[&](float inset) {
        juce::Path p;
        p.addQuadrilateral(x-toe+inset,top+inset,x+toe-inset,top+inset,
                           x+heel-inset,bottom-inset,x-heel+inset,bottom-inset);
        return p.createPathWithRoundedCorners(2.1f);
    };
    const auto frame=outline(0);
    g.setColour(Colour(0xac080b0e));g.fillPath(frame,juce::AffineTransform::translation(1,lift+1.3f));
    g.setGradientFill(steel(x-heel,x+heel));
    g.fillPath(frame,juce::AffineTransform::translation(0,lift));
    g.setColour(Colour(0x97101012));g.drawLine(x-heel,bottom+lift-1,x+heel,bottom+lift-1,1.6f);
    g.setGradientFill({Colour(0xff4d5053),x,top,Colour(0xffe3ded2),x,bottom,false});
    g.fillPath(frame);
    g.setColour(Colour(0xff24272a));g.strokePath(frame,juce::PathStrokeType(1.4f));
    g.setColour(Colour(hover?0xffffd198:0xfff9f9f3));g.strokePath(outline(1.45f),juce::PathStrokeType(1.5f));
    const auto grip=outline(bevel);
    {
        const Graphics::ScopedSaveState clipped(g);
        g.reduceClipRegion(grip);
        g.setGradientFill({Colour(0xff191b1c),x-toe,top,Colour(0xff08090a),x+heel,bottom,false});
        g.fillPath(grip);
        const float spacing=juce::jmax(2.55f,h*.0106f);
        juce::Path ribs;
        for(float y=top+bevel;y<bottom;y+=spacing)
            ribs.addRectangle(x-toe,y,toe*2,spacing*.48f);
        g.setColour(Colour(0xff292929));g.fillPath(ribs);
        const float inkHeight=juce::jmin((bottom-top)*.925f,w*1.56f);
        const auto dst=Rect(inkHeight*.5f,inkHeight).withCentre({x,(top+bottom)*.5f-h*.012f});
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.drawImage(ink,dst,juce::RectanglePlacement::centred);
        g.setColour(Colour(0x3108090a));g.fillPath(ribs);
        g.setGradientFill({Colour(0x24f9fbff),x,top,Colour(0x09a97b68),x,bottom,false});
        g.fillPath(grip);
        g.setColour(Colour(0x17111111));g.fillPath(ribs,juce::AffineTransform::translation(0,1));
    }
    g.setColour(Colour(0xe0000000));g.strokePath(grip,juce::PathStrokeType(1.4f));
    const float pos=bottom-12.f-t*(bottom-top-24.f);
    const float edge=x+toe+(heel-toe)*(pos-top)/(bottom-top);
    g.setColour(Colour(0xff0a0b0c));g.fillRoundedRectangle(edge-13,pos-3.5f,13,7,2);
    g.setColour(Colour(hover?0xffffefc2:0xffffb553));g.fillRoundedRectangle(edge-11,pos-1.4f,10,2.8f,1);
}
} // namespace hardware

inline void foot(juce::Graphics& g,juce::Rectangle<float> bounds,bool enabled,bool pressed,bool highlight,
                 int model,bool auxiliary=false) {
    using namespace hardware;
    const float size=juce::jmin(bounds.getWidth(),bounds.getHeight());
    if(size<=0)return;
    const Graphics::ScopedSaveState saved(g);
    if(model==15){dynamicWah::pad(g,bounds,pressed,highlight);return;}
    if(sideWah(model)){classicWah::switchCap(g,bounds,enabled,pressed,highlight,auxiliary);return;}
    if(model==43) {
        powerSwitch(g,bounds,enabled,pressed,highlight,auxiliary);
        return;
    }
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

inline void treadle(juce::Graphics& g,juce::Rectangle<float> bounds,float value,bool hover,int model,const juce::Image& ink={}) {
    using namespace hardware;
    if(bounds.isEmpty())return;
    const Graphics::ScopedSaveState saved(g);
    const float t=juce::jlimit(0.f,1.f,value);
    if(sideWah(model)){classicWah::rocker(g,bounds,t,hover,model,ink);return;}
    if(model==43){powerRocker(g,bounds,t,hover,ink);return;}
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
        const float gap=model==51?3.f:1.7f;
        const float pivot=mat.getY()+mat.getHeight()*(model==51?.55f:.48f);
        grip(g,mat.withBottom(pivot-gap),model==51?4.f:5.f,false);
        grip(g,mat.withTop(pivot+gap),model==51?4.f:5.f,false);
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
