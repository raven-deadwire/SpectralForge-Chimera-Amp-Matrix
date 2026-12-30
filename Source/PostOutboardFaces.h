#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PostNativeCatalog.h"
#include "PostFaceLettering.h"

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
    auto casework = [&](int w, int h, juce::uint32 colour, bool light = false)
    {
        l.body = Rect ((960-w)/2, (340-h)/2, w, h);
        l.finish = juce::Colour(colour);
        l.ink = juce::Colour(light ? 0xff1d2025 : 0xfff2eee4);
    };
    auto rect = [&](int x, int y, int w, int h) { return Rect(x + l.body.getX(), y + l.body.getY(), w, h); };
    auto head = [&](int x, int y, int w, int mx, int my)
    {
        l.title = rect(x,y,w,24);
        l.meter = rect(mx,my,100,22);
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
        case 0: // Console VCA: left gauge, five detents, switch bank, fade speed
            casework(936,150,0xffc1c1b8,true);
            head(358,8,218,46,116);
            l.vu=rect(39,20,114,91);
            for(int i=0;i<5;++i) place(i,161+80*i,38,80,94,blue);
            place(5,570,54,85,60); place(6,657,54,94,60);
            place(8,753,54,76,60); place(7,831,40,69,90,blue);
            break;
        case 1: // FET Limiter: large gain controls, stacked timing, meter between selectors
            casework(934,238,0xff28292e);
            head(72,16,230,660,193);
            place(0,50,50,132,134,chrome); place(1,204,50,132,134,chrome);
            place(2,367,20,100,94,silver); place(3,367,124,100,94,silver);
            place(4,486,24,94,50); place(5,486,100,94,64);
            l.vu=rect(599,58,222,122); place(6,828,88,72,64);
            break;
        case 2: // Optical Level
            casework(936,262,0xffd2cdc2,true);
            head(54,24,221,418,195);
            place(0,207,79,132,138); place(1,597,79,134,138);
            place(2,61,141,110,60); place(3,784,36,94,94); place(4,773,151,116,86);
            l.vu=rect(365,54,206,129);
            break;
        case 3: // Polar Press: bidirectional transfer centred on FUNCTION
            casework(936,232,0xff303037);
            head(368,12,200,418,191);
            place(0,42,33,92,88,silver); place(2,149,33,94,88); place(5,255,33,95,88);
            place(7,45,143,88,54); place(3,152,130,88,86); place(6,259,130,88,86);
            l.vu=rect(378,53,180,123);
            place(1,577,49,120,132,gold); place(4,704,33,90,88); place(8,805,33,90,88);
            place(9,705,144,88,58); place(10,806,144,88,58);
            break;
        case 4: // Thrust Bus
            casework(942,190,0xff28313a);
            head(698,8,145,720,153);
            for(int i=0;i<5;++i) place(i,33+74*i,48,74,92,chrome);
            for(int i=0;i<3;++i) place(i+5,422,17+i*53,91,50);
            place(8,531,48,75,92,chrome); place(10,611,67,69,54);
            l.vu=rect(692,42,156,104);
            place(9,853,49,60,90,chrome);
            break;
        case 5: // Diode Bridge: limiter to the left of the compressor
            casework(934,234,0xff395064);
            head(386,14,194,768,182);
            place(6,48,56,101,94,blue); place(7,156,56,101,94,blue);
            place(8,52,158,92,50); place(9,160,158,92,50);
            for(int i=0;i<3;++i) place(i,292+113*i,56,111,94,blue);
            place(4,631,56,101,94,blue); place(3,354,158,109,50); place(5,563,158,102,50);
            l.vu=rect(747,52,142,114);
            break;
        case 6: // Iron Colour: gain section only
            casework(174,330,0xff374657);
            head(23,30,128,37,261);
            place(0,19,62,136,134,red); place(1,38,204,98,48);
            break;
        case 7: // Pure DI: half rack with an elliptical meter
            casework(666,294,0xffc0c5c9,true);
            head(260,25,146,283,218);
            place(1,59,27,115,112,silver); place(2,493,27,115,112,silver);
            place(5,30,146,80,52); place(6,121,146,80,52);
            place(3,467,146,80,52); place(4,557,146,80,52); place(0,502,204,100,78,silver);
            l.vu=rect(209,65,248,140);
            break;
        case 8: // Blue Channel: mic on left, instrument section below the meter
            casework(700,330,0xff174593);
            head(352,167,165,533,170);
            place(1,41,27,100,90,amber); place(3,163,27,100,90,amber);
            for(int i=0;i<4;++i) place(i+5,19+i*71,124,71,53);
            place(2,266,45,78,53);
            place(4,25,231,92,74,grey); place(0,132,231,92,74,grey);
            l.vu=rect(355,32,192,124); place(11,566,46,96,55);
            place(9,362,221,85,86,amber); place(10,255,231,90,74,grey);
            break;
        case 9: // Discrete Lift: selector bank beside the input sockets
            casework(208,330,0xff25262a);
            head(23,25,162,96,130);
            place(1,13,54,82,101,blue); place(3,19,168,85,47,amber);
            place(4,19,216,85,47,red); place(2,19,264,85,47,cream);
            place(0,114,166,79,49);
            break;
        case 10: // Desk Two: one linked channel
            casework(872,172,0xff243849);
            head(68,13,161,709,133);
            place(0,133,62,88,60); place(1,236,30,121,120,red);
            place(2,374,41,102,100,blue); place(3,492,41,102,100,blue);
            place(4,619,28,98,89,silver); place(5,737,18,87,48); place(6,737,74,87,48);
            break;
        case 11: // Clear Line: narrow single-channel chassis
            casework(694,162,0xff333336);
            head(47,12,132,554,13);
            place(0,110,64,74,56); place(1,192,22,123,122,silver);
            place(2,335,35,106,108,silver); place(4,446,68,74,55);
            place(3,520,68,74,55); place(5,594,68,74,55);
            break;
        case 12: // Console Four: retain the high to low channel-strip order
            casework(364,334,0xff373939);
            head(23,9,173,234,10);
            for(int band=0;band<4;++band)
            {
                const int style = std::array<int,4>{red,grey,blue,gold}[(size_t)band];
                place(3*band,13,39+band*70,80,69,style);
                place(3*band+1,96,46+band*70,80,69,style);
                if(band==1 || band==2) place(3*band+2,179,39+band*70,80,69,style);
            }
            place(2,267,49,78,50); place(12,267,119,78,50);
            place(13,267,189,78,50); place(11,267,259,78,50);
            break;
        case 13: // Inductor EQ: opened concentric rings remain adjacent
            casework(922,182,0xff394950);
            head(353,11,216,777,139);
            place(0,57,46,110,110,grey); place(1,185,46,110,110,grey);
            place(2,295,52,99,99,cream); place(3,418,46,110,110,grey);
            place(4,528,52,99,99,cream); place(5,646,48,105,108,blue); place(6,780,65,93,60);
            break;
        case 14: // Passive Tube: split boost and attenuation groups
            casework(938,274,0xff396183);
            head(48,84,164,79,212);
            place(1,231,19,116,115); place(2,366,19,116,115);
            place(0,295,150,114,102); place(3,440,150,106,102);
            place(4,516,19,116,115); place(6,652,19,116,115);
            place(5,581,150,114,102); place(7,786,38,100,89);
            place(8,84,148,90,51);
            break;
        case 15: // Stepped EQ
            casework(286,334,0xff242529);
            head(20,10,144,168,11);
            for(int i=0;i<3;++i)
            {
                const int index=std::array<int,3>{5,3,0}[(size_t)i];
                place(index,19,42+75*i,81,74,blue);
                place(index+1,103,42+75*i,81,74,cream);
            }
            place(7,193,55,77,49); place(2,193,202,77,49);
            place(8,28,269,135,50); place(9,176,269,84,50);
            break;
        case 16: // Air Band: staggered rotary banks
            casework(224,334,0xff116396);
            head(9,9,94,109,10);
            for(int i=0;i<7;++i)
                place(6-i,i%2==0?15:118,36+i*34,91,68,
                      std::array<int,7>{blue,amber,gold,red,grey,blue,chrome}[(size_t)i]);
            place(7,119,276,86,45);
            break;
        case 17: // Curve Shaper: selector row over boost/cut, filters on the flanks
            casework(936,304,0xff354856);
            head(384,13,168,418,267);
            for(int i=0;i<4;++i)
            {
                const int gain=std::array<int,4>{7,3,5,0}[(size_t)i];
                place(gain+1,206+136*i,43,116,100,red);
                place(gain,211+136*i,148,106,105,blue);
            }
            place(9,65,204,97,54); place(2,774,204,97,54);
            place(10,63,78,101,100,grey); place(11,772,78,101,100,grey);
            place(12,776,16,93,49);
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
            mark.badge(.68f,blue,Cut::light,Cut::caps);
            break;
        case 1:
            mark.pair(Cut::square,Cut::book,.31f,Colour(0xffebd0a1),.17f);
            break;
        case 2:
            mark.word(inset(a,.89f,.88f),mark.name,Cut::italic,wine,-.018f,.09f);
            break;
        case 3: {
            // Inward facing wedges over the bidirectional meter.
            mark.full(Cut::round,.74f,.58f,.015f);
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
            mark.word(inset(a,.96f,.68f),mark.name,Cut::square,ice,0,.28f);
            break;
        case 5: {
            auto b=inset(a,.96f,.60f);
            const auto left=b.removeFromLeft(b.getWidth()*.45f).withTrimmedRight(6);
            const auto x=b.getX()+5,y=b.getCentreY();
            mark.word(left,mark.first().toUpperCase(),Cut::roman,ink,.057f);
            mark.word(b.withTrimmedLeft(21),mark.last().toUpperCase(),Cut::roman,ink,.057f);
            g.setColour(copper);g.drawLine(x-9,y,x+13,y,1.5f);
            g.drawLine(x+6,y-6,x+6,y+6,1.8f);
            juce::Path p;p.addTriangle(x-5,y-6,x-5,y+6,x+4,y);g.fillPath(p);
            break;
        }
        case 6:
            mark.pair(Cut::roman,Cut::mono,.40f,Colour(0xffffc194));
            break;
        case 7:
            g.setColour(ink.withAlpha(.7f));g.drawEllipse(a.expanded(2.f,3.f),1.f);
            mark.full(Cut::book,.66f,.6f,.13f,0,false);
            break;
        case 8:
            mark.pair(Cut::italic,Cut::light,.36f,Colour(0xffffd753),.06f);
            break;
        case 9:
            mark.badge(.67f,Colour(0xffe89659),Cut::mono,Cut::square);
            break;
        case 10:
            mark.full(Cut::roman,.67f,.62f,.063f);
            mark.rails(Colour(0xffebcf9c),.67f,true);
            break;
        case 11:
            mark.word(inset(a,.94f,.68f),mark.name.toLowerCase(),Cut::light,ink,.072f);
            g.setColour(ice);g.drawLine(a.getX()+4,a.getBottom(),a.getRight()-4,a.getBottom(),1.2f);
            break;
        case 12:
            mark.badge(.61f,Colour(0xffe0dfd6),Cut::caps,Cut::light);
            break;
        case 13: {
            auto b=inset(a,.95f,.68f);
            mark.word(b.removeFromLeft(123),mark.first().toUpperCase(),Cut::book,ink,.11f);
            const float x=b.getX()+5,y=b.getCentreY();
            juce::Path coil;coil.startNewSubPath(x,y);
            for(int i=0;i<4;++i)coil.quadraticTo(x+3.5f+7*i,y-14,x+7.f+7*i,y);
            g.setColour(copper);g.strokePath(coil,juce::PathStrokeType(1.7f));
            mark.word(b.withTrimmedLeft(40),mark.last(),Cut::round,copper,.03f);
            break;
        }
        case 14:
            mark.flourish(Colour(0xffa8dced));
            break;
        case 15: {
            auto b=inset(a,.98f,.67f);
            auto stair=b.removeFromLeft(20);
            g.setColour(copper);
            for(int i=0;i<3;++i)g.fillRect(stair.getX()+5.f*i,stair.getBottom()-5.f*(i+1),4.f,5.f*(i+1));
            mark.word(b,mark.name,Cut::square,ink,.018f);
            break;
        }
        case 16:
            mark.word(inset(a,.91f,.62f),mark.name,Cut::round,ink,.09f,.18f);
            break;
        case 17:
            mark.word(inset(a,.86f,.84f),mark.name,Cut::italic,ink,.018f);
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
    const float x=b.getX(), y=b.getY(), w=b.getWidth(), h=b.getHeight();
    const bool rack = w>=800;
    const float corner = id==8?13.f:(id==11?9.f:4.f);

    g.setColour(Colour(0x42000000)); g.fillRoundedRectangle(b.expanded(3.f).translated(0,4.f),corner+2.f);
    g.setColour(Colour(0xff0b0c0f)); g.fillRoundedRectangle(b.expanded(1.f).translated(0,3.f),corner);
    juce::ColourGradient coat(l.finish.brighter(.41f),x,y,l.finish.darker(.65f),x,y+h,false);
    coat.addColour(.036,l.finish.brighter(.10f)); coat.addColour(.20,l.finish);
    coat.addColour(.73,l.finish.darker(.07f)); coat.addColour(.968,l.finish.darker(.20f));
    g.setGradientFill(coat); g.fillRoundedRectangle(b,corner);
    juce::ColourGradient sheen(Colour(0x30000000),x,y,Colour(0x30000000),x+w,y+h,false);
    sheen.addColour(.15,Colour(0x08ffffff)); sheen.addColour(.54,Colour(0x11000000)); sheen.addColour(.90,Colour(0x12ffffff));
    g.setGradientFill(sheen); g.fillRoundedRectangle(b,corner);
    g.setColour(Colour(0x5cffffff)); g.drawRoundedRectangle(b.reduced(1.f),corner,1.2f);
    g.setColour(Colour(0x26000000)); g.drawRoundedRectangle(b.reduced(3.f),corner,.9f);
    for(int i=6;i<(int)h-6;i+=3)
    {
        g.setColour(Colour(0x06ffffff)); g.drawHorizontalLine((int)y+i,x+5,x+w-5);
        g.setColour(Colour(0x08000000)); g.drawHorizontalLine((int)y+i+1,x+5,x+w-5);
    }
    for(float edge:{x+16,x+w-16})
    {
        if(rack)
        {
            for(float sy:{y+h*.19f,y+h*.81f})
            {
                g.setColour(Colour(0x4cffffff)); g.fillRoundedRectangle(edge-11,sy-5.5f,22,14,7);
                g.setColour(Colour(0xff101012)); g.fillRoundedRectangle(edge-11,sy-7.f,22,14,7);
                metal::bolt(g,edge,sy,5.7f);
            }
            g.setColour(Colour(0x55000000)); g.drawVerticalLine((int)edge+(edge<480?14:-14),y+2,y+h-2);
        }
        else if(w<400)
        {
            metal::bolt(g,edge+(edge<480?-7.f:7.f),y+11,3.55f);
            metal::bolt(g,edge+(edge<480?-7.f:7.f),y+h-11,3.55f);
        }
        else
        {
            metal::bolt(g,edge,y+16,5.f);
            metal::bolt(g,edge,y+h-16,5.f);
        }
    }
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
        case 0: frame(568,45,260,77,6,0x16726952); stripe(165,28,173,2,0xff40618a); break;
        case 1: frame(476,16,114,199,6); frame(825,47,78,137);
            stripe(69,42,240,2,0xcca7936f); grille(619,27,2,23); break;
        case 2: frame(41,13,854,236,1,0x08ffffef);
            for(int n=0;n<3;++n)stripe(65,53+5.f*n,196-15.f*n,2,0xff8e403f);
            metal::bolt(g,x+79,y+112); metal::bolt(g,x+153,y+112); break;
        case 3: frame(38,27,311,179); frame(699,26,200,180);
            stripe(564,34,4,159,0xffad8250); grille(595,203,1,11); break;
        case 4: frame(34,30,369,132); frame(414,12,107,166);
            frame(528,29,154,133); stripe(60,24,316,3,0xffa9d4da); break;
        case 5: frame(41,47,227,166,0); frame(285,47,451,166,0);
            stripe(57,33,193,3,0xffcf925e); stripe(756,33,116,3,0xffcf925e); break;
        case 6: frame(14,58,146,140,8);
            metal::bolt(g,x+87,y+15); metal::bolt(g,x+87,y+312);
            stripe(21,291,132,2,0xffb36246); break;
        case 7: socket(116,242,29); stripe(239,250,188,1,0xff51535d); break;
        case 8: frame(15,16,330,168,5,0x4779b6ee); frame(350,20,319,176);
            frame(18,217,213,98); frame(248,213,432,102,5,0x337ab3e8);
            socket(512,269,28); socket(608,269,28); grille(579,118,5,9); break;
        case 9: frame(109,55,78,69); grille(118,66,7,8);
            socket(153,244,18); socket(153,292,24,true); break;
        case 10: socket(83,96,27); frame(228,18,375,137);
            stripe(608,20,2,130,0xffdcc291); break;
        case 11: socket(66,93,28); frame(439,57,230,75,11);
            stripe(449,34,81,2,0x88ffffff); break;
        case 12:
        {
            constexpr juce::uint32 bands[]={0xffc44e45,0xff6ea474,0xff669ad1,0xffae7a57};
            for(int i=0;i<4;++i) stripe(9,44+70.f*i,3,60,bands[i]);
            stripe(262,44,1,262,0x99ffffff); break;
        }
        case 13: frame(181,39,218,128); frame(414,39,218,128);
            stripe(769,46,1,100,0x99ffffff); break;
        case 14: frame(225,13,268,122,12); frame(508,13,267,122,12);
            grille(78,46,3,13); stripe(68,116,124,2,0xffbfdeec); metal::bolt(g,x+831,y+200,8); break;
        case 15: for(int i=0;i<3;++i) frame(12,41+i*75.f,173,74,22,0x16003044);
            stripe(13,267,260,1,0xffa3bdc5); break;
        case 16: stripe(110,51,2,255,0x5559d4ff); stripe(12,34,197,1,0xaaffffff); break;
        case 17: frame(181,38,574,224,3);
            for(int i=0;i<3;++i) stripe(332+136.f*i,50,1,202,0x99cfc8ab);
            frame(51,67,124,201,20); frame(764,67,124,201,20);
            grille(73,29,2,11); break;
    }

    if(!l.vu.isEmpty()) metal::gauge(g,l.vu.toFloat(),id);
    g.setColour(Colour(0x56000000)); g.fillRoundedRectangle(l.meter.toFloat().expanded(1.f),3.f);
    g.setColour(l.ink.withAlpha(.38f)); g.drawRoundedRectangle(l.meter.toFloat().expanded(1.f),3.f,1.f);
    nameplate({g,l.title.toFloat(),juce::String::fromUTF8(postNativeModel(section,model).name),l.ink},id);
}
} // namespace spectralforge::outboard
