#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PedalDesigns.h"
#include "EffectLettering.h"

namespace spectralforge::pedalStudio::lettering {
using F=juce::Rectangle<float>;
using C=juce::Colour;
using P=juce::Path;
inline void tiger(juce::Graphics& g,F r,C ink) {
    // Hand-cut brush lettering for 三參 (U+4E09, U+F96B). Drawing the
    // contours keeps this selector independent of installed CJK fonts.
    static const auto brush=[] {
        P p;
        p.restoreFromString(
            // Three sweeps. A split at the tip exposes the black enamel.
            "m 22 24 q 32 27 67 14 l 73 11 q 87 11 91 19 l 82 20 85 21 "
            "q 62 22 34 33 q 26 34 22 24 z "
            "m 25 52 q 39 51 59 42 q 68 38 76 46 l 73 48 "
            "q 52 51 36 60 q 30 62 25 52 z "
            "m 2 81 q 12 84 35 77 q 58 71 79 69 l 90 66 "
            "q 103 70 108 82 l 95 79 102 83 q 74 76 40 86 l 10 94 "
            "q 5 90 2 81 z m 31 91 q 52 81 78 82 q 57 83 31 91 z "
            // Three looped silk radicals at the crown of 參.
            "m 162 0 q 169 0 174 6 l 152 17 175 13 171 7 "
            "q 192 12 182 22 l 177 17 q 158 20 143 26 l 137 20 q 155 11 162 0 z "
            "m 132 23 l 140 27 123 39 141 34 138 30 q 153 32 148 44 "
            "l 142 39 116 48 110 42 q 126 31 132 23 z "
            "m 178 20 l 186 24 169 35 190 31 186 24 q 209 31 200 41 "
            "l 192 35 162 43 157 37 q 168 31 178 20 z "
            // The shoulders open out above three descending dry strokes.
            "m 154 36 q 163 38 163 43 q 140 67 104 74 "
            "q 139 57 154 36 z "
            "m 159 44 q 182 56 221 56 l 208 60 213 61 191 68 "
            "q 176 63 159 44 z "
            "m 156 54 l 165 59 q 153 71 130 74 q 148 65 156 54 z "
            "m 165 64 l 174 69 q 158 83 128 87 q 148 79 165 64 z "
            "m 176 74 q 184 75 187 81 q 165 99 117 104 l 133 99 125 100 "
            "q 159 91 176 74 z");
        return p;
    }();
    g.setColour(ink);
    g.fillPath(brush,brush.getTransformToScaleToFit(r,true));
}
} // namespace spectralforge::pedalStudio::lettering

namespace spectralforge::pedalStudio {
inline void wordmark(juce::Graphics& g,juce::Rectangle<float> area,int model,const juce::String& name,juce::Colour ink) {
    using namespace lettering;
    if(area.isEmpty() || name.isEmpty() || model<1 || model>=pedalModelCount)return;
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(area.getSmallestIntegerContainer());
    auto r=area.reduced(1.f,.8f);
    if(model==42){tiger(g,r,ink);return;}
    if(model==51){r=r.withTrimmedRight(r.getWidth()*.075f);ink=C(0xffffeacd);}
    if(effectLettering::draw(g,r,name,ink))return;
    g.setColour(ink);
    g.setFont(juce::FontOptions(r.getHeight(),juce::Font::bold));
    g.drawFittedText(name,r.toNearestInt(),juce::Justification::centred,1);
}
}
