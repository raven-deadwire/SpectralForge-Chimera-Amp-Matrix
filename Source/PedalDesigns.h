#pragma once
#include "PedalBoardCatalog.h"
#include <string_view>

namespace spectralforge::pedalStudio {
// One registered print per stable model. The white/red/black separations have
// hand-trimmed bounds. No slot number, bank or parameter chooses the artwork.
enum class Sheet { none, a, fuzz, b, c, cthulhu, mammoth, filament, monolith };
enum class Knob { black, ivory, brass, chrome, blue, red, amber, oxblood };
struct Design {
    const char* motif;
    Sheet sheet;
    int left,top,right,bottom;
    juce::uint32 enamel,ink,accent;
    Knob knob;
};
inline constexpr std::array<Design,pedalModelCount> designs{{
    {},
    // Drives. Control order and model IDs belong to the processor.
    {"lynx",Sheet::a,0,1,376,277,0x008960,0xfffbee,0x152f25,Knob::black},
    {"solar lion",Sheet::a,376,1,752,277,0xd8a648,0x46240d,0x922505,Knob::oxblood},
    {"lightning rat",Sheet::a,752,1,1124,277,0x161719,0xf6f6e9,0xff5540,Knob::black},
    {"kraken",Sheet::a,1124,1,1509,277,0x16171b,0xffdd68,0xfb7336,Knob::black},
    {"stag beetle",Sheet::a,1509,1,1877,277,0x18191b,0xeff2f3,0x8bdbdf,Knob::black},
    // Dynamics
    {"clockwork",Sheet::a,0,278,368,563,0xe9e8df,0x181c25,0x186650,Knob::black},
    {"boar",Sheet::a,368,278,745,563,0xe02e30,0x130f16,0x442220,Knob::black},
    {"watchful eye",Sheet::a,745,278,1132,563,0xffce11,0x162440,0x176a54,Knob::black},
    {"falcon",Sheet::a,1132,278,1495,563,0xc6c4bc,0xf9f8ec,0xd29750,Knob::chrome},
    {"winged valves",Sheet::a,1495,278,1877,563,0x302f47,0xfff4da,0xe5b683,Knob::black},
    // Envelope filters
    {"koi",Sheet::a,0,564,363,838,0xaaa79c,0xbdef49,0xf55ac5,Knob::black},
    {"nautilus",Sheet::a,363,564,750,838,0xc7c1b4,0xf0f5fc,0x8feecf,Knob::black},
    {"scorpion",Sheet::a,750,564,1113,838,0xbdbebd,0xeaf5fa,0xff8170,Knob::black},
    {"humpback",Sheet::a,1113,564,1496,838,0x2a1533,0xf6ebfa,0xf9ac54,Knob::black},
    {"mandrill",Sheet::a,1496,564,1877,838,0xe4ceb0,0x211f24,0x88592f,Knob::black},
    // Five dedicated original engravings, trimmed to exclude the bevel.
    {"raven",Sheet::fuzz,43,282,373,600,0xeae7dd,0x161718,0xb92623,Knob::black},
    {"ouroboros",Sheet::fuzz,439,278,746,584,0x95120d,0xffdf9c,0x2b1917,Knob::black},
    {"wolf",Sheet::fuzz,809,265,1139,609,0xc0bdb1,0x1c1c1a,0x5d584d,Knob::black},
    {"woolly mammoth",Sheet::mammoth,0,0,1448,1086,0xc7c6bb,0x151820,0xf6bc2d,Knob::black},
    {"twin serpents",Sheet::fuzz,1577,331,1909,606,0x175732,0xa3f5ed,0xfe723b,Knob::black},
    // Boost
    {"swan",Sheet::b,0,0,385,264,0xf7f6ee,0x151618,0x273340,Knob::black},
    {"winged dagger",Sheet::b,385,0,755,264,0x96a4af,0x131c23,0x283037,Knob::black},
    {"bee",Sheet::b,755,0,1096,264,0xf9f1dd,0x181616,0x523720,Knob::black},
    {"mirror peaks",Sheet::b,1096,0,1499,264,0x121316,0xf4f0e8,0x9bc8ed,Knob::chrome},
    {"fist",Sheet::b,0,264,372,524,0xbfc1ba,0xfff6e6,0xffcf1c,Knob::black},
    // Additional drive, wah and graphic EQ
    {"bison",Sheet::b,372,264,756,524,0xf9cd1b,0x1c1c16,0x944922,Knob::chrome},
    {"labyrinth skull",Sheet::b,756,264,1107,524,0xebe4c8,0x202028,0x1d3342,Knob::black},
    {"crossed hammers",Sheet::b,1107,264,1499,524,0xf7c528,0x1c1513,0x362416,Knob::black},
    {"electric eels",Sheet::b,0,525,378,782,0xf3f2e8,0xb71a24,0xc83826,Knob::red},
    {"claw",Sheet::b,378,525,751,782,0x292929,0xe7ded0,0xe88734,Knob::chrome},
    {"pipe organ",Sheet::b,751,525,1096,782,0xd3d5d7,0x191c20,0x145d97,Knob::blue},
    // Modulation and pitch
    {"songbirds",Sheet::b,1096,525,1499,782,0x87c4dd,0x10304c,0x14679d,Knob::black},
    {"saturn",Sheet::b,0,782,366,1049,0xa392d7,0x181627,0x653889,Knob::black},
    {"stone circle",Sheet::b,366,782,740,1049,0xd8d6cc,0xfff5e8,0xffce85,Knob::black},
    {"breaker",Sheet::b,740,782,1106,1049,0xcdcdc8,0xf2fbfc,0xf457a8,Knob::black},
    {"jellyfish",Sheet::b,1106,782,1499,1049,0x008481,0xf5fffc,0x84efdf,Knob::ivory},
    {"heartbeat",Sheet::c,0,0,384,282,0xdedbd1,0x15181b,0x0c887d,Knob::black},
    {"iceberg",Sheet::c,384,0,758,282,0x7d3d2a,0xfff2d4,0xe79e60,Knob::black},
    {"prism",Sheet::c,758,0,1135,282,0xa11317,0xfff1db,0xffa779,Knob::ivory},
    // Expansion A
    {"armillary",Sheet::c,1135,0,1480,282,0x126eb2,0xf6fcfe,0x92d3ff,Knob::chrome},
    {"pistons",Sheet::c,1480,0,1877,282,0x212127,0xf6f6f1,0x4baff9,Knob::black},
    {"tiger",Sheet::c,374,282,752,558,0x151416,0xf6ebe0,0xff7336,Knob::black},
    {"cthulhu",Sheet::cthulhu,0,0,887,1774,0xbcc1c5,0x16191b,0xc0dfcf,Knob::black},
    {"synthesizer",Sheet::c,752,282,1126,558,0x36383b,0xfcf9ee,0x63d9dc,Knob::blue},
    {"ferryman",Sheet::c,1126,282,1491,558,0x1b1919,0xfffff7,0xd79e57,Knob::chrome},
    // Expansion B
    {"seven swords",Sheet::c,1491,282,1877,558,0xdcdad1,0x192225,0x873329,Knob::ivory},
    {"masks",Sheet::c,0,559,374,838,0x161819,0xe6e6de,0xe14531,Knob::black},
    {"twin volcanoes",Sheet::c,374,559,740,838,0x242022,0xfff6e6,0xf57a51,Knob::black},
    {"bat",Sheet::c,740,559,1137,838,0x400780,0xfef5ff,0xc5aade,Knob::chrome},
    {"fire dragon",Sheet::c,1137,559,1518,838,0x242526,0xfff9e8,0xf6a773,Knob::black},
    {"longbow",Sheet::c,1518,559,1877,838,0xb62019,0xffe9db,0x28181c,Knob::black},
    {"gilded filament",Sheet::filament,0,0,256,192,0x1d1a1b,0xffedc6,0xf1b451,Knob::brass},
    {"submerged monolith",Sheet::monolith,0,0,320,152,0x213646,0xe2eff4,0x7fdac9,Knob::ivory}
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
