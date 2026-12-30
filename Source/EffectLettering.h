#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>
#include <iterator>

namespace spectralforge::effectLettering {
// An outline belongs to a name, not a preset index. Matching the displayed
// alias also lets a future rename fall back to readable type instead of
// showing obsolete artwork. A shared PRE / POST effect uses the same print.
struct Print { const char* name; const char* outline; };
inline constexpr Print prints[]{
#include "EffectLettering.inc"
};

inline const juce::Path* lookup(const juce::String& label) {
    // Build an outline only on first use on a drawing thread. No fonts, files
    // or native typeface handles are needed to re-open a project on another OS.
    static thread_local std::array<juce::Path, std::size(prints)> paths;
    for(size_t i=0;i<paths.size();++i) {
        if(label!=prints[i].name)continue;
        auto& path=paths[i];
        if(path.isEmpty())path.restoreFromString(prints[i].outline);
        return path.isEmpty()?nullptr:&path;
    }
    return nullptr;
}

inline bool draw(juce::Graphics& g,juce::Rectangle<float> box,const juce::String& label,juce::Colour ink) {
    if(box.isEmpty())return false;
    const auto* path=lookup(label);
    if(!path)return false;
    const auto bounds=path->getBounds();
    const float ratio=bounds.getWidth()/bounds.getHeight();
    // Keep swashes inside the selector. Limit horizontal distortion on the
    // widest rack plates and the narrowest compact treadles.
    const auto width=juce::jmin(box.getWidth(),box.getHeight()*ratio*1.34f);
    const auto height=juce::jmin(box.getHeight(),box.getWidth()/(ratio*.77f));
    const auto target=box.withSizeKeepingCentre(width,height);
    g.setColour(ink);
    g.fillPath(*path,path->getTransformToScaleToFit(target,false));
    return true;
}
}
