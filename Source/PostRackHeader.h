#pragma once
#include "PostStripLayout.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace spectralforge::postHardware {
// Leave the end of the title line free for the read-only A/B route marker.
inline void layoutRackHeader(juce::Label& title,juce::ComboBox& model,juce::Label& scope,
                             juce::Button& power,juce::Button& expand,int x=0,int y=0) {
    title.setBounds(x+28,y+6,138,23);
    model.setBounds(x+28,y+34,182,30);
    scope.setBounds(x+28,y+67,182,22);
    power.setBounds(x+219,y+11,47,33);
    expand.setBounds(x+219,y+52,47,34);
}

inline void paintRackStatus(juce::Graphics& g,juce::Colour accent,juce::Colour led,int x=0,int y=0) {
    g.setColour(accent);
    g.fillRect(x+8,y+8,2,stripHeight-16);
    g.setColour(led);
    g.fillEllipse(float(x+16),float(y+stripHeight/2-3),6.f,6.f);
}
}
