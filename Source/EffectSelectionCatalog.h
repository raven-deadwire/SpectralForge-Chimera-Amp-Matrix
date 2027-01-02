#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "ModelCatalog.h"
#include "PedalBoardCatalog.h"

namespace spectralforge {
// Product names are presentation data. Hardware references and stable DSP /
// automation identifiers remain in their original catalogs and saved state.
enum class PedalMenuKind { empty, compressor, boost, overdrive, distortion, fuzz,
                           envelope, wah, equalizer, modulation, pitch, preamp };
struct PedalMenuEntry { const char* name; PedalMenuKind kind; };
inline constexpr std::array<PedalMenuEntry,pedalModelCount> pedalMenuEntries{{
    {"Empty / +",PedalMenuKind::empty},
    {"Green Howl",PedalMenuKind::overdrive},
    {"Aurum",PedalMenuKind::overdrive},
    {"Rodent",PedalMenuKind::distortion},
    {"NoAmp DI",PedalMenuKind::overdrive},
    {"Onyx B3",PedalMenuKind::overdrive},
    {"Clockwork 87",PedalMenuKind::compressor},
    {"Red Squeeze",PedalMenuKind::compressor},
    {"Optical",PedalMenuKind::compressor},
    {"Falcon 76",PedalMenuKind::compressor},
    {"Variable Mu",PedalMenuKind::compressor},
    {"Q Tide",PedalMenuKind::envelope},
    {"Mu III",PedalMenuKind::envelope},
    {"Mu III Down",PedalMenuKind::envelope},
    {"Deep 82",PedalMenuKind::envelope},
    {"Dynamic Wah",PedalMenuKind::wah},
    {"Blackwing Pi",PedalMenuKind::fuzz},
    {"Full Circle",PedalMenuKind::fuzz},
    {"Bent II",PedalMenuKind::fuzz},
    {"Mammoth Wool",PedalMenuKind::fuzz},
    {"Fuzz Foundry",PedalMenuKind::fuzz},
    {"Clean Lift",PedalMenuKind::boost},
    {"Rangecrown",PedalMenuKind::boost},
    {"Micro 133",PedalMenuKind::boost},
    {"Echo Pre",PedalMenuKind::boost},
    {"Linear Power",PedalMenuKind::boost},
    {"Solar Drive",PedalMenuKind::overdrive},
    {"Obsession",PedalMenuKind::overdrive},
    {"Cross 104",PedalMenuKind::distortion},
    {"Angry Blue",PedalMenuKind::overdrive},
    {"Manual Wah",PedalMenuKind::wah},
    {"Graphic EQ",PedalMenuKind::equalizer},
    {"Azure Chorus",PedalMenuKind::modulation},
    {"Spatial Chorus",PedalMenuKind::modulation},
    {"Stone Phase",PedalMenuKind::modulation},
    {"Tidal Flange",PedalMenuKind::modulation},
    {"Drift Vibrato",PedalMenuKind::modulation},
    {"Pulse Tremolo",PedalMenuKind::modulation},
    {"Mono Octaver",PedalMenuKind::pitch},
    {"Spectral Octaver",PedalMenuKind::pitch},
    {"Para EQ",PedalMenuKind::equalizer},
    {"Multi Comp",PedalMenuKind::compressor},
    {"XXXIII",PedalMenuKind::boost},
    {"Power Wah",PedalMenuKind::wah},
    {"Bass Synth",PedalMenuKind::pitch},
    {"Dreadful Peril",PedalMenuKind::distortion},
    {"7th One",PedalMenuKind::equalizer},
    {"Q 535",PedalMenuKind::wah},
    {"Octave Fuzz",PedalMenuKind::fuzz},
    {"Violet Rage",PedalMenuKind::distortion},
    {"Fire Drake",PedalMenuKind::distortion},
    {"Red Arc",PedalMenuKind::pitch},
    {"Gilded DI",PedalMenuKind::preamp},
    {"Deepstone",PedalMenuKind::preamp}
}};
struct PedalMenuGroup { PedalMenuKind kind; const char* label; };
inline constexpr std::array<PedalMenuGroup,11> pedalMenuGroups{{
    {PedalMenuKind::compressor,"Compressor"}, {PedalMenuKind::boost,"Boost"},
    {PedalMenuKind::overdrive,"Overdrive"}, {PedalMenuKind::distortion,"Distortion"},
    {PedalMenuKind::fuzz,"Fuzz"}, {PedalMenuKind::envelope,"Envelope Filter"},
    {PedalMenuKind::wah,"Wah"}, {PedalMenuKind::equalizer,"Equalizer"},
    {PedalMenuKind::modulation,"Modulation"}, {PedalMenuKind::pitch,"Pitch / Octave"},
    {PedalMenuKind::preamp,"Preamp / DI"}
}};
inline const char* pedalMenuName(int model) {
    return pedalMenuEntries[(size_t)juce::jlimit(0,pedalModelCount-1,model)].name;
}
// Public captions describe the sound; source references stay in Preparation.
// Keep these short enough for a pedal card and its detail panel.
inline const char* pedalDescription(int model) {
    constexpr std::array<const char*,pedalModelCount> descriptions{{
        "", "Mid-forward soft clipping", "Clean blend / open drive", "Hard clipping / low-pass tone",
        "Bass drive / clean blend", "Clean lows / upper-band drive",
        "Linked RMS compression", "Fast sustain compression", "Soft-knee optical response",
        "Fast FET / parallel blend", "Progressive compression",
        "Upward low-pass sweep", "Band-pass envelope", "Downward low-pass sweep",
        "Bass sweep / dry-low blend", "Pick-responsive wah", "Dense sustained fuzz",
        "Volume-sensitive fuzz", "Sharp vintage fuzz", "Bass-forward gated fuzz",
        "Gated asymmetric fuzz", "Clean bass / treble lift", "Low-cut / upper-mid lift", "Full-band level lift",
        "Warm lift / softened highs", "Broadband transistor boost", "Asymmetric soft clipping", "Dynamic drive / peak voicing",
        "Hard-clipped drive", "Two drives / six routings",
        "Manual wah sweep", "Ten-band graphic equalizer", "Single-voice chorus", "Opposing stereo chorus",
        "Four-stage phase sweep", "Short-delay flange", "Pitch vibrato / wet blend", "Stereo amplitude modulation",
        "Single-note octave divider", "Spectral octave layering",
        "Three-band parametric EQ / clean boost",
        "Bass compressor / multiband / tube",
        "Single-knob tight mid boost",
        "Treadle wah / clean boost",
        "Tracking bass synth / sub / filter",
        "High-gain distortion / adaptive gate",
        "Seven-band graphic EQ / level",
        "Six-range wah / Q / boost",
        "Octave fuzz / sub / octave up",
        "Amp-style distortion / aggression",
        "High-gain distortion / open-tight",
        "Pitch shift / harmony / detune",
        "Tube DI / boost EQ / jack level",
        "Bass preamp / low-mid density"
    }};
    return descriptions[(size_t)juce::jlimit(0,pedalModelCount-1,model)];
}
inline const char* effectFamilyMenuName(int family,int model) {
    constexpr std::array<int,11> firstPedal{1,0,0,6,11,16,21,0,0,0,32};
    if(family<0 || family>=int(modelFamilies.size()))return "";
    const auto& f=modelFamilies[(size_t)family];
    if(effectFamilyExtended(family) && model>=f.count)return modelInfo(family,model).name;
    model=juce::jlimit(0,f.count-1,model);
    if(firstPedal[(size_t)family]>0)return pedalMenuName(firstPedal[(size_t)family]+model);
    // Rack algorithms have independent aliases; never concatenate reference
    // names into the selector, including when a native panel is selected.
    constexpr std::array<const char*,3> delay{"Vector 229","Orbit 201","Memory Trail"};
    constexpr std::array<const char*,3> reverb{"Steel 140","Hall 224","Spring Tank"};
    constexpr std::array<const char*,3> compressor{"Console VCA","FET Limiter","Optical Level"};
    constexpr std::array<const char*,3> preamp{"Iron Colour","Pure DI","Blue Channel"};
    constexpr std::array<const char*,3> equalizer{"Console Four","Inductor EQ","Passive Tube"};
    switch(family) {
        case 1:return delay[(size_t)model];case 2:return reverb[(size_t)model];
        case 7:return compressor[(size_t)model];case 8:return preamp[(size_t)model];
        case 9:return equalizer[(size_t)model];default:return f.models[(size_t)model].name;
    }
}
inline juce::StringArray effectFamilyMenuNames(int family) {
    juce::StringArray names;
    if(family>=0 && family<int(modelFamilies.size()))
        for(int model=0;model<effectSelectableCount(family);++model)names.add(effectFamilyMenuName(family,model));
    return names;
}
}

class StableEffectComboBox : public juce::ComboBox {
    int lastSyncedId{};bool synced{};
public:
    void acceptSelection() {lastSyncedId=getSelectedId();synced=true;}
    void resetSyncExplicit(int id) {setSelectedId(id,juce::dontSendNotification);acceptSelection();}
    void syncSelectedId(int id) {
        if(synced && getSelectedId()!=lastSyncedId)return;
        resetSyncExplicit(id);
    }
};

class PedalSelector final : public StableEffectComboBox {
public:
    PedalSelector() {
        for(int model=0;model<spectralforge::pedalModelCount;++model)
            addItem(spectralforge::pedalMenuName(model),model+1);
    }
    juce::PopupMenu browsingMenu() const {
        using namespace spectralforge;
        juce::PopupMenu menu;menu.addItem(1,pedalMenuName(0),true,getSelectedId()==1);
        menu.addSeparator();
        for(const auto& category:pedalMenuGroups) {
            juce::PopupMenu group;
            for(int model=1;model<pedalModelCount;++model)
                if(pedalMenuEntries[(size_t)model].kind==category.kind)
                    group.addItem(model+1,pedalMenuName(model),pedalModel(model).implemented,getSelectedId()==model+1);
            menu.addSubMenu(category.label,group);
        }
        return menu;
    }
    bool selectMenuResult(int id) {
        if(id<1 || id>spectralforge::pedalModelCount || !spectralforge::pedalModel(id-1).implemented)return false;
        setSelectedId(id,juce::sendNotificationSync);return true;
    }
    void showPopup() override {
        if(!isEnabled())return;
        const juce::Component::SafePointer<PedalSelector> safe(this);
        browsingMenu().showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),[safe](int id) {
            if(!safe)return;
            safe->hidePopup();
            if(safe && id>0)safe->selectMenuResult(id);
        });
    }
};
