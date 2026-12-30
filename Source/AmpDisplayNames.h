#pragma once
#include "AmpCatalog.h"
#include <array>
#include <cstddef>
#include <string_view>

namespace spectralforge {
// Presentation only. Never include this header from the NAM renderer or DSP.
// The serialized enum, hidden entries, roles and all DSP inputs stay in AmpCatalog.h.
struct AmpDisplayEntry { AmpModel model; const char* label; };
inline constexpr std::array<AmpDisplayEntry,ampModelCount> ampDisplayEntries{{
    {AmpModel::glass, "Glass"},
    {AmpModel::britEdge, "Albion 45"},
    {AmpModel::tight515, "VIVØ"},
    {AmpModel::wideRect, "Dual Kiln"},
    {AmpModel::liquidLead, "Marked IV"},
    {AmpModel::ironTube, "Vesper VR"},
    {AmpModel::solidPunch, "Rail 800"},
    {AmpModel::modernBass, "Obsidian 751"},
    {AmpModel::chime30, "Chime 30"},
    {AmpModel::orangeCrown, "Amber Crown"},
    {AmpModel::bassmanValve, "Vintage Valve"},
    {AmpModel::subwayClean, "Metro Clean"},
    {AmpModel::matchChime, "Prism Chime"},
    {AmpModel::silkODS, "Silk Lead"},
    {AmpModel::tastePunch, "Teuton 900"},
    {AmpModel::zutaCinder, "Cinder 120"},
    {AmpModel::ironCompact, "Iron Compact"},
    {AmpModel::fourChannel, "Fourfold"},
    {AmpModel::classicTube, "Vesper CL"},
    {AmpModel::sunMonolith, "Monolith"},
    {AmpModel::evilHarvest, "Night Harvest"},
    {AmpModel::hotLead, "Sable 100"},
    {AmpModel::blueStorm, "Blue Storm"},
    {AmpModel::specialEdition, "Foundry 670"},
    {AmpModel::nastrond, "Náströnd"},
    {AmpModel::niflheimr, "Niflheimr"},
    {AmpModel::crystal120, "Crystal 120"},
    {AmpModel::bluestack100, "Plexus 87"},
    {AmpModel::eightyfire, "Eightyfire"},
    {AmpModel::fortress103, "Fortress 103"},
    {AmpModel::northlight, "Northlight"},
    {AmpModel::twinstone, "Twinstone"},
    {AmpModel::sovereign20, "Sovereign 20"},
    {AmpModel::railspike, "Railspike"},
    {AmpModel::skybolt, "Skybolt"},
    {AmpModel::atelier100, "Atelier 100"},
    {AmpModel::weald50, "Weald 50"},
}};

constexpr bool validAmpDisplayEntries() noexcept {
    for (std::size_t i=0; i<ampDisplayEntries.size(); ++i) {
        const auto& entry=ampDisplayEntries[i];
        if (static_cast<std::size_t>(entry.model)!=i || !entry.label || !*entry.label)
            return false;
        for (std::size_t j=0; j<i; ++j)
            if (std::string_view(entry.label)==ampDisplayEntries[j].label)
                return false;
    }
    return true;
}
static_assert(validAmpDisplayEntries(), "Missing, duplicate or misplaced amp display name");
static_assert(legacyAmpModelCount==15 && legacyHiddenAmpIndex==16);

inline const char* ampDisplayName(int model) noexcept {
    const int index=juce::jlimit(0,ampModelCount-1,model); // Same bounds as ampInfo().
    return ampDisplayEntries[static_cast<std::size_t>(index)].label;
}

inline juce::StringArray ampDisplayChoices() {
    juce::StringArray result;
    for (const auto& entry:ampDisplayEntries)
        result.add(juce::String::fromUTF8(entry.label));
    return result;
}

inline juce::StringArray legacyAmpDisplayChoices() {
    juce::StringArray result;
    for (int i=0; i<legacyAmpModelCount; ++i)
        result.add(juce::String::fromUTF8(ampDisplayName(i)));
    return result;
}
} // namespace spectralforge
