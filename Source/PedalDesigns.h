#pragma once
#include "PedalBoardCatalog.h"
#include <string_view>

namespace spectralforge::pedalStudio {
// One registered print per stable model. The white/red/black separations have
// hand-trimmed bounds. No slot number, bank or parameter chooses the artwork.
enum class Sheet { none, a, fuzz, b, c };
enum class Chassis { diecast, pad, square, rack, wedge, round, slider, treadle, split, console };
enum class Knob { black, ivory, brass, chrome, blue, red, amber, oxblood };
struct Design {
    const char* motif;
    Sheet sheet;
    int left,top,right,bottom;
    juce::uint32 enamel,ink,accent;
    Chassis chassis;
    Knob knob;
};
inline constexpr std::array<Design,pedalModelCount> designs{{
    {},
    // Drives. Control order and model IDs belong to the processor.
    {"lynx",Sheet::a,0,1,376,277,0x207e37,0xfff6d8,0x162a14,Chassis::pad,Knob::black},
    {"solar lion",Sheet::a,376,1,752,277,0xd6a951,0x351e13,0x922505,Chassis::wedge,Knob::oxblood},
    {"lightning rat",Sheet::a,752,1,1124,277,0x1e1e20,0xfff6dc,0xff5540,Chassis::square,Knob::black},
    {"kraken",Sheet::a,1124,1,1509,277,0x1e2125,0xf4ce73,0xfb7336,Chassis::console,Knob::black},
    {"stag beetle",Sheet::a,1509,1,1877,277,0x313238,0xe8edf0,0x53d6ce,Chassis::rack,Knob::chrome},
    // Dynamics
    {"clockwork",Sheet::a,0,278,368,563,0xe1ded0,0x151921,0x186650,Chassis::diecast,Knob::black},
    {"boar",Sheet::a,368,278,745,563,0xb42119,0xfff5d6,0x2a1413,Chassis::diecast,Knob::black},
    {"watchful eye",Sheet::a,745,278,1132,563,0xf4cb46,0x19251b,0x176a54,Chassis::square,Knob::black},
    {"falcon",Sheet::a,1132,278,1495,563,0xb4b8b6,0x172332,0x234e83,Chassis::console,Knob::chrome},
    {"winged valves",Sheet::a,1495,278,1877,563,0x332854,0xffdf90,0xf0ab5d,Chassis::rack,Knob::brass},
    // Envelope filters
    {"koi",Sheet::a,0,564,363,838,0xc8c6b3,0x111d1a,0xa01830,Chassis::console,Knob::black},
    {"nautilus",Sheet::a,363,564,750,838,0xddc495,0x262524,0xa13a16,Chassis::wedge,Knob::black},
    {"scorpion",Sheet::a,750,564,1113,838,0xb8bdbb,0x151e25,0x973119,Chassis::wedge,Knob::amber},
    {"humpback",Sheet::a,1113,564,1496,838,0x532977,0xf6ebfa,0xf9ac54,Chassis::diecast,Knob::black},
    {"mandrill",Sheet::a,1496,564,1877,838,0x963c52,0xf5e6dc,0xffb276,Chassis::pad,Knob::black},
    // Five dedicated original engravings, trimmed to exclude the bevel.
    {"raven",Sheet::fuzz,43,282,373,600,0xc7c7c2,0x171515,0xad1d20,Chassis::wedge,Knob::black},
    {"ouroboros",Sheet::fuzz,439,278,746,584,0x95120d,0xffdf9c,0x2b1917,Chassis::round,Knob::black},
    {"wolf",Sheet::fuzz,809,265,1139,609,0xaba79e,0x171615,0x886028,Chassis::wedge,Knob::black},
    {"ram",Sheet::fuzz,1188,339,1519,602,0x9bb481,0x191b14,0x883124,Chassis::split,Knob::black},
    {"twin serpents",Sheet::fuzz,1577,331,1909,606,0x477a48,0xffefd2,0xff782c,Chassis::split,Knob::ivory},
    // Boost
    {"swan",Sheet::b,0,0,385,264,0xf1ede2,0x272522,0x177783,Chassis::square,Knob::black},
    {"winged dagger",Sheet::b,385,0,755,264,0x959b93,0x1a2528,0x562d1e,Chassis::rack,Knob::ivory},
    {"bee",Sheet::b,755,0,1096,264,0xebdfba,0x191913,0xac5913,Chassis::diecast,Knob::black},
    {"mirror peaks",Sheet::b,1096,0,1499,264,0x202630,0xe3c888,0x83cdec,Chassis::square,Knob::black},
    {"fist",Sheet::b,0,264,372,524,0xcbc9bf,0x19171a,0x9d2230,Chassis::console,Knob::black},
    // Additional drive, wah and graphic EQ
    {"bison",Sheet::b,372,264,756,524,0xf3ca2c,0x201b0d,0x9a380e,Chassis::pad,Knob::black},
    {"labyrinth skull",Sheet::b,756,264,1107,524,0xeee5cd,0x182944,0x8d3526,Chassis::diecast,Knob::ivory},
    {"crossed hammers",Sheet::b,1107,264,1499,524,0xd3a024,0x1f1713,0x8c2813,Chassis::diecast,Knob::black},
    {"electric eels",Sheet::b,0,525,378,782,0x625089,0xffead9,0xffb454,Chassis::pad,Knob::blue},
    {"claw",Sheet::b,378,525,751,782,0x292929,0xe7ded0,0xe88734,Chassis::treadle,Knob::chrome},
    {"pipe organ",Sheet::b,751,525,1096,782,0xbec2c4,0x25262d,0x235e8d,Chassis::slider,Knob::blue},
    // Modulation and pitch
    {"songbirds",Sheet::b,1096,525,1499,782,0x85c6df,0x162b3d,0xa53334,Chassis::pad,Knob::black},
    {"saturn",Sheet::b,0,782,366,1049,0x75618e,0xffefdd,0xf9ad55,Chassis::rack,Knob::ivory},
    {"stone circle",Sheet::b,366,782,740,1049,0xbac2c0,0x141a1a,0xb63719,Chassis::console,Knob::black},
    {"breaker",Sheet::b,740,782,1106,1049,0xb5cdc4,0x162e22,0x087953,Chassis::wedge,Knob::black},
    {"jellyfish",Sheet::b,1106,782,1499,1049,0x27789a,0xfff2d2,0xffbd43,Chassis::square,Knob::ivory},
    {"heartbeat",Sheet::c,0,0,384,282,0xc9c6c4,0x1d1627,0xa51f47,Chassis::console,Knob::black},
    {"iceberg",Sheet::c,384,0,758,282,0x825038,0xffefcd,0xffaf69,Chassis::pad,Knob::black},
    {"prism",Sheet::c,758,0,1135,282,0x323c58,0xfaf2e7,0x70d5ef,Chassis::square,Knob::ivory},
    // Expansion A
    {"armillary",Sheet::c,1135,0,1480,282,0x24649e,0xfaf4e3,0xf8c367,Chassis::console,Knob::ivory},
    {"pistons",Sheet::c,1480,0,1877,282,0x202023,0xdde8ee,0x7eadee,Chassis::diecast,Knob::blue},
    {"crosshair",Sheet::c,0,282,374,558,0x151416,0xf1eeeb,0xf13923,Chassis::square,Knob::black},
    {"tiger",Sheet::c,374,282,752,558,0x474847,0xf6ebe0,0xff7336,Chassis::treadle,Knob::chrome},
    {"synthesizer",Sheet::c,752,282,1126,558,0x30244f,0xfff2d5,0xfa54ad,Chassis::rack,Knob::ivory},
    {"ferryman",Sheet::c,1126,282,1491,558,0x272b2f,0xf4eadc,0xf35e40,Chassis::console,Knob::red},
    // Expansion B
    {"seven swords",Sheet::c,1491,282,1877,558,0xe2dfcf,0x192025,0x944329,Chassis::slider,Knob::ivory},
    {"masks",Sheet::c,0,559,374,838,0x161819,0xe6e6de,0xe14531,Chassis::treadle,Knob::black},
    {"twin volcanoes",Sheet::c,374,559,740,838,0xaf231d,0xffe5bd,0xffae3d,Chassis::split,Knob::black},
    {"bat",Sheet::c,740,559,1137,838,0x562679,0xffeaff,0xee6b9f,Chassis::square,Knob::chrome},
    {"fire dragon",Sheet::c,1137,559,1518,838,0x292629,0xf2d9aa,0xff4e23,Chassis::diecast,Knob::red},
    {"longbow",Sheet::c,1518,559,1877,838,0xb62019,0xffe9db,0x28181c,Chassis::treadle,Knob::black}
}};
static_assert([] {
    for(size_t i=1;i<designs.size();++i) {
        const auto& d=designs[i];
        if(!d.motif || !*d.motif || d.sheet==Sheet::none || d.right<=d.left || d.bottom<=d.top)return false;
        for(size_t j=1;j<i;++j) {
            const auto& other=designs[j];
            if(std::string_view(d.motif)==other.motif)return false;
            if(d.sheet==other.sheet && d.left<other.right && other.left<d.right
               && d.top<other.bottom && other.top<d.bottom)return false;
        }
    }
    return true;
}(),"Each PRE model needs its own non-overlapping illustration");
inline const Design& design(int model) noexcept {
    return designs[juce::isPositiveAndBelow(model,pedalModelCount)?size_t(model):0];
}
inline juce::Colour enamel(juce::uint32 rgb) {return juce::Colour(0xff000000u|rgb);}
inline juce::Colour print(int model) {return enamel(design(model).ink);}
inline bool dark(int model) {return print(model).getRed()>150;}
} // namespace spectralforge::pedalStudio
