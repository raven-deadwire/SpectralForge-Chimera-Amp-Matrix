#pragma once
#include "EffectSelectionCatalog.h"

namespace spectralforge::postMotion {
using G=juce::Graphics;
using R=juce::Rectangle<int>;
using F=juce::Rectangle<float>;
using C=juce::Colour;
using U=juce::uint32;
constexpr U ivory=0xfffff1d8,inkBlack=0xff18191d;
enum class Gauge { strip, column, dots, needle, digits };

// Only the rail spacing is fixed. Control indices follow the parameter
// bindings, regardless of how the engraver arranges the physical controls.
struct Plan {
    int family{},model{};
    R body{0,0,700,200},title,power,lamp,meter,display;
    std::array<R,9> cells{};
    U finish{},ink=ivory,accent=0xffffbc61;
    Gauge gauge=Gauge::strip;
    int knob{};
    int count() const {return family==2?9:family==1?4:3;}
    bool stepped(int i) const {return (family==1 && i==3)||(family==2 && i==8);}
    bool fader(int i) const {return family==2 && model==1 && i<6;}
    void face(U base,U letters,U highlight,int finishId,R label,R button,R light,Gauge type,R level) {
        finish=base;ink=letters;accent=highlight;knob=finishId;
        title=label;power=button;lamp=light;gauge=type;meter=level;
    }
    void at(int i,int x,int y,int w,int h) {cells[size_t(i)]={x,y,w,h};}
    U lettering(int i) const {
        if(family==10 && model==0)return ivory;
        if(family==10 && model==3 && i!=2)return ivory;
        if(family==1 && model==2 && i!=0)return ivory;
        if(family==2 && model==2)return ivory;
        return ink;
    }
};

inline Plan plan(int family,int model) {
    Plan p;p.family=family;p.model=model;
    using M=Gauge;
    if(family==10) { // RATE / DEPTH / MIX
        switch(model) {
            case 0: // Azure Chorus. Black pot shelf and blue enamel.
                p.face(0xff83bdd2,inkBlack,0xff75edfd,1,{60,78,166,43},{589,144,64,34},{611,51,20,20},M::strip,{67,136,152,21});
                p.at(0,254,37,107,125);p.at(1,372,37,107,125);p.at(2,485,66,75,85);break;
            case 1: // Spatial Chorus. Broadcast console with a tall LED column.
                p.face(0xff252933,ivory,0xffa7df6a,2,{52,22,184,38},{55,137,58,36},{129,146,18,18},M::column,{599,27,32,144});
                p.at(0,281,55,89,105);p.at(1,380,55,89,105);p.at(2,480,55,89,105);break;
            case 2: // Stone Phase. The sweep dominates the centre.
                p.face(0xff35242a,ivory,0xffff8956,0,{452,21,177,42},{54,133,66,36},{77,104,20,20},M::dots,{152,38,104,17});
                p.at(0,278,18,144,164);p.at(1,150,76,97,100);p.at(2,485,81,95,94);break;
            case 3: // Tidal Flange. Inked metal, offset blend.
                p.face(0xffd4d4cc,inkBlack,0xffff78ad,0,{257,20,189,45},{589,115,62,37},{611,84,18,18},M::column,{56,32,24,136});
                p.at(0,111,45,111,117);p.at(1,469,45,100,117);p.at(2,308,85,87,93);break;
            case 4: // Drift Vibrato. Blue waves with a large depth control.
                p.face(0xff126675,ivory,0xffc9f7ec,1,{469,16,182,39},{62,146,60,33},{135,153,19,19},M::needle,{51,31,142,94});
                p.at(0,225,62,89,101);p.at(1,332,24,128,151);p.at(2,515,78,89,92);break;
            case 5: // Pulse Tremolo. Black wedge on bare aluminium.
                p.face(0xffd1cbbb,inkBlack,0xfffc7955,6,{257,111,169,40},{594,142,59,35},{616,112,16,16},M::dots,{252,161,181,16});
                p.at(0,69,29,132,143);p.at(1,455,52,116,114);p.at(2,297,14,89,88);break;
            case 6: // Spin Cabinet. Walnut louvers and a brass control sill.
                p.face(0xff543322,ivory,0xffffbd63,3,{55,30,168,33},{592,124,58,35},{610,94,18,18},M::needle,{65,88,142,86});
                p.at(0,250,82,98,96);p.at(1,359,82,98,96);p.at(2,468,82,98,96);break;
            case 7: // Lunar Vibe. A centrally lit optical phase cell.
                p.face(0xff353139,ivory,0xffe7bc63,1,{73,24,159,39},{566,131,67,38},{339,86,22,22},M::strip,{453,27,177,20});
                p.at(0,382,63,116,118);p.at(1,206,63,116,118);p.at(2,79,88,81,87);break;
            default: // Ring Forge. Separate carrier and modulation banks.
                p.face(0xff222426,ivory,0xff83e4e5,0,{88,25,147,36},{582,119,55,36},{600,87,18,18},M::column,{336,36,28,131});
                p.at(0,386,51,110,125);p.at(1,225,79,88,93);p.at(2,104,79,88,93);break;
        }
    } else if(family==1) { // TIME / FEEDBACK / MIX / TEMPO SYNC
        switch(model) {
            case 0: // Vector 229. Time and level share the red instrument rail.
                p.face(0xff24282d,ivory,0xffff5c41,0,{45,19,139,31},{606,108,46,34},{620,76,18,18},M::digits,{205,13,118,42});
                p.display={337,13,136,42};
                p.at(0,351,72,110,111);p.at(1,208,78,101,99);p.at(2,61,78,104,99);p.at(3,486,81,98,81);break;
            case 1: // Orbit 201. Tape deck, green head panel and moving coil.
                p.face(0xff172621,ivory,0xffebc772,1,{48,13,156,35},{600,127,52,37},{617,96,18,18},M::needle,{58,71,145,98});
                p.at(0,220,56,124,126);p.at(1,360,66,94,106);p.at(2,472,66,94,106);p.at(3,538,11,113,55);break;
            case 2: // Memory Trail. Broad black diagonal and vermilion print.
                p.face(0xffd4ccc0,inkBlack,0xffff633f,0,{459,137,172,38},{56,138,57,34},{129,146,18,18},M::dots,{281,144,154,20});
                p.at(0,512,17,112,108);p.at(1,263,19,106,109);p.at(2,89,19,109,99);p.at(3,386,22,100,66);break;
            case 3: // Tap Cloud. Six successive reflections.
                p.face(0xffb7c6c9,inkBlack,0xff64d6e9,2,{260,24,177,38},{56,148,61,33},{132,155,18,18},M::strip,{506,34,130,20});
                p.at(0,70,20,116,115);p.at(1,219,81,92,93);p.at(2,382,81,92,93);p.at(3,529,91,106,63);break;
            case 4: // Bloom Delay. Petals around the large time dial.
                p.face(0xff632c58,ivory,0xfff8b2da,1,{54,20,162,41},{590,135,60,36},{611,105,18,18},M::dots,{449,28,179,18});
                p.at(0,267,26,142,147);p.at(1,135,79,94,92);p.at(2,445,70,97,99);p.at(3,42,87,88,69);break;
            default: // Dual Digital. Two linked channels and a clock readout.
                p.face(0xffdc80aa,inkBlack,0xffff9dc8,0,{62,28,148,35},{580,136,61,34},{602,104,18,18},M::strip,{505,30,139,20});
                p.display={221,22,122,41};
                p.at(0,64,78,108,105);p.at(1,219,81,102,99);p.at(2,374,32,100,134);p.at(3,479,89,95,73);break;
        }
    } else { // DECAY / SIZE / DAMPING / MIX / PRE-DELAY / LOW CUT / TONE / WIDTH / FREEZE
        switch(model) {
            case 0: // Steel 140. Tensioned plate with two suspension bars.
                p.face(0xff53524d,ivory,0xffe3c790,2,{56,26,138,34},{67,133,57,32},{136,140,18,18},M::dots,{60,83,122,18});
                p.at(0,229,41,91,111);p.at(3,334,41,86,111);
                p.at(1,451,20,61,75);p.at(2,520,20,65,75);p.at(4,593,20,65,75);
                p.at(5,451,104,61,73);p.at(6,520,104,65,73);p.at(7,593,104,65,73);p.at(8,184,124,42,53);break;
            case 1: // Hall 224. Six long faders below the LED displays.
                p.face(0xffd8d1bd,inkBlack,0xffff6241,0,{48,13,147,33},{592,14,59,33},{561,21,18,18},M::column,{514,13,25,173});
                p.display={205,13,129,33};
                for(int i=0;i<6;++i)p.at(i,43+i*76,57,72,128);
                p.at(6,548,60,54,72);p.at(7,607,60,54,72);p.at(8,559,134,87,53);break;
            case 2: // Spring Tank. Brown grille cloth above the amplifier strip.
                p.face(0xff714633,ivory,0xffe9bb7a,1,{56,21,164,37},{589,22,59,33},{557,29,18,18},M::strip,{382,28,153,23});
                p.at(0,41,85,76,89);p.at(3,120,85,76,89);p.at(6,199,85,76,89);
                p.at(1,303,91,65,79);p.at(2,375,91,65,79);p.at(4,447,91,65,79);
                p.at(5,519,91,65,79);p.at(7,591,91,65,79);p.at(8,253,11,85,51);break;
            case 3: // Hall Prime. Broad centre encoder and twin red windows.
                p.face(0xff242629,ivory,0xfffc6348,2,{43,22,150,42},{593,26,60,36},{562,35,18,18},M::column,{261,19,25,160});
                p.display={440,28,107,35};
                p.at(0,303,29,120,138);p.at(1,43,88,63,82);p.at(2,113,88,64,82);p.at(3,185,88,64,82);
                p.at(4,439,90,52,73);p.at(5,495,90,52,73);p.at(6,553,90,52,73);p.at(7,611,90,52,73);p.at(8,196,16,57,54);break;
            case 4: // Void Space. Orbit around the decay control.
                p.face(0xff171a27,ivory,0xff85baff,0,{52,19,152,35},{594,23,55,34},{567,30,18,18},M::dots,{472,29,82,19});
                p.at(0,297,36,106,127);p.at(1,48,75,73,79);p.at(2,129,97,72,84);p.at(3,489,97,72,84);
                p.at(4,575,75,77,79);p.at(5,208,18,66,69);p.at(6,215,104,68,74);p.at(7,419,104,64,74);p.at(8,403,17,63,53);break;
            default: // Gated Room. AMS-style readout and two parameter tiers.
                p.face(0xff3c4144,ivory,0xffff983f,0,{48,10,152,30},{586,136,64,35},{610,106,17,17},M::strip,{59,136,130,21});
                p.display={56,48,142,57};
                for(int i=0;i<4;++i)p.at(i,224+89*i,14,78,81);
                for(int i=4;i<8;++i)p.at(i,224+89*(i-4),103,78,81);
                p.at(8,576,55,87,48);break;
        }
    }
    return p;
}

inline int compactPosition(int family,int model,int index) {
    const auto p=plan(family,model);
    // The three public overview parameters omit the reverb decay.
    const auto x=[&](int i){return p.cells[size_t(i+(family==2?1:0))].getCentreX();};
    int column=0;
    for(int i=0;i<3;++i)if(x(i)<x(index) || (x(i)==x(index) && i<index))++column;
    return column;
}
inline int style(const Plan& p) {return p.knob;}
} // namespace spectralforge::postMotion
