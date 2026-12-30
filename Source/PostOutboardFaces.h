#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PostNativeCatalog.h"
#include "PostFaceLettering.h"
#include "PostRackChassis.h"

namespace spectralforge::outboard
{
// Geometry is shared by the interactive editor and its rack preview. Bounds are
// in 960 x 340 design units. Control indices always follow PostNativeCatalog,
// including concentric controls pulled apart to keep both rings accessible.
struct Layout
{
    juce::Rectangle<int> body, meter;
    std::array<juce::Rectangle<int>, 16> controls {};
    juce::Colour ink;
    std::array<int, 16> styles {};
    juce::Rectangle<int> vu, title;
    juce::Colour finish;
};

inline Layout layout(int section, int model)
{
    Layout l;
    using Rect = juce::Rectangle<int>;
    // A fixed pair of rack rails and a common header leave the space below
    // free for each unit's control banks. Keep the outer 4% clear for ears.
    l.body=Rect(12,37,936,266);
    const auto rect=[&](int x,int y,int w,int h){return Rect(x+l.body.getX(),y+l.body.getY(),w,h);};
    l.title=rect(50,8,205,40);
    l.meter=rect(760,14,125,28);
    const auto casework=[&](juce::uint32 colour,bool light=false){
        l.finish=juce::Colour(colour);
        l.ink=juce::Colour(light?0xff1d2025:0xfff2eee4);
    };
    auto place = [&](int i, int x, int y, int w, int h, int style = 0)
    {
        l.controls[(size_t)i] = rect(x,y,w,h);
        l.styles[(size_t)i] = style;
    };
    // Knob finishes from art::KnobStyle (the face has no BinaryData dependency).
    constexpr int cream=1, silver=2, gold=3, chrome=4, grey=5, red=6, amber=7, blue=8;
    switch (section*postNativeModelsPerSection + model)
    {
        case 0: // Console VCA: left gauge, main row and switch bank.
            casework(0xffc1c1b8,true);
            l.vu=rect(51,96,158,124);
            for(int i=0;i<5;++i)place(i,220+91*i,66,90,112,blue);
            place(5,244,189,106,54);place(6,378,189,151,54);
            place(8,568,189,96,54);place(7,738,89,127,134,blue);
            break;
        case 1: // FET Limiter: large gain controls and stacked timing.
            casework(0xff28292e);
            place(0,50,85,132,134,chrome);place(1,204,85,132,134,chrome);
            place(2,356,60,100,94,silver);place(3,356,160,100,94,silver);
            place(4,474,81,94,50);place(5,474,163,94,62);
            l.vu=rect(587,95,210,122);place(6,808,123,82,62);
            break;
        case 2: // Optical Level
            casework(0xffd2cdc2,true);
            place(0,207,88,132,138);place(1,597,88,134,138);
            place(2,61,141,110,60);place(3,771,60,110,88);place(4,765,159,122,86);
            l.vu=rect(365,91,206,129);
            break;
        case 3: // Polar Press: bidirectional transfer centred on FUNCTION.
            casework(0xff303037);
            place(0,48,62,92,88,silver);place(2,150,62,94,88);place(5,253,62,95,88);
            place(7,50,180,88,54);place(3,152,161,88,86);place(6,255,161,88,86);
            l.vu=rect(377,91,176,123);
            place(1,577,88,115,132,gold);place(4,705,65,90,88);place(8,800,65,90,88);
            place(9,706,180,88,58);place(10,801,180,88,58);
            break;
        case 4: // Thrust Bus
            casework(0xff28313a);
            for(int i=0;i<5;++i)place(i,48+80*i,73,79,103,chrome);
            for(int i=0;i<3;++i)place(i+5,75+127*i,190,92,54);
            place(8,565,87,93,109,chrome);place(10,465,131,86,54);
            l.vu=rect(667,99,136,104);
            place(9,810,93,81,104,chrome);
            break;
        case 5: // Diode Bridge: limiter to the left of the compressor.
            casework(0xff395064);
            place(6,51,73,101,94,blue);place(7,159,73,101,94,blue);
            place(8,54,183,92,54);place(9,164,183,92,54);
            for(int i=0;i<3;++i)place(i,283+111*i,73,110,94,blue);
            place(4,625,73,101,94,blue);place(3,343,183,109,54);place(5,555,183,102,54);
            l.vu=rect(747,95,142,114);
            break;
        case 6: // Iron Colour: single large detented gain and phase invert.
            casework(0xff374657);
            place(0,237,70,170,164,red);place(1,525,124,116,58);
            break;
        case 7: // Pure DI: elliptical meter between the two tone banks.
            casework(0xffc0c5c9,true);
            place(1,118,66,115,112,silver);place(2,616,66,115,112,silver);
            place(5,81,188,90,56);place(6,183,188,90,56);
            place(3,575,188,90,56);place(4,677,188,90,56);place(0,779,94,105,114,silver);
            l.vu=rect(294,82,248,140);
            break;
        case 8: // Blue Channel: microphone, instrument and metering groups.
            casework(0xff174593);
            place(1,54,66,95,97,amber);place(3,244,66,96,97,amber);
            for(int i=0;i<4;++i)place(i+5,50+i*78,181,77,62);
            place(2,158,86,78,53);
            place(4,370,71,99,74,grey);place(0,369,162,100,78,grey);
            place(9,496,65,100,93,amber);place(10,496,166,100,78,grey);
            l.vu=rect(631,68,192,111);place(11,677,188,102,55);
            break;
        case 9: // Discrete Lift: selector bank beside the input sockets.
            casework(0xff25262a);
            place(1,280,85,146,138,blue);place(3,489,75,104,48,amber);
            place(4,489,130,104,48,red);place(2,489,185,104,48,cream);
            place(0,143,110,106,83);
            break;
        case 10: // Desk Two: one linked channel.
            casework(0xff243849);
            place(0,125,127,90,60);place(1,235,91,121,120,red);
            place(2,376,106,102,100,blue);place(3,495,106,102,100,blue);
            place(4,627,106,106,100,silver);place(5,773,97,95,48);place(6,773,164,95,48);
            break;
        case 11: // Clear Line
            casework(0xff333336);
            place(0,143,120,100,65);place(1,259,87,134,133,silver);
            place(2,422,96,114,115,silver);place(4,577,122,93,60);
            place(3,680,122,93,60);place(5,783,122,93,60);
            break;
        case 12: // Console Four: four horizontal high-to-low band columns.
            casework(0xff373939);
            for(int band=0;band<4;++band)
            {
                const int style=std::array<int,4>{red,grey,blue,gold}[(size_t)band];
                const int x=51+182*band;
                place(3*band,x,66,83,89,style);
                place(3*band+1,x+85,66,83,89,style);
                const bool mid=band==1 || band==2;
                place(3*band+2,x+34,mid?162:179,100,mid?86:52,style);
            }
            place(12,796,92,83,56);place(13,796,165,83,56);
            break;
        case 13: // Inductor EQ: opened concentric rings remain adjacent.
            casework(0xff394950);
            place(0,57,103,110,110,grey);place(1,185,103,110,110,grey);
            place(2,295,109,99,99,cream);place(3,418,103,110,110,grey);
            place(4,528,109,99,99,cream);place(5,646,105,105,108,blue);place(6,780,126,93,60);
            break;
        case 14: // Passive Tube: split boost and attenuation groups.
            casework(0xff396183);
            place(1,225,62,116,95);place(2,360,62,116,95);
            place(0,256,162,114,90);place(3,380,162,106,90);
            place(4,516,62,116,95);place(6,652,62,116,95);
            place(5,582,162,114,90);place(7,786,79,100,89);
            place(8,86,147,96,51);
            break;
        case 15: // Stepped EQ: each shelf switch flanks its band.
            casework(0xff242529);
            for(int i=0;i<3;++i)
            {
                const int index=std::array<int,3>{5,3,0}[(size_t)i];
                place(index,53+217*i,70,96,102,blue);
                place(index+1,151+217*i,70,96,102,cream);
            }
            place(7,89,185,122,54);place(2,523,185,122,54);
            place(8,719,85,158,58);place(9,746,169,104,58);
            break;
        case 16: // Air Band: six frequency ranges and a separate air selector.
            casework(0xff116396);
            for(int i=0;i<7;++i)
                place(6-i,52+104*i,103,98,106,
                      std::array<int,7>{blue,amber,gold,red,grey,blue,chrome}[(size_t)i]);
            place(7,802,125,86,55);
            break;
        case 17: // Curve Shaper: selector row over boost/cut, filters on the flanks.
            casework(0xff354856);
            for(int i=0;i<4;++i)
            {
                const int gain=std::array<int,4>{7,3,5,0}[(size_t)i];
                place(gain+1,206+136*i,63,116,90,red);
                place(gain,211+136*i,160,106,89,blue);
            }
            place(9,65,187,97,54);place(2,774,137,97,54);
            place(10,63,82,101,92,grey);place(11,772,63,101,68,grey);
            place(12,776,198,93,49);
            break;
    }
    return l;
}

namespace metal
{
using Colour = juce::Colour;
using Rect = juce::Rectangle<float>;
inline void bolt(juce::Graphics& g, float x, float y, float r=6.f)
{
    auto hole = Rect(x-r,y-r,r*2.f,r*2.f);
    g.setColour(Colour(0x6dffffff)); g.fillEllipse(hole.expanded(1.f).translated(0.f,1.f));
    g.setColour(Colour(0xff141619)); g.fillEllipse(hole.expanded(1.f));
    juce::ColourGradient metal(Colour(0xffc5c7ce),x-r,y-r,Colour(0xff2c2f38),x+r,y+r,false);
    metal.addColour(0.40,Colour(0xff868a8f));
    metal.addColour(0.60,Colour(0xffd4d6d8));
    g.setGradientFill(metal); g.fillEllipse(hole);
    g.setColour(Colour(0xee171717));
    g.drawLine(x-r*.61f,y+r*.42f,x+r*.61f,y-r*.42f,r*.33f);
}

inline void jack(juce::Graphics& g, float x, float y, float r, bool xlr)
{
    const Rect shell(x-r,y-r,r*2,r*2);
    g.setColour(Colour(0x88000000)); g.fillEllipse(shell.expanded(2.f).translated(1.f,3.f));
    juce::Path hex;
    hex.addPolygon({x,y},xlr?16:6,r,0.35f);
    juce::ColourGradient edge(Colour(0xff504f4b),x-r,y+r,Colour(0xffe9dfcd),x+r,y-r,false);
    edge.addColour(.3,Colour(0xfffff6df)); edge.addColour(.54,Colour(0xff484c50));
    edge.addColour(.85,Colour(0xffe1e8ea)); g.setGradientFill(edge); g.fillPath(hex);
    g.setColour(Colour(0xff17181a)); g.fillEllipse(shell.reduced(r*.18f));
    g.setColour(Colour(0xff040509));
    if (xlr)
    {
        for(auto offset : {juce::Point<float>(-.34f,-.25f), juce::Point<float>(.34f,-.25f), juce::Point<float>(0,.33f)})
        {
            auto pin = Rect(0,0,r*.34f,r*.34f).withCentre({x+r*offset.x,y+r*offset.y});
            g.setColour(Colour(0xff88837d)); g.drawEllipse(pin,1.5f);
            g.setColour(Colour(0xff020406)); g.fillEllipse(pin);
        }
    }
    else
    {
        g.fillEllipse(shell.reduced(.48f*r));
        g.setColour(Colour(0xffa7a59f)); g.drawEllipse(shell.reduced(.45f*r),2.f);
    }
}

// Angular scale is deliberately unitless. The processor supplies the actual
// readout (GR, output level, etc.), which varies by model and meter selector.
struct Dial
{
    explicit Dial(Rect window) : pivot(window.getCentreX(),window.getBottom()-window.getHeight()*.13f),
                                radius(window.getHeight()*.69f),
                                spread(std::min(.96f,std::atan2(window.getWidth()*.64f,window.getHeight()*.69f))) {}
    juce::Point<float> at(float t, float length) const
    {
        return pivot.getPointOnCircumference(radius*length,(2*t-1.f)*spread);
    }
    juce::Point<float> pivot;
    float radius, spread;
};

inline void gauge(juce::Graphics& g, Rect b, int id)
{
    const bool cool = id==0 || id==3 || id==5;
    const bool oval = id==7;
    auto glass = b.reduced(8.f);
    const float r = oval?b.getHeight()*.5f:4.f;
    auto shape = [&](Rect frame)
    {
        if(oval) g.fillEllipse(frame);
        else g.fillRoundedRectangle(frame,r);
    };
    g.setColour(Colour(0x5affffff)); shape(b.translated(0,1.5f));
    g.setGradientFill(juce::ColourGradient(Colour(oval?0xff52535b:0xff090b0d),b.getTopLeft(),
                                           Colour(oval?0xfffaf6ef:0xff373940),b.getBottomLeft(),false));
    shape(b);
    g.setColour(Colour(0xff090c0e)); shape(glass.expanded(2.f));
    juce::ColourGradient wash(Colour(cool?0xff343a44:0xfffff6da),glass.getCentre(),
                               Colour(cool?0xff0e1114:0xffa87440),glass.getTopLeft(),true);
    wash.addColour(.74, Colour(cool?0xff242b2e:0xfff9d99b));
    g.setGradientFill(wash); shape(glass);
    Dial d(b);
    const Colour fg(cool?0xffeae3d5:0xff36201a);
    constexpr int divisions=30;
    for(int i=0;i<=divisions;++i)
    {
        float t=i/(float)divisions;
        auto p=d.at(t,1.f);
        g.setColour(i>=24?Colour(cool?0xffff8a67:0xffaa351c):fg);
        g.drawLine({p,d.at(t,i%5==0?.84f:.93f)},i%5==0?1.9f:1.f);
        if(i>0) g.drawLine({d.at((i-1)/(float)divisions,1.f),p},1.3f);
    }
    g.setColour(fg); g.setFont(juce::FontOptions(12.f,juce::Font::bold));
    g.drawText("VU",b.withSizeKeepingCentre(34.f,15.f).translated(0,b.getHeight()*.045f),juce::Justification::centred);
    if(!oval)
    {
        g.setColour(Colour(0x13ffffff)); g.fillRoundedRectangle(glass.withHeight(glass.getHeight()*.43f),r);
    }
}
} // namespace metal

inline void paintNeedle(juce::Graphics& g, const Layout& l, float normalised)
{
    if(l.vu.isEmpty() || !std::isfinite(normalised)) return;
    const metal::Dial dial(l.vu.toFloat());
    const juce::Line<float> pointer(dial.pivot,dial.at(juce::jlimit(0.f,1.f,normalised),1.05f));
    g.setColour(juce::Colour(0x51000000)); g.drawLine({pointer.getStart().translated(1.2f,1.f), pointer.getEnd().translated(1.2f,1.f)},2.f);
    g.setColour(juce::Colour(0xffed5836)); g.drawLine(pointer,1.75f);
    auto hub = juce::Rectangle<float>(9,9).withCentre(dial.pivot);
    g.setColour(juce::Colour(0xff1b1b1b)); g.fillEllipse(hub);
    g.setColour(juce::Colour(0xffa19275)); g.drawEllipse(hub,.8f);
}

// Short silk-screen runs and instrument badges. Only the nameplate uses
// display lettering. Meter scales and live controls stay in the panel type.
inline void nameplate(const postLettering::Stamp& mark,int id)
{
    using namespace postLettering;
    const auto a=mark.area;
    auto& g=mark.g;
    if(!g.clipRegionIntersects(a.getSmallestIntegerContainer()))return;
    juce::Graphics::ScopedSaveState save(g);
    const Colour copper(0xffefb47b),blue(0xff244365),ice(0xffa3e9f8),wine(0xff793333);
    const auto ink=mark.ink;
    switch(id)
    {
        case 0:
            mark.badge(blue);
            break;
        case 1:
            mark.pair(.36f,Colour(0xffebd0a1));
            break;
        case 2:
            mark.word(a,wine);
            break;
        case 3: {
            // Inward facing wedges over the bidirectional meter.
            mark.full(.74f);
            const auto y=a.getCentreY();
            for(bool start:{true,false}){
                const float edge=start?a.getX():a.getRight(),dx=start?1.f:-1.f;
                juce::Path p;
                p.addTriangle(edge,y-7,edge,y+7,edge+dx*14,y);
                p.addTriangle(edge+dx*10,y-7,edge+dx*10,y+7,edge+dx*20,y);
                g.setColour(copper);g.fillPath(p);
            }
            break;
        }
        case 4:
            mark.word(a,ice);
            break;
        case 5: {
            const auto x=a.getX()+11,y=a.getCentreY();
            mark.word(a.withTrimmedLeft(30),ink);
            g.setColour(copper);g.drawLine(x-9,y,x+13,y,1.5f);
            g.drawLine(x+6,y-6,x+6,y+6,1.8f);
            juce::Path p;p.addTriangle(x-5,y-6,x-5,y+6,x+4,y);g.fillPath(p);
            break;
        }
        case 6:
            mark.pair(.40f,Colour(0xffffc194));
            break;
        case 7:
            g.setColour(ink.withAlpha(.7f));g.drawEllipse(a.expanded(2.f,3.f),1.f);
            mark.full(.76f,.85f);
            break;
        case 8:
            mark.pair(.36f,Colour(0xffffd753));
            break;
        case 9:
            mark.badge(Colour(0xffe89659));
            break;
        case 10:
            mark.full(.67f);
            mark.rails(Colour(0xffebcf9c),.67f,true);
            break;
        case 11:
            mark.full(.94f,.9f);
            g.setColour(ice);g.drawLine(a.getX()+4,a.getBottom(),a.getRight()-4,a.getBottom(),1.2f);
            break;
        case 12:
            mark.badge(Colour(0xffe0dfd6));
            break;
        case 13: {
            auto b=inset(a,.95f,1);
            mark.word(b.removeFromLeft(b.getWidth()-40),ink);
            const float x=b.getX()+5,y=b.getCentreY();
            juce::Path coil;coil.startNewSubPath(x,y);
            for(int i=0;i<4;++i)coil.quadraticTo(x+3.5f+7*i,y-14,x+7.f+7*i,y);
            g.setColour(copper);g.strokePath(coil,juce::PathStrokeType(1.7f));
            break;
        }
        case 14:
            mark.flourish(Colour(0xffa8dced));
            break;
        case 15: {
            auto b=inset(a,.98f,.96f);
            auto stair=b.removeFromLeft(20);
            g.setColour(copper);
            for(int i=0;i<3;++i)g.fillRect(stair.getX()+5.f*i,stair.getBottom()-5.f*(i+1),4.f,5.f*(i+1));
            mark.word(b,ink);
            break;
        }
        case 16:
            mark.full(.91f);
            break;
        case 17:
            mark.full(.86f);
            mark.rails(copper,.86f);
            break;
    }
}

inline void paint(juce::Graphics& g, int section, int model, const Layout& l)
{
    using Colour = juce::Colour;
    using Rect = juce::Rectangle<float>;
    if(l.body.isEmpty()) return;
    juce::Graphics::ScopedSaveState state(g);
    const int id = section*postNativeModelsPerSection + model;
    const auto b = l.body.toFloat();
    const float x=b.getX(),y=b.getY();
    postHardware::chassis(g,b,l.finish);
    g.setColour(l.ink.withAlpha(.38f));
    g.drawLine(x+270,y+28,x+744,y+28,1.f);
    auto frame = [&](float px,float py,float width,float height,float radius=4.f,juce::uint32 tint=0x16000000)
    {
        const Rect box(x+px,y+py,width,height);
        g.setColour(Colour(tint)); g.fillRoundedRectangle(box,radius);
        g.setColour(l.ink.withAlpha(.45f)); g.drawRoundedRectangle(box,radius,1.f);
    };
    auto stripe = [&](float px,float py,float width,float height, juce::uint32 col)
    {
        g.setColour(Colour(col)); g.fillRoundedRectangle(x+px,y+py,width,height,juce::jmin(1.f,height*.5f));
    };
    auto socket = [&](float px,float py,float r, bool xlr=false){metal::jack(g,x+px,y+py,r,xlr);};
    auto grille = [&](float px,float py,int rows,int cols)
    {
        for(int i=0;i<rows;++i)
            for(int j=0;j<cols;++j)
            {
                const float cx=px+j*8.f, cy=py+i*7.f;
                stripe(cx,cy+1,5,3,0x52ffffff); stripe(cx,cy,5,3,0xbe070809);
            }
    };

    switch(id)
    {
        case 0:
            frame(225,182,448,68,6,0x16726952);stripe(704,74,3,160,0xff40618a);break;
        case 1:
            frame(468,70,106,169,6);frame(805,90,88,134);
            stripe(62,233,262,2,0xcca7936f);grille(606,67,2,22);break;
        case 2:
            frame(44,56,848,198,1,0x08ffffef);
            for(int n=0;n<3;++n)stripe(62,77+5.f*n,115-15.f*n,2,0xff8e403f);
            metal::bolt(g,x+79,y+112);metal::bolt(g,x+153,y+112);break;
        case 3:
            frame(44,57,308,193);frame(701,58,192,192);
            stripe(564,71,4,167,0xffad8250);grille(593,233,1,11);break;
        case 4:
            frame(44,63,406,118);frame(44,185,406,65);
            frame(459,72,202,166);stripe(73,56,348,3,0xffa9d4da);break;
        case 5:
            frame(44,65,223,181,1);frame(276,65,457,181,1);
            stripe(55,56,200,3,0xffcf925e);stripe(756,56,116,3,0xffcf925e);break;
        case 6:
            frame(224,60,196,184,8);frame(490,102,186,105,6);
            grille(72,126,9,14);grille(740,126,9,14);
            stripe(512,193,143,2,0xffcd7551);break;
        case 7:
            socket(73,112,25);stripe(324,239,188,1,0xff51535d);break;
        case 8:
            frame(45,60,318,190,5,0x3379b6ee);frame(366,60,108,190);
            frame(488,60,117,190,5,0x337ab3e8);frame(611,60,281,190);
            socket(856,97,22);socket(856,158,22);grille(815,206,4,8);break;
        case 9:
            frame(475,64,133,180);frame(642,90,86,126);grille(654,103,15,8);
            socket(810,108,25);socket(810,198,32,true);break;
        case 10:
            socket(83,156,27);frame(228,82,375,148);
            stripe(610,77,2,157,0xffdcc291);break;
        case 11:
            socket(85,152,33);frame(567,105,319,96,11);
            stripe(577,84,108,2,0x88ffffff);break;
        case 12: {
            constexpr juce::uint32 bands[]={0xffd0564a,0xff81bb85,0xff7fb1ed,0xffd89868};
            for(int i=0;i<4;++i) {
                frame(48+182.f*i,60,174,192);
                stripe(54+182.f*i,56,162,3,bands[i]);
            }
            stripe(780,70,1,170,0x99ffffff);break;
        }
        case 13:
            frame(181,90,218,135);frame(414,90,218,135);
            stripe(769,87,1,134,0x99ffffff);break;
        case 14:
            frame(218,57,277,199,12);frame(508,57,267,199,12);
            grille(77,86,4,15);stripe(70,128,125,2,0xffbfdeec);metal::bolt(g,x+831,y+205,8);break;
        case 15:
            for(int i=0;i<3;++i)frame(47+i*217.f,61,206,116,18,0x16003044);
            stripe(698,69,1,166,0xffa3bdc5);break;
        case 16:
            frame(46,82,210,146);stripe(257,82,2,146,0x9959d4ff);
            stripe(271,82,491,1,0xaaffffff);break;
        case 17:
            frame(181,57,574,198,3);
            for(int i=0;i<3;++i)stripe(332+136.f*i,66,1,179,0x99cfc8ab);
            frame(51,60,124,192,20);frame(764,60,124,192,20);break;
    }

    if(!l.vu.isEmpty()) metal::gauge(g,l.vu.toFloat(),id);
    g.setColour(Colour(0x56000000)); g.fillRoundedRectangle(l.meter.toFloat().expanded(1.f),3.f);
    g.setColour(l.ink.withAlpha(.38f)); g.drawRoundedRectangle(l.meter.toFloat().expanded(1.f),3.f,1.f);
    nameplate({g,l.title.toFloat(),juce::String::fromUTF8(postNativeModel(section,model).name),l.ink},id);
}
} // namespace spectralforge::outboard
