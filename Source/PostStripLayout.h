#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>

namespace spectralforge::postHardware {
using StripBox=juce::Rectangle<int>;
enum class Instrument {
    blackArc, ivoryArc, creamArc, centreZero, backlit, bridge, oval, blueArc,
    ladder, dots, columns, hold, phosphor, ruby, amber, ice
};

// Coordinates are local to the 864 x 64 face. A cell includes its label and
// value editor. The front indices are visual positions, never host indices.
struct Strip {
    StripBox title,meter;
    std::array<StripBox,5> cells{};
    Instrument instrument{};
    int count{};
    bool delay{};
    StripBox readout() const {
        return {meter.getX()+2,meter.getBottom()-14,meter.getWidth()-4,13};
    }
    StripBox sync() const {
        return {meter.getCentreX()-29,1,58,14};
    }
};

inline constexpr bool outboardFamily(int family){return family>=7 && family<=9;}
inline int faceID(int family,int model) {
    const int bank=outboardFamily(family)?(family-7)*6:family==10?18:family==1?27:33;
    return bank+juce::jlimit(0,family==10?8:5,model);
}

inline Strip stripFor(int family,int model) {
    using I=Instrument;
    Strip s;
    s.delay=family==1;
    auto mark=[&](int x,int w,int height=40){s.title={x,(64-height)/2,w,height};};
    auto meter=[&](I type,int x,int width) {
        s.instrument=type;
        s.meter={x,s.delay?16:5,width,s.delay?44:54};
    };
    auto row=[&](int x,int count,int pitch,int h=60) {
        for(int k=0;k<count;++k)
            s.cells[size_t(s.count++)]={x+k*pitch,(64-h)/2,pitch-4,h};
    };
    // Each grouping follows the function blocks of its reference, flattened
    // only where the expanded unit has multiple stacked rotary controls.
    switch(faceID(family,model)) {
        case 0:  meter(I::blackArc,26,103);row(139,4,111);row(600,1,112);mark(716,123,31);break;
        case 1:  mark(26,135,34);row(171,2,119);row(416,2,102,50);row(626,1,87,51);meter(I::ivoryArc,721,116);break;
        case 2:  mark(28,161,42);row(204,1,132);meter(I::creamArc,348,173);row(538,1,132);row(679,2,80,49);break;
        case 3:  mark(30,122,36);row(164,3,104,54);meter(I::centreZero,487,108);row(606,1,127);row(738,1,103,52);break;
        case 4:  row(25,4,106,58);mark(460,139,34);meter(I::backlit,611,111);row(730,1,112);break;
        case 5:  mark(28,151);row(193,2,118);row(458,2,121);meter(I::bridge,712,125);break;
        case 6:  mark(37,188);row(255,1,144);row(424,1,96,48);meter(I::dots,538,91);row(642,2,100,52);break;
        case 7:  mark(31,136);row(178,2,108);meter(I::oval,404,138);row(552,3,97,55);break;
        case 8:  row(26,2,99,52);row(233,1,114);mark(359,153,40);row(520,1,101);meter(I::blueArc,627,102);row(735,1,106,52);break;
        case 9:  row(31,1,130);row(178,1,120);meter(I::columns,311,98);mark(429,163,39);row(614,2,111,53);break;
        case 10: mark(33,158);row(208,2,125);row(482,1,107,52);meter(I::ladder,600,118);row(731,1,109,55);break;
        case 11: meter(I::hold,52,116);row(190,1,136);row(349,1,121);row(479,2,94,48);mark(680,151,37);break;
        case 12: mark(27,137,34);row(180,2,108);row(412,2,107);row(635,1,103,51);meter(I::ladder,744,95);break;
        case 13: row(28,3,109);mark(374,140,38);row(528,2,106,51);meter(I::dots,747,91);break;
        case 14: mark(35,158);row(213,2,102);row(422,1,95,48);row(525,2,104);meter(I::amber,742,93);break;
        case 15: row(32,3,110);row(379,2,101,49);meter(I::ladder,588,98);mark(694,139,32);break;
        case 16: mark(28,142);row(181,4,105,53);row(609,1,108);meter(I::hold,725,113);break;
        case 17: row(28,2,104,52);mark(246,151,37);row(409,2,110);row(637,1,106,52);meter(I::amber,749,90);break;
        // Modulation
        case 18: mark(38,171,43);row(233,2,147);meter(I::ice,551,118);row(694,1,138,51);break;
        case 19: mark(32,167,33);meter(I::columns,227,153);row(413,3,139,51);break;
        case 20: row(39,1,179);mark(260,176,47);row(454,2,133,52);meter(I::dots,730,102);break;
        case 21: mark(34,194);row(254,1,150);meter(I::columns,426,96);row(552,2,141,56);break;
        case 22: meter(I::blackArc,34,139);row(192,2,153);mark(511,169,41);row(694,1,142);break;
        case 23: row(45,1,148);row(224,2,139,55);meter(I::dots,528,103);mark(646,182,38);break;
        case 24: mark(62,160,32);row(248,1,147,57);row(407,2,135,52);meter(I::backlit,694,116);break;
        case 25: mark(46,158,40);row(242,2,151);row(557,1,133,51);meter(I::ruby,716,116);break;
        case 26: row(53,1,157);meter(I::columns,216,94);mark(333,149,38);row(500,2,158);break;
        // Delay: the SYNC switch belongs to the meter bay, clear of its scale.
        case 27: mark(30,157,38);meter(I::ruby,203,135);row(358,1,164);row(538,2,147,52);break;
        case 28: meter(I::ivoryArc,32,133);mark(182,173,41);row(370,1,151);row(540,2,144,54);break;
        case 29: row(28,2,147);meter(I::dots,346,120);row(484,1,152);mark(652,180,43);break;
        case 30: mark(29,148);row(190,1,143);meter(I::phosphor,348,164);row(531,2,152,56);break;
        case 31: mark(43,156,42);row(222,1,164);row(406,2,134,52);meter(I::dots,704,126);break;
        case 32: row(41,2,146);mark(348,180,36);row(542,1,153);meter(I::ice,714,113);break;
        // Reverb
        case 33: row(51,1,142);mark(221,155,40);row(401,2,142,54);meter(I::dots,701,127);break;
        case 34: mark(40,177,36);row(246,3,137,58);meter(I::columns,683,141);break;
        case 35: mark(56,169,38);row(250,3,144);meter(I::amber,704,107);break;
        case 36: meter(I::columns,33,118);mark(179,173,35);row(375,1,163);row(547,2,139,51);break;
        case 37: row(30,1,159);mark(206,181);row(415,2,146,53);meter(I::dots,721,112);break;
        case 38: mark(36,165,35);meter(I::ruby,216,149);row(383,3,150,58);break;
        default: jassertfalse;break;
    }
    return s;
}
}
