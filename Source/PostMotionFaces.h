#pragma once
#include "EffectSelectionCatalog.h"
#include "PedalStudio.h"
#include "PostFaceLettering.h"

namespace spectralforge::postMotion {
using G=juce::Graphics;
using R=juce::Rectangle<int>;
using F=juce::Rectangle<float>;
using C=juce::Colour;
using U=juce::uint32;
constexpr U cream=0xfff4edde,coal=0xff161619,silver=0xffbbb8b1,red=0xfffc634b,gold=0xffeaba79;

// Coordinates are local to the physical unit. The miniature and the live
// editor share a plan, including the centre of each switch and control.
// Only processors fitted with a matching PRE chassis share its printing.
struct Plan {
    int family{},model{},pedal{};
    R body,power,lamp,extension;
    std::array<R,9> cells{};
    U finish{},ink=cream;
    int count() const {return family==2?9:family==1?4:3;}
    R extent() const {return extension.isEmpty()?body:body.getUnion(extension);}
    bool stepped(int i) const {return (family==1 && i==3)||(family==2 && i==8);}
    bool fader(int i) const {return family==2 && model==1 && i<6;}
    U lettering(int i) const {
        if(extension.contains(cells[size_t(i)]))return cream;
        if(family==1 && model==2 && i==0)return coal;
        return ink;
    }
    void unit(int w,int h,U colour,U letters=cream){body={0,0,w,h};finish=colour;ink=letters;}
    void cell(int i,int cx,int y,int w=82,int h=90) {cells[size_t(i)]={cx-w/2,y,w,h};}
    void foot(int cx,int cy,int d=64){power={cx-d/2,cy-d/2,d,d};lamp={cx-10,cy-d/2-23,20,20};}
    void rail(std::initializer_list<int> ids) {
        const int w=int(ids.size())*94+20;
        extension={(body.getWidth()-w)/2,body.getHeight()+12,w,94};
        int x=extension.getX()+57;
        for(int i:ids){cell(i,x,extension.getY()+6,92,81);x+=94;}
    }
    // The additional digital controls live on a matching sidecar, keeping
    // hardware with few physical controls at its intended proportions.
    void sidecar(std::initializer_list<int> ids) {
        const int x=body.getRight()+18;
        const int cols=ids.size()>3?2:1;
        extension={x,0,22+cols*94,body.getHeight()};
        int j=0;
        for(int i:ids){cell(i,x+58+94*(j%cols),35+(j/cols)*88,92,82);++j;}
    }
};

inline Plan plan(int family,int model) {
    Plan p;p.family=family;p.model=model;
    if(family==10) {
        if(model<6 && model!=1) {
            p.pedal=32+model;
            p.finish=0xff000000u | pedalStudio::design(p.pedal).enamel;
            const auto l=pedalStudio::layout(p.pedal);
            const auto scale=[](R r){return (r.toFloat()*1.58f).toNearestInt();};
            p.body=scale(l.body);p.power=scale(l.foot);p.lamp=scale(l.led);
            for(int i=0;i<3;++i)p.cells[size_t(i)]=scale(l.controls[size_t(i)].area).reduced(1,0);
            if(model==5)p.ink=coal;
        } else if(model==1) {
            p.unit(688,148,0xff202329);p.power={608,78,47,43};p.lamp={622,44,18,18};
            p.cell(0,237,27);p.cell(1,333,27);p.cell(2,429,27);
        } else if(model==6) {
            p.unit(251,370,0xff7e4227);p.power={96,212,59,30};p.lamp={77,219,16,16};
            for(int i=0;i<3;++i)p.cell(i,54+i*72,125,70,79);
        } else if(model==7) {
            p.unit(462,284,0xff525660);p.power={361,182,65,53};p.lamp={377,89,36,36};
            p.cell(2,63,68,96,99);p.cell(1,238,68,96,99);p.cell(0,324,72,72,88);
        } else {
            p.unit(287,376,0xff212020);p.foot(143,326);
            p.cell(0,83,146,97,96);p.cell(1,83,44,97,97);p.cell(2,203,44,97,97);
        }
    } else if(family==1) {
        switch(model){
            case 0:
                p.unit(688,152,0xff171a1b);p.power={597,81,54,45};p.lamp={614,47,20,20};
                p.cell(0,357,47,103,91);p.cell(1,146,47,100,91);p.cell(2,244,47,94,91);p.cell(3,531,78,104,56);break;
            case 1:
                p.unit(653,315,0xff202221);p.power={547,195,48,40};p.lamp={523,205,19,19};
                p.cell(0,285,99,130,131);p.cell(1,419,97,100,97);p.cell(2,523,97,96,97);p.cell(3,147,172,110,55);break;
            case 2:
                p.unit(438,345,0xffc7c5c1);p.foot(219,282,72);p.lamp={129,138,20,20};
                p.cell(0,374,37,89,96);p.cell(1,171,37,94,96);p.cell(2,65,37,87,96);p.cell(3,307,190,112,53);break;
            case 3:
                p.unit(327,367,0xffbebdbb,coal);p.foot(58,306);
                p.cell(0,229,18,91,89);p.cell(1,99,116,95,86);p.cell(2,62,18,88,89);p.cell(3,258,271,109,62);break;
            case 4:
                p.unit(362,356,0xff9d4baa);p.foot(64,297);
                p.cell(0,72,112,91,86);p.cell(1,201,21,98,88);p.cell(2,103,21,92,88);p.cell(3,289,263,113,64);break;
            default:
                p.unit(337,369,0xffdc729d,coal);p.foot(276,308);
                p.cell(0,59,36,99,95);p.cell(1,213,130,94,90);p.cell(2,277,36,97,93);p.cell(3,63,275,111,62);break;
        }
    } else {
        switch(model){
            case 0:
                p.unit(475,312,0xff805032);p.power={372,246,63,37};p.lamp={395,59,18,18};
                p.cell(0,406,86,89,94);p.cell(2,406,181,83,63);p.sidecar({1,3,4,5,6,7});
                p.cell(8,265,225,109,54);break;
            case 1:
                p.unit(371,312,0xffcfc7b4,coal);p.power={282,35,60,44};p.lamp={258,49,17,17};
                for(int i=0;i<6;++i)p.cell(i,48+55*i,144,54,148);
                p.sidecar({6,7,8});break;
            case 2:
                p.unit(535,204,0xff744631);p.power={76,126,50,45};p.lamp={426,133,21,21};
                p.cell(0,187,92,84,90);p.cell(3,277,92,82,90);p.cell(6,366,92,82,90);
                p.rail({1,2,4,5,7,8});break;
            case 3:
                p.unit(688,113,0xff28292c);p.power={597,39,52,39};p.lamp={571,49,18,18};
                p.cell(3,85,15,75,83);p.cell(0,390,6,94,99);p.rail({1,2,4,5,6,7,8});break;
            case 4:
                p.unit(283,312,0xff22252c);p.foot(56,259,58);
                p.cell(3,50,17,77,75);p.cell(0,134,17,82,75);p.cell(2,218,17,81,75);
                p.cell(1,76,97,77,75);p.cell(5,156,97,79,75);p.cell(6,236,97,75,75);
                p.cell(8,227,230,91,55);p.sidecar({4,7});break;
            default:
                p.unit(294,312,0xff373436);p.power={30,66,72,41};p.lamp={57,116,18,18};
                p.cell(0,68,140,87,98);p.cell(8,69,241,88,54);p.cell(3,211,142,100,78);p.cell(1,207,221,98,74);
                p.sidecar({2,4,5,6,7});break;
        }
    }
    return p;
}

// Stamped edges, cut-outs and metalwork used by the different chassis.
struct Print {
    G& g;
    void box(F r,U colour,float curve=2) const {g.setColour(C(colour));g.fillRoundedRectangle(r,curve);}
    void rim(F r,U colour,float curve=2,float width=1) const {g.setColour(C(colour));g.drawRoundedRectangle(r,curve,width);}
    void text(const juce::String& s,F r,float size,U colour=cream) const {
        g.setFont(juce::FontOptions(size,juce::Font::bold));g.setColour(C(colour));
        g.drawFittedText(s,r.toNearestInt(),juce::Justification::centred,1,.65f);
    }
    void metal(F r,U colour,float radius=5) const {
        C c(colour);
        g.setGradientFill(pedalStudio::hardware::nickel(r.getX(),r.getRight()));g.fillRoundedRectangle(r,radius);
        juce::ColourGradient a(c.brighter(.28f),r.getX(),r.getY(),c.darker(.43f),r.getRight(),r.getBottom(),false);
        a.addColour(.23,c);a.addColour(.67,c.brighter(.045f));g.setGradientFill(a);
        g.fillRoundedRectangle(r.reduced(2).withTrimmedBottom(3.f),radius);
        rim(r.reduced(1),0x9b0b0807,radius,1.4f);
        rim(r.reduced(3).withTrimmedBottom(3.f),0x42fff5da,radius);
    }
    void disc(float x,float y,float r,U colour) const {g.setColour(C(colour));g.fillEllipse(x-r,y-r,r*2,r*2);}
    void jack(float x,float y,float r=11) const {
        disc(x,y+1,r+2,0x9b070505);g.setGradientFill(pedalStudio::hardware::nickel(x-r,x+r));g.fillEllipse(x-r,y-r,2*r,2*r);
        disc(x,y,.75f*r,0xff08080a);disc(x,y+2,.5f*r,0xff242426);disc(x,y+1,.44f*r,0xff070809);
    }
    void screw(float x,float y) const {
        disc(x,y+1,5.6f,0x98040403);g.setGradientFill(pedalStudio::hardware::nickel(x-5,x+5));g.fillEllipse(x-5,y-5,10,10);
        g.setColour(C(coal));g.drawLine(x-2,y+2,x+2,y-2,1.7f);g.drawLine(x-2,y-2,x+2,y+2,1.7f);
    }
    void ears(F r) const {
        for(float x:{3.f,r.getWidth()-32.f}){
            box({x,3,29,r.getHeight()-9},0xff18181b);
            for(float y:{18.f,r.getBottom()-23.f}){
                box({x+4,y-6,21,12},0xff06070a,6);screw(x+14,y);
            }
        }
    }
    void window(F r,const juce::String& label) const {
        rim(r.expanded(1),0x6075615e);box(r,0xff160e10);
        text(label,r.reduced(5,2),r.getHeight()*.71f,0xffff523f);
        box(r.reduced(2).withHeight(r.getHeight()*.38f),0x15ffbbbc);
    }
    void ribs(F r,int count,U colour=0xff0b0b0d) const {
        const float step=r.getHeight()/count;
        for(int i=0;i<count;++i){const auto a=r.translated(0,i*step).withHeight(step*.54f);box(a.translated(0,1),0x5bffe1be);box(a,colour);}
    }
    void wave(float x,float y,float w,float h,U tint,int cycles=2) const {
        juce::Path path;path.startNewSubPath(x,y);
        for(int j=1;j<=100;++j)path.lineTo(x+j*w*.01f,y+std::sin(j*cycles*.06283185f)*h);
        g.setColour(C(tint));g.strokePath(path,juce::PathStrokeType(2.f));
    }
    void wood(F r) const {
        metal(r,0xff81452e);
        g.setColour(C(0x29290a02));
        for(int j=5;j<r.getHeight()-5;j+=3){
            const auto a=r.getX()+4,b=r.getRight()-4;float y=r.getY()+j;
            g.drawLine(a,y,b,y+std::sin(j*.6f)*3,1.4f);
        }
    }
    void keys(F r,int n,U tint) const {
        const float w=r.getWidth()/n;
        for(int i=0;i<n;++i)metal({r.getX()+i*w,r.getY(),w-2,r.getHeight()},i==0?tint:0xff35353a,2);
    }
};

// Only the model name changes type. The extra controls and legends use
// the same readable labelling as the corresponding PRE devices.
inline void nameplate(Print d,const Plan& spec,const juce::String& label,F a,U pigment=cream) {
    using namespace postLettering;
    auto& g=d.g;
    if(!g.clipRegionIntersects(a.getSmallestIntegerContainer()))return;
    const G::ScopedSaveState save(g);
    const Stamp mark{g,a,label,C(pigment)};
    const auto ink=mark.ink;
    if(spec.family==10) {
        switch(spec.model) {
            case 1:
                mark.full(Cut::round,.69f,.65f,.11f);
                mark.rails(C(0xffdd6b34),.69f);break;
            case 6:
                d.box(inset(a,.73f,.99f),0xff362219);
                mark.full(Cut::roman,.52f,.71f,.052f);
                mark.rails(C(gold),.52f,true);break;
            case 7: {
                // Offset ink and a thin crescent next to the sloping script.
                const auto b=inset(a,.62f,.66f).translated(0,-3);
                mark.word(b.translated(2,2),label,Cut::italic,C(0xffc04a37),-.022f,.18f);
                mark.word(b,label,Cut::italic,ink,-.022f,.18f);
                const auto cx=b.getX()-26,cy=b.getCentreY()+2;
                d.disc(cx,cy,15,gold);d.disc(cx+6,cy-4,14,0xff19191c);
                juce::Path star;star.addStar({b.getRight()+27,cy},4,3.5f,14,0);
                g.setColour(C(gold));g.fillPath(star);
                Stamp{g,inset(a,.72f,1),label,ink}.tail(C(0xffe4a158));
                break;
            }
            case 8:
                mark.pair(Cut::round,Cut::square,.42f,C(0xff7ed8dd));
                break;
        }
        return;
    }
    if(spec.family==1) {
        switch(spec.model) {
            case 0:
                mark.pair(Cut::caps,Cut::display,.61f,C(0xffff7f68),.08f);
                break;
            case 1: {
                auto b=inset(a,.99f,.72f);
                const auto crest=b.removeFromLeft(41);
                g.setColour(C(0xff3d581f));
                for(int i=0;i<3;++i)g.drawEllipse(crest.withWidth(19).translated(7.f*i,0),2.5f);
                mark.word(b,label,Cut::square,ink,.012f,.19f);break;
            }
            case 2: {
                const auto b=inset(a,.94f,.72f);
                mark.word(b.translated(3,3),label,Cut::round,C(0xffbd3d2c),-.019f,.16f);
                mark.word(b,label,Cut::round,ink,-.019f,.16f);
                break;
            }
            case 3: {
                auto b=inset(a,.91f,.73f);
                const auto first=b.removeFromLeft(b.getWidth()*.38f);
                mark.word(first.withTrimmedRight(6),mark.first().toUpperCase(),Cut::mono,C(0xff145460),.05f);
                mark.word(b,mark.last().toLowerCase(),Cut::light,ink,.11f);break;
            }
            case 4: {
                auto b=inset(a,.92f,.76f);
                const auto bloom=b.removeFromLeft(b.getWidth()*.52f);
                mark.word(bloom.withTrimmedRight(4),mark.first(),Cut::italic,ink,-.03f,.07f);
                mark.word(inset(b,1,.69f),mark.last().toUpperCase(),Cut::book,C(0xffffdec1),.09f);
                break;
            }
            case 5:
                mark.pair(Cut::square,Cut::round,.4f,C(0xff521034),.26f);
                d.box(inset(a,.87f,.05f).withY(a.getBottom()-1),0xff68173c,0);
                break;
        }
        return;
    }
    switch(spec.model) {
        case 0:
            mark.pair(Cut::roman,Cut::mono,.57f,C(0xffffecbc));break;
        case 1:case 3: {
            // Two generations of red instrument display, segmented and raster.
            d.rim(a.expanded(1),0x6075615e);d.box(a,0xff160e10);
            const bool early=spec.model==1;
            const auto b=inset(a,.85f,early?.57f:.41f);
            const auto cut=early?Cut::display:Cut::mono;
            mark.word(b.expanded(2),label.toUpperCase(),cut,C(0x54ff351f),.105f);
            mark.word(b,label.toUpperCase(),cut,C(0xffff583f),.105f);
            if(!early) {
                g.setColour(C(0x91160d0c));
                for(float y=b.getY()+1;y<b.getBottom();y+=3)
                    g.drawHorizontalLine(juce::roundToInt(y),b.getX(),b.getRight());
            }
            d.box(a.reduced(2).withHeight(a.getHeight()*.38f),0x15ffbbbc);
            break;
        }
        case 2:
            mark.flourish(C(0xffe17f55));break;
        case 4: {
            // Open, narrow lines against the dark orbit.
            const auto b=inset(a,.98f,.57f);
            mark.word(b.translated(1.5f,1.5f),label,Cut::display,C(0xff4470b9),.22f);
            mark.word(b,label,Cut::display,ink,.22f);
            break;
        }
        case 5:
            mark.word(inset(a,.92f,.47f).withY(a.getY()),mark.first().toUpperCase(),Cut::square,ink,.07f);
            mark.word(inset(a,.91f,.34f).withBottomY(a.getBottom()),mark.last().toUpperCase(),Cut::mono,C(0xffff9860),.35f);
            break;
    }
}

inline void printMod(Print d,const Plan& p,const juce::String& name) {
    auto& g=d.g;
    if(p.pedal) {
        juce::SharedResourcePointer<pedalStudio::Artwork> studio;
        const auto l=pedalStudio::layout(p.pedal);
        g.setOpacity(1);
        g.drawImage(studio->face(p.pedal).plate,{0,0,316,382.36f},juce::RectanglePlacement::stretchToFit);
        pedalStudio::wordmark(g,l.name.toFloat()*1.58f,p.pedal,name,pedalStudio::print(p.pedal));return;
    }
    const F r=p.body.toFloat();
    if(p.model==1) {
        d.metal(r,p.finish,3);d.ears(r);
        d.rim({44,17,139,111},0xff7b7570);
        d.keys({53,41,122,26},5,red);d.jack(68,97,10);d.text("STEREO",{86,84,79,22},12);
        nameplate(d,p,name,{191,8,276,16},gold);
        for(int i=0;i<11;++i)for(int j=0;j<2;++j)d.box({507.f+j*16,22.f+i*9,11,6},i<2?0xff773733:0xff30513a);
        d.text("L      R",{501,120,45,14},10);d.text("SPACE",{583,16,94,20},15,0xfff79f57);
        for(float x:{482,561})d.box({x,7,1,127},0x87bcbec0);
    } else if(p.model==6) {
        d.wood(r);
        for(float y:{0,94,248,353})d.wood({0,y,251,16});
        for(float x:{15,131})d.ribs({x,25,105,67},3,0xff2e1009);
        d.ribs({15,271,221,78},4,0xff260f07);
        d.metal({13,116,225,91},0xff30201b);
        nameplate(d,p,name,{3,96,245,14},cream);
        d.screw(29,227);d.screw(221,227);
    } else if(p.model==7) {
        d.metal(r,0xff5b594b);d.metal({8,7,446,259},p.finish);
        d.box({13,12,436,47},0xff19191c);nameplate(d,p,name,{20,12,422,47},gold);
        d.keys({119,98,59,30},2,red);d.text("PHASE",{119,132,59,14},10);
        for(float x:{50,99,182,288})d.jack(x,209,16);
        d.text("INPUTS",{23,232,102,20},12);d.text("OUTPUT",{138,232,88,20},12);
        d.text("REMOTE",{238,232,100,20},12);
        for(float x:{21,440})for(float y:{22,250})d.screw(x,y);
    } else {
        d.metal(r,p.finish);
        for(float x:{0,263})d.wood({x,0,24,376});
        nameplate(d,p,name,{30,8,227,29});
        for(float x:{34,153})d.rim({x,40,100,209},0x85eee4da);
        d.wave(166,184,75,22,0xff5cb9cb,3);d.wave(166,184,75,34,0xfff6c287,2);
        d.text("CARRIER",{162,222,84,20},12);
        d.text("MULTIPLIER",{31,254,102,18},11);d.text("MODULATION",{155,254,97,18},11);
        for(float x:{42,244})d.screw(x,342);
    }
}

inline void printDelay(Print d,const Plan& p,const juce::String& name) {
    const F r=p.body.toFloat();d.metal(r,p.finish,p.model==1?15.f:5.f);
    switch(p.model) {
        case 0:
            d.ears(r);nameplate(d,p,name,{42,9,122,22});
            d.ribs({48,43,31,89},12);d.window({178,12,113,29},"REPEAT");d.window({309,12,99,29},"TIME");
            d.window({489,13,93,33},"SYNC");d.keys({486,49,97,23},4,0xff843134);
            for(int j=0;j<5;++j)d.keys({416.f,13.f+j*25,60,24},3,0xff34373a);
            for(float x:{88,194,297,412,481,586})d.rim({x,43,1,94},0x58646d6e);
            d.text("DIGITAL",{588,14,76,22},12);break;
        case 1:
            d.metal({24,29,605,260},0xffc0c0b8);d.box({33,76,586,164},0xff121415);
            d.box({212,78,145,160},0xff48622b);d.rim({361,79,255,157},0xff728840,1,2);
            nameplate(d,p,name,{42,38,204,31},coal);d.ribs({262,42,344,21},4,0x74302721);
            d.box({60,92,125,70},0xff343c39);d.box({66,98,113,58},0xffd9b570);
            for(int i=0;i<17;++i){
                const float x=76+i*5.8f,y=109+(i-8)*(i-8)*.24f;
                d.g.setColour(C(i<12?coal:0xff952414));d.g.drawLine(x,y,x+(8-i)*.64f,y+8,1.5f);
            }
            d.g.setColour(C(coal));d.g.drawLine(122,154,96,118,1.8f);
            d.text("TAPE",{81,130,81,18},13,coal);
            for(float x:{63,134,205,403,475,565})d.jack(x,259,13);
            d.text("ECHO",{383,204,120,24},15,gold);break;
        case 2: {
            juce::Path slope;slope.addQuadrilateral(9,13,429,165,429,331,9,331);
            d.g.setColour(C(0xff191819));d.g.fillPath(slope.createPathWithRoundedCorners(11));
            d.box({10,27,217,105},0xff191819,12);
            nameplate(d,p,name,{19,166,229,39});d.text("BUCKET   BRIGADE",{20,207,221,23},15,red);
            d.text("ANALOG",{245,78,81,25},17,0xff9e392f);
            d.wave(26,259,126,12,0xffcb513a,3);break;
        }
        case 3:
            for(int i=0;i<14;++i){
                const float w=36.f+i*12;
                d.g.setColour(C(0xff157889).withAlpha(1.f-.05f*i));
                d.g.drawEllipse(145-w*.5f,251-w*.135f,w,w*.27f,2.f);
            }
            nameplate(d,p,name,{25,202,274,35},coal);
            for(int i=0;i<5;++i)d.disc(30,122.f+15*i,5,0xff65363b);
            d.wave(164,149,130,11,0xff256978,6);d.text("SIX   TAPS",{170,165,127,18},13,coal);
            for(float x:{7,312})d.metal({x,5,8,351},silver,1);
            break;
        case 4:
            d.rim({8,8,346,196},0xff382335,4,3);d.box({9,201,343,5},0xff34203b);
            for(int i=0;i<11;++i) {
                juce::Path petal;petal.addEllipse(169,218,24,52);
                d.g.setColour(C(0xaff0bacb));d.g.strokePath(petal,juce::PathStrokeType(1.4f),juce::AffineTransform::rotation(i*.5712f,181,269));
            }
            nameplate(d,p,name,{123,134,218,41});d.text("MODULATED",{143,174,175,19},12);
            for(float x:{21,341})for(float y:{75,227})d.screw(x,y);
            break;
        default:
            for(float y:{4,344})d.metal({4,y,329,19},0xffe682ac);
            nameplate(d,p,name,{56,221,225,34},coal);
            d.rim({118,51,102,54},0xff722651);
            d.text("A   +   B",{118,51,102,54},20,coal);
            for(int i=0;i<4;++i)d.wave(29,170+8.f*i,120,7,0xff792047,2+i);
            d.text("STEREO",{114,297,107,20},13,coal);break;
    }
}

inline void printVerb(Print d,const Plan& p,const juce::String& name) {
    const auto r=p.body.toFloat();d.metal(r,p.finish);
    switch(p.model){
        case 0:
            d.metal({15,13,445,281},0xff565551);d.metal({28,26,313,253},0xff72695b,1);
            for(float x:{23,76,290,335}){
                d.metal({x,18,13,267},0xffadaca7,1);
                for(float y:{32,269})d.screw(x+6,y);
            }
            for(float x:{90,278}) {
                d.jack(x,137,14);d.box({x-4,148,8,46},0xff303234);
            }
            d.rim({104,116,161,50},0xffdbc48b);
            nameplate(d,p,name,{108,116,153,50},gold);
            d.text("PLATE",{367,29,78,26},15);break;
        case 1:
            for(float x:{4,353})d.metal({x,1,14,304},0xff403834);
            nameplate(d,p,name,{28,30,217,47});
            d.keys({27,85,317,23},8,0xff833528);d.keys({27,110,317,23},8,0xff272e4b);
            break;
        case 2:
            d.box({112,20,304,47},0x66180908,11);d.metal({129,22,272,34},0xff201817);
            for(float x:{111,377}){d.metal({x,17,43,47},silver);d.screw(x+20,39);}
            d.metal({46,83,443,116},0xff211916);nameplate(d,p,name,{54,92,90,28},cream);
            d.jack(463,144,11);d.screw(22,152);d.screw(510,152);break;
        case 3:
            d.ears(r);nameplate(d,p,name,{135,24,172,59});
            d.keys({445,32,112,26},4,0xffbcbdb7);d.keys({445,61,112,26},4,0xffbcbdb7);
            d.box({319,15,2,78},0xff0e0d0d);break;
        case 4:
            for(int i=0;i<12;++i){
                const float w=21.f+9*i;
                d.g.setColour(C(0x80477bb8));d.g.drawEllipse(141-w*.5f,229-w*.34f,w,w*.68f,1.5f);
            }
            d.disc(141,229,29,0xff101118);nameplate(d,p,name,{45,178,193,31});
            for(int i=0;i<5;++i)d.disc(18,106.f+i*14,4,0xff6d3438);
            break;
        default:
            d.window({126,20,148,94},"GATE");d.rim({118,10,164,289},0xffaca394);
            nameplate(d,p,name,{18,26,97,28});d.rim({10,10,102,289},0xffaca394);
            d.keys({130,117,141,21},5,0xffc7b6a2);break;
    }
    const auto strip=p.extension.toFloat();
    d.metal(strip,0xff282a2d);
    if(strip.getHeight()>100)d.text("CHIMERA",{strip.getX(),10,strip.getWidth(),18},12,gold);
    for(float x:{strip.getX()+9,strip.getRight()-9})d.screw(x,strip.getCentreY());
}

inline int compactPosition(int family,int model,int index) {
    const auto p=plan(family,model);
    auto centre=[&](int i){return p.cells[size_t(i+(family==2?1:0))].getCentreX();};
    int pos=0;
    for(int i=0;i<3;++i)
        if(centre(i)<centre(index) || (centre(i)==centre(index) && i<index))++pos;
    return pos;
}
inline int style(const Plan& p) {
    if(p.family==1)return p.model==3?2:p.model==1?1:0;
    if(p.family==2)return p.model==3?2:p.model==2?1:0;
    return p.model==6?3:p.model==8?2:0;
}

inline void plate(G& g,const Plan& p) {
    const juce::String name=juce::String::fromUTF8(effectFamilyMenuName(p.family,p.model));
    if(p.family==10)printMod({g},p,name);
    if(p.family==1)printDelay({g},p,name);
    if(p.family==2)printVerb({g},p,name);
}
inline void pilot(G& g,F r,bool active) {
    const G::ScopedSaveState scope(g);const float scale=r.getWidth()/20;
    g.addTransform(juce::AffineTransform::scale(scale).translated(r.getCentreX()-34*scale,r.getCentreY()-11*scale));
    pedalStudio::hardware::lamp(g,active);
}
inline bool footswitch(const Plan& p) {
    return p.pedal || (p.family==10 && p.model==8) || (p.family==1 && p.model>=2) || (p.family==2 && p.model==4);
}
inline bool twin(const Plan& p) {return (p.family==1 && p.model>=3) || (p.family==2 && p.model==4);}
inline void plunger(G& g,F r,bool down) {
    const G::ScopedSaveState scope(g);const float scale=juce::jmin(r.getWidth(),r.getHeight())/54.f;
    g.addTransform(juce::AffineTransform::scale(scale).translated(r.getCentreX()-34*scale,r.getCentreY()-46*scale));
    pedalStudio::hardware::stomp(g,down);
}
inline void powerSwitch(G& g,const Plan& p,F r,bool active,bool down) {
    Print d{g};
    if(p.pedal==32) {
        d.metal(r.reduced(1),0xff252426);d.ribs(r.reduced(9,12),14);
        d.box(r.reduced(20,34),0xff19181b);d.text("CHIMERA",r,20,0xff9a968d);
    } else if(footswitch(p))plunger(g,r,down);
    else {
        d.box(r,0xff090808);d.metal(r.reduced(2),active?0xff743431:0xff292931,2);
        d.text(active?"ON":"OFF",r,12);
    }
}
struct PowerButton final : juce::Button {
    Plan spec;
    PowerButton():juce::Button("Bypass") {setTooltip("ON / OFF");setMouseCursor(juce::MouseCursor::PointingHandCursor);}
    void paintButton(G& g,bool hover,bool down) override {
        const auto r=getLocalBounds().toFloat();powerSwitch(g,spec,r,getToggleState(),down);
        if(hover || hasKeyboardFocus(true))Print{g}.rim(r.reduced(1),gold,6);
    }
};
struct FootLook final : juce::LookAndFeel_V4 {
    void drawButtonBackground(G& g,juce::Button& button,const C&,bool hover,bool down) override {
        const auto r=button.getLocalBounds().toFloat();plunger(g,r,down);
        pilot(g,r.withSizeKeepingCentre(14,14).withCentre({14,r.getCentreY()}),button.getToggleState());
        if(hover || button.hasKeyboardFocus(true))Print{g}.rim(r.reduced(1),gold,5);
    }
    void drawButtonText(G&,juce::TextButton&,bool,bool) override {}
};

// Cache the reduced artwork, never a live control or parameter.
inline void thumbnail(G& target,F bounds,int family,int model) {
    if(bounds.isEmpty())return;
    const auto key=juce::int64(0x4348504f53540000LL)+family*256+model;
    auto image=juce::ImageCache::getFromHashCode(key);
    if(image.isNull()){
        const auto p=plan(family,model);const auto r=p.body.expanded(3);
        image=juce::Image(juce::Image::ARGB,r.getWidth(),r.getHeight(),true);
        G g(image);g.setOrigin(-r.getX(),-r.getY());plate(g,p);
        pilot(g,p.lamp.toFloat(),true);powerSwitch(g,p,p.power.toFloat(),true,false);
        Print d{g};
        for(int i=0;i<p.count();++i){
            const auto cell=p.cells[size_t(i)];
            if(!p.body.contains(cell))continue;
            auto area=cell.toFloat().withTrimmedTop(12);
            if(p.stepped(i)){
                if(twin(p))plunger(g,area,false);
                else d.metal(area.reduced(6),0xff342d2b);
            } else if(p.fader(i)){
                d.box(area.withSizeKeepingCentre(6,area.getHeight()),coal);
                d.metal(area.withSizeKeepingCentre(35,23).translated(0,18.f*(i%3-1)),coal);
            } else pedalStudio::dial(g,area,.32f+.125f*(i%4),p.lettering(i)==cream,false);
        }
        juce::ImageCache::addImageToCache(image,key);
    }
    G::ScopedSaveState scope(target);
    target.setImageResamplingQuality(G::highResamplingQuality);
    target.drawImage(image,bounds,juce::RectanglePlacement::centred);
}
} // namespace spectralforge::postMotion
