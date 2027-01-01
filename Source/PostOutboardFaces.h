#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PostNativeCatalog.h"
#include "PostFaceLettering.h"
#include "PostRackChassis.h"
#include "PostOutboardMeters.h"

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
    int meterType{};
};

inline Layout layout(int section, int model)
{
    Layout l;
    using Rect = juce::Rectangle<int>;
    // Only the rack rails are fixed. The instruments, level readout and
    // nameplate belong to the individual face. Keep 4% clear at both ends.
    l.body=Rect(12,37,936,266);
    const auto rect=[&](int x,int y,int w,int h){return Rect(x+l.body.getX(),y+l.body.getY(),w,h);};
    l.meterType=section*postNativeModelsPerSection+model;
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
    switch (l.meterType)
    {
        case 0: // VCA: the moving coil is at the left end of the dial row.
            casework(0xffbcbbb4,true);
            l.title=rect(48,13,171,40);l.vu=rect(50,65,167,132);l.meter=rect(67,207,133,28);
            for(int i=0;i<5;++i)place(i,226+95*i,54,94,116,blue);
            place(5,238,188,112,54);place(6,372,188,163,54);
            place(8,575,188,113,54);place(7,741,78,130,144,blue);
            break;
        case 1: // Black FET: two big input/output dials, stacked timing, ratio then meter.
            casework(0xff232325);
            l.title=rect(72,17,235,47);l.vu=rect(586,49,211,148);l.meter=rect(625,210,133,28);
            place(0,47,73,146,150,chrome);place(1,200,73,146,150,chrome);
            place(2,356,25,100,105,silver);place(3,356,136,100,105,silver);
            place(4,474,62,94,54);place(5,474,150,94,62);
            place(6,808,107,82,62);
            break;
        case 2: // Optical level: the two large dials flank a central arched instrument.
            casework(0xffd9d5c9,true);
            l.title=rect(352,15,232,44);l.vu=rect(356,65,224,138);l.meter=rect(401,215,134,26);
            place(0,185,70,156,158);place(1,595,70,156,158);
            place(2,57,141,117,60);place(3,766,30,120,98);place(4,764,143,124,96);
            break;
        case 3: // Bidirectional transfer centred on FUNCTION.
            casework(0xff25252a);
            l.title=rect(359,13,210,41);l.vu=rect(370,65,188,132);l.meter=rect(398,210,132,28);
            place(0,48,54,92,91,silver);place(2,150,54,94,91);place(5,253,54,95,91);
            place(7,50,174,88,54);place(3,152,156,88,91);place(6,255,156,88,91);
            place(1,577,72,115,140,gold);place(4,705,54,90,91);place(8,800,54,90,91);
            place(9,706,175,88,58);place(10,801,175,88,58);
            break;
        case 4: // Thrust: linked compression, tone switches and output stage.
            casework(0xff202933);
            l.title=rect(477,11,172,39);l.vu=rect(666,51,141,117);l.meter=rect(670,185,133,28);
            for(int i=0;i<5;++i)place(i,48+80*i,54,79,110,chrome);
            for(int i=0;i<3;++i)place(i+5,75+127*i,185,92,57);
            place(8,565,78,93,113,chrome);place(10,465,117,86,56);
            place(9,810,79,81,113,chrome);
            break;
        case 5: // Diode bridge: limiter and compressor have independent switch banks.
            casework(0xff3b5060);
            l.title=rect(741,12,153,41);l.vu=rect(744,64,147,129);l.meter=rect(751,209,133,28);
            place(6,51,54,101,110,blue);place(7,159,54,101,110,grey);
            place(8,54,182,92,54);place(9,164,182,92,54);
            for(int i=0;i<3;++i)place(i,283+111*i,54,110,110,blue);
            place(4,625,54,101,110,grey);place(3,343,182,109,54);place(5,555,182,102,54);
            break;
        case 6: // Transformer input, one large detented gain and phase invert.
            casework(0xff394e5c);
            l.title=rect(56,79,191,46);l.vu=rect(706,90,160,40);l.meter=rect(718,147,136,28);
            place(0,286,37,195,191,red);place(1,530,104,116,60);
            break;
        case 7: // Polished elliptical meter between the two tone banks.
            casework(0xffc5cacf,true);
            l.title=rect(317,12,202,39);l.vu=rect(285,61,266,149);l.meter=rect(350,222,136,26);
            place(1,112,42,127,131,silver);place(2,610,42,127,131,silver);
            place(5,81,185,90,56);place(6,183,185,90,56);
            place(3,575,185,90,56);place(4,677,185,90,56);place(0,775,70,114,124,silver);
            break;
        case 8: // Microphone, instrument and selectable post-insert meter.
            casework(0xff164796);
            l.title=rect(47,10,212,41);l.vu=rect(620,64,204,118);l.meter=rect(655,18,134,28);
            place(1,54,66,95,97,amber);place(3,244,66,96,97,amber);
            for(int i=0;i<4;++i)place(i+5,50+i*78,181,77,62);
            place(2,158,86,78,53);
            place(4,370,71,99,74,grey);place(0,369,162,100,78,grey);
            place(9,496,65,100,93,amber);place(10,496,166,100,78,grey);
            place(11,666,192,112,55);
            break;
        case 9: // Discrete: set of switches and a vertical seven-lamp ladder.
            casework(0xff252629);
            l.title=rect(51,17,196,47);l.vu=rect(649,27,71,155);l.meter=rect(618,199,133,28);
            place(1,264,61,157,158,blue);place(3,465,39,113,51,amber);
            place(4,465,106,113,51,red);place(2,465,173,113,51,cream);
            place(0,100,99,118,101);
            break;
        case 10: // One linked channel with adjacent coarse and fine trims.
            casework(0xff294258);
            l.title=rect(48,13,246,44);l.vu=rect(519,19,195,38);l.meter=rect(739,25,133,28);
            place(0,122,127,90,60);place(1,228,81,131,139,red);
            place(2,374,96,105,111,blue);place(3,493,87,118,129,blue);
            place(4,636,106,106,100,silver);place(5,775,97,95,48);place(6,775,164,95,48);
            break;
        case 11: // Minimal black preamplifier, small signal and overload lamps.
            casework(0xff202124);
            l.title=rect(53,14,200,46);l.vu=rect(596,30,100,40);l.meter=rect(735,35,131,28);
            place(0,134,115,104,67);place(1,254,75,147,147,silver);
            place(2,423,96,103,105,silver);place(4,577,118,93,60);
            place(3,680,118,93,60);place(5,783,118,93,60);
            break;
        case 12: // Four colour-coded high-to-low band columns.
            casework(0xff474948);
            l.title=rect(48,9,196,39);l.vu=rect(337,9,313,37);l.meter=rect(751,15,133,28);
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
        case 13: // Opened concentric rings stay together.
            casework(0xff394d5c);
            l.title=rect(48,13,222,44);l.vu=rect(473,14,207,38);l.meter=rect(739,18,134,28);
            place(0,57,94,110,119,grey);place(1,185,94,110,119,grey);
            place(2,295,101,99,103,cream);place(3,418,94,110,119,grey);
            place(4,528,101,99,103,cream);place(5,646,96,105,113,blue);place(6,780,125,93,60);
            break;
        case 14: // Passive tube: split low and high boost / attenuation groups.
            casework(0xff3a6385);
            l.title=rect(46,37,168,45);l.vu=rect(60,155,140,40);l.meter=rect(64,207,132,28);
            place(1,225,52,116,103);place(2,360,52,116,103);
            place(0,256,160,114,90);place(3,380,160,106,90);
            place(4,516,52,116,103);place(6,652,52,116,103);
            place(5,582,160,114,90);place(7,786,72,100,98);
            place(8,80,90,100,54);
            break;
        case 15: // Detented pairs with a shelving switch for each outer band.
            casework(0xff24272a);
            l.title=rect(695,14,194,41);l.vu=rect(269,185,193,39);l.meter=rect(299,232,133,25);
            for(int i=0;i<3;++i)
            {
                const int index=std::array<int,3>{5,3,0}[(size_t)i];
                place(index,53+217*i,56,96,111,blue);
                place(index+1,151+217*i,56,96,111,cream);
            }
            place(7,89,189,122,54);place(2,523,189,122,54);
            place(8,719,85,158,58);place(9,746,169,104,58);
            break;
        case 16: // Six frequency ranges and the separate top-octave selector.
            casework(0xff007aa9);
            l.title=rect(61,17,181,44);l.vu=rect(605,17,92,41);l.meter=rect(745,23,133,28);
            place(6,52,84,99,128,chrome);place(5,154,84,99,128,blue);
            place(4,285,104,91,111,amber);place(3,387,78,91,111,gold);
            place(2,489,104,91,111,red);place(1,591,78,91,111,grey);
            place(0,693,104,91,111,chrome);place(7,802,124,86,56);
            break;
        case 17: // Selector row over boost/cut, filters on the flanks.
            casework(0xff304456);
            l.title=rect(43,8,217,41);l.vu=rect(355,10,230,37);l.meter=rect(751,14,133,28);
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

} // namespace metal

inline void paintNeedle(juce::Graphics& g,const Layout& l,float normalised)
{
    if(normalised>=0 && std::isfinite(normalised))
        metal::gauge(g,l.vu.toFloat(),l.meterType,juce::jmin(normalised,1.f));
}

// Short silk-screen runs and instrument lettering. Only the nameplate uses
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
            mark.imprint(blue);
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
            mark.imprint(Colour(0xffe89659));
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
            mark.imprint(Colour(0xffe0dfd6));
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

    // Screen printing is static. Every actual indicator lives in the meter
    // layer, and toggles only reflect their current parameter values.
    auto print=[&](float px,float py,float width,const juce::String& value,juce::uint32 colour=0)
    {
        g.setColour(colour?Colour(colour):l.ink.withAlpha(.92f));
        g.setFont(juce::FontOptions(12.5f,juce::Font::bold).withKerningFactor(.095f));
        g.drawText(value,Rect(x+px,y+py,width,16),juce::Justification::centred);
    };
    auto legend=[&](float left,float top,float w,const juce::String& label,float gap,juce::uint32 colour)
    {
        const float stroke=(w-gap)*.5f;
        stripe(left,top+8,stroke,1,colour);
        stripe(left+w-stroke,top+8,stroke,1,colour);
        print(left+stroke,top,gap,label,colour);
    };
    auto slits=[&](float px,float py,int count,float len)
    {
        for(int i=0;i<count;++i){
            stripe(px,py+i*10+1,len,4,0x64ffffff);
            stripe(px,py+i*10,len,4,0xd60a0c0f);
        }
    };
    constexpr juce::uint32 porcelain=0xffeeeae0, brass=0xffe3b77b, marine=0xff283c51, wine=0xff823e33;
    switch(id)
    {
        case 0:
            legend(234,22,461,"STEREO BUS COMPRESSOR",208,marine);
            frame(229,180,465,71,5,0x1e474038);
            stripe(709,28,2,207,marine);
            legend(730,43,150,"FADE",55,marine);
            break;
        case 1:
            stripe(55,237,281,1,porcelain);
            stripe(349,25,1,216,0x79faf6e9);
            frame(468,46,106,183,4,0x6f0c0c0c);frame(805,60,88,151,4,0x6f0c0c0c);
            for(int i=0;i<3;++i)stripe(483,127+5*i,76,1,0x99ffffeb);
            grille(606,20,2,22);
            print(810,73,78,"SELECT");
            break;
        case 2:
            frame(44,10,848,246,1,0x08ffffef);
            frame(48,14,840,238,1,0x00ffffff);
            for(int n=0;n<3;++n){
                stripe(62,40+5.f*n,110-16.f*n,2,wine);
                stripe(62,220-5.f*n,110-16.f*n,2,wine);
            }
            print(55,69,123,"OPTICAL",wine);
            print(55,87,123,"LIMITER",wine);
            metal::bolt(g,x+75,y+123);metal::bolt(g,x+157,y+123);
            break;
        case 3:
            legend(50,20,295,"GAIN CONTROL",133,brass);
            legend(707,20,179,"OUTPUT",85,brass);
            frame(44,45,308,207,4,0x1affcb76);frame(701,45,192,207,4,0x1affcb76);
            stripe(566,51,3,177,brass);
            for(int i=0;i<6;++i){
                const float lft=587.f+i*8;
                stripe(lft,45,4,20-i*3,brass);stripe(677-i*8,45,4,20-i*3,brass);
            }
            grille(593,231,2,11);
            break;
        case 4:
            legend(49,18,394,"COMPRESSION",131,0xffb2e0ed);
            frame(44,46,406,122,4,0x20040912);frame(44,178,406,71,4,0x201d73a9);
            frame(459,64,202,159,8);
            stripe(60,171,375,2,0xff8ac0dd);
            print(672,18,129,"REDUCTION");
            print(810,59,81,"OUTPUT");
            break;
        case 5:
            legend(52,17,206,"LIMITER",80,porcelain);
            legend(283,17,442,"COMPRESSOR",119,porcelain);
            frame(44,44,223,202,1);frame(276,44,457,202,1);
            stripe(46,171,219,2,0xffbc8776);stripe(279,171,451,2,0xffbc8776);
            break;
        case 6:
            frame(266,22,235,222,2,0x250c141b);
            frame(515,57,146,151,2);
            grille(83,150,6,18);
            legend(57,52,189,"MIC / LINE",101,porcelain);
            stripe(68,134,166,2,0xffca7864);
            print(532,75,111,"POLARITY");
            slits(726,34,4,113);slits(726,195,4,113);
            break;
        case 7:
            socket(74,110,24);
            print(47,143,54,"DI");
            legend(64,18,193,"INPUT",73,marine);
            legend(576,18,306,"TONE CONTROL",133,marine);
            stripe(766,51,1,186,0x6a242424);
            break;
        case 8:
            print(268,23,96,"MIC / LINE");print(367,23,106,"SOURCE");print(486,23,123,"INSTRUMENT");
            frame(45,60,318,190,5,0x3379b6ee);frame(366,60,108,190);
            frame(488,60,117,190,5,0x337ab3e8);frame(611,57,281,195);
            socket(856,97,22);socket(856,158,22);grille(809,206,4,8);
            stripe(57,172,293,1,0xffffd456);
            break;
        case 9:
            frame(450,23,143,219,5,0x32090c0e);
            stripe(468,98,107,1,0xffa5bdd4);stripe(468,165,107,1,0xffa5bdd4);
            legend(56,77,184,"SOURCE",82,porcelain);
            print(764,26,110,"LINE / INST");socket(819,81,27);
            print(764,120,110,"MIC");socket(819,186,35,true);
            stripe(61,218,167,1,0xffb65a3f);stripe(61,223,167,1,0xffb65a3f);
            break;
        case 10:
            socket(83,156,27);print(53,194,60,"DI",brass);
            legend(296,28,202,"PREAMP",81,brass);
            frame(221,71,397,163,3,0x27131317);
            stripe(625,71,2,163,brass);
            frame(762,80,122,149,2);
            stripe(773,154,99,1,brass);
            break;
        case 11:
            socket(85,149,32);
            print(51,194,68,"HI-Z");
            frame(567,98,319,104,13,0x510c0c0c);
            stripe(274,41,281,1,0x90ffffff);stripe(571,82,310,1,0x80ffffff);
            stripe(552,83,1,130,0x55ffffff);
            break;
        case 12: {
            constexpr juce::uint32 bands[]={0xffdd5849,0xff81bb85,0xff7fb1ed,0xffd89868};
            for(int i=0;i<4;++i) {
                frame(48+182.f*i,60,174,192,2,0x1d090909);
                stripe(50+182.f*i,55,170,4,bands[i]);
                stripe(59+182.f*i,158,151,1,0x79ffffff);
            }
            stripe(780,70,1,170,0x99ffffff);print(790,63,95,"CIRCUIT");
            break;
        }
        case 13:
            frame(181,89,218,135,2);frame(414,89,218,135,2);
            legend(55,62,116,"HIGH",60,porcelain);
            legend(182,62,216,"MID BAND",100,porcelain);
            legend(415,62,216,"LOW BAND",100,porcelain);
            legend(643,62,113,"FILTER",71,porcelain);
            stripe(769,87,1,134,0x99ffffff);slits(789,79,3,73);slits(789,197,3,73);
            break;
        case 14:
            frame(218,45,277,211,16,0x0df6fbff);frame(508,45,267,211,16,0x0df6fbff);
            legend(226,17,258,"LOW FREQUENCY",146,porcelain);
            legend(524,17,235,"HIGH FREQUENCY",148,porcelain);
            stripe(49,17,158,2,porcelain);stripe(49,22,158,1,porcelain);
            metal::bolt(g,x+836,y+203,11);print(788,225,97,"ATTEN.");
            break;
        case 15:
            for(int i=0;i<3;++i){
                const auto start=47+i*217.f;
                frame(start,48,206,127,19,0x3744739f);
                legend(start+6,19,194,i==0?"HIGH":i==1?"MID":"LOW",62,porcelain);
            }
            stripe(698,69,1,166,0xffa3bdc5);
            stripe(724,154,145,2,0xffcb8a4a);
            break;
        case 16: {
            frame(46,75,213,157,9,0x40123876);
            stripe(269,74,2,160,0xbb74dfff);
            stripe(795,74,2,160,0xbb74dfff);
            legend(285,28,287,"EQUALIZER",114,porcelain);
            // A rising shelf runs below the staggered band controls.
            juce::Path shelf;
            shelf.startNewSubPath(x+287,y+240);
            shelf.cubicTo(x+550,y+240,x+591,y+226,x+787,y+226);
            g.setColour(Colour(0xbaffffff));g.strokePath(shelf,juce::PathStrokeType(1.5f));
            break;
        }
        case 17:
            frame(181,57,574,198,3,0x190e1822);
            for(int i=0;i<3;++i)stripe(332+136.f*i,66,1,179,0x99cfc8ab);
            frame(51,60,124,192,20);frame(764,60,124,192,20);
            stripe(193,156,550,1,brass);stripe(268,28,75,1,brass);stripe(596,28,145,1,brass);
            break;
    }

    if(!l.vu.isEmpty()) metal::gauge(g,l.vu.toFloat(),id);
    g.setColour(Colour(0x56000000)); g.fillRoundedRectangle(l.meter.toFloat().expanded(1.f),3.f);
    g.setColour(l.ink.withAlpha(.38f)); g.drawRoundedRectangle(l.meter.toFloat().expanded(1.f),3.f,1.f);
    nameplate({g,l.title.toFloat(),juce::String::fromUTF8(postNativeModel(section,model).name),l.ink},id);
}
} // namespace spectralforge::outboard
