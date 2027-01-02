#pragma once
#include "PedalDesigns.h"
#include <juce_graphics/juce_graphics.h>

namespace spectralforge::pedalStudio::diArt {
// Two original transparent cuts for the Studio print and the compact
// selector. Draw from paths so the small accents survive at high UI scale.
inline juce::Image engraving(int model) {
    const auto& d=design(model);
    juce::Image image(juce::Image::ARGB,d.right-d.left,d.bottom-d.top,true,juce::SoftwareImageType{});
    juce::Graphics g(image);
    const auto ink=print(model),spot=enamel(d.accent);
    const auto shape=[&](const char* data,juce::Colour colour) {
        juce::Path p;p.restoreFromString(data);
        g.setColour(colour);g.fillPath(p);
    };
    if(model==52) {
        // A glowing twin filament surrounded by a fan of gilded rays.
        g.addTransform(juce::AffineTransform::scale(2.f));
        g.setColour(spot);
        for(int ray=-5;ray<=5;++ray) {
            const auto angle=float(ray)*.26f;
            g.drawLine({juce::Point<float>(64,77).getPointOnCircumference(44.f,angle),
                        juce::Point<float>(64,77).getPointOnCircumference(ray%2?55.f:62.f,angle)},3.f);
        }
        shape("m 39 77 c 34 55 32 29 60 24 l 64 18 68 24 c 96 29 94 55 89 77 z "
              "m 44 73 l 84 73 c 89 50 88 28 64 28 c 40 28 39 50 44 73 z",ink);
        shape("m 42 81 l 86 81 82 86 46 86 z m 48 89 l 80 89 75 94 53 94 z "
              "m 5 73 l 31 73 35 78 18 78 z m 123 73 l 97 73 93 78 110 78 z",ink);
        shape("m 51 69 l 47 48 58 54 64 37 70 54 81 48 77 69 72 69 74 57 68 61 64 49 "
              "60 61 54 57 56 69 z m 61 65 l 64 60 67 65 64 71 z",spot);
    } else {
        // The facets of a dark monolith and its underwater reflections.
        g.addTransform(juce::AffineTransform::scale(2.f));
        shape("m 4 50 l 27 21 37 32 31 43 27 34 14 50 z "
              "m 26 50 l 61 4 52 50 z m 67 5 l 83 50 58 50 z "
              "m 77 19 l 104 50 89 50 z m 97 30 l 112 14 151 50 141 50 112 24 102 35 z",ink);
        shape("m 72 2 l 91 2 98 6 86 6 101 11 77 11 z "
              "m 106 50 l 116 35 136 50 z m 2 54 l 158 54 132 58 58 58 z "
              "m 44 62 l 112 62 102 66 69 66 z m 61 70 l 92 70 78 75 z",spot);
        g.setColour(spot);g.fillEllipse(112,1,13,13);
    }
    return image;
}

// Distinct brushed shells for the legacy artwork bank. The board uses
// the controls, casting and transparent prints at their real coordinates.
inline juce::Image shell(int model) {
    const auto base=enamel(design(model).enamel);
    const auto edge=enamel(design(model).accent);
    const int h=model==52?324:278;
    juce::Image image(juce::Image::ARGB,400,h,true,juce::SoftwareImageType{});
    juce::Graphics g(image);
    const auto chassis=image.getBounds().toFloat().reduced(3.f);
    g.setGradientFill({base.brighter(.32f),0,0,base.darker(.5f),116,float(h),false});
    g.fillRoundedRectangle(chassis,model==52?11.f:5.f);
    g.setColour(edge.withAlpha(.66f));g.drawRoundedRectangle(chassis.reduced(7.f),7.f,1.8f);
    g.setColour(edge.withAlpha(.08f));
    for(int y=16;y<h-14;y+=4)g.drawHorizontalLine(y,14,386);
    g.setOpacity(1.f);
    g.drawImage(engraving(model),chassis.reduced(58.f),juce::RectanglePlacement::centred);
    return image;
}
} // namespace spectralforge::pedalStudio::diArt
