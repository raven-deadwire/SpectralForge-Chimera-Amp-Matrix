#pragma once
#include "PostMotionInstruments.h"
#include "PostMotionEngraving.h"
#include "PedalStudioHardware.h"
#include "PostFaceLettering.h"
#include "PostRackChassis.h"

namespace spectralforge::postMotion {
inline void nameplate(G& g,const Plan& p) {
    const auto area=p.title.toFloat();
    if(!g.clipRegionIntersects(p.title))return;
    if(p.family==2 && (p.model==1 || p.model==3)) {
        // Preserve both Hall nameplates as red instrument displays.
        static const auto segmented=postLettering::hallDisplay(true),raster=postLettering::hallDisplay(false);
        const auto& readout=p.model==1?segmented:raster;
        const auto b=area.reduced(13,9);
        g.setColour(C(0xff190e0e));g.fillRoundedRectangle(area,3);
        g.setColour(C(0x52fff2ce));g.drawRoundedRectangle(area,3,1);
        g.setColour(C(0x54ff351f));g.fillPath(readout,readout.getTransformToScaleToFit(b.expanded(1.5f),false));
        g.setColour(C(0xffff654e));g.fillPath(readout,readout.getTransformToScaleToFit(b,false));
        if(p.model==3) {
            g.setColour(C(0x96160d0c));
            for(float y=b.getY()+1;y<b.getBottom();y+=3)
                g.drawHorizontalLine(juce::roundToInt(y),b.getX(),b.getRight());
        }
        return;
    }
    const auto name=juce::String::fromUTF8(effectFamilyMenuName(p.family,p.model));
    postLettering::Stamp{g,area,name,C(p.ink)}.full();
}

inline void plate(G& g,const Plan& p) {
    const G::ScopedSaveState save(g);
    postHardware::chassis(g,p.body.toFloat(),C(p.finish));
    if (!g.reduceClipRegion(R(28,3,644,194)))return;
    const Engraving art{g,p};
    if(p.family==10)art.modulation();
    else if(p.family==1)art.delay();
    else art.reverb();
    nameplate(g,p);
}

struct PowerButton final : juce::Button {
    PowerButton():juce::Button("Bypass") {
        setTooltip("ON / OFF");setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
    void paintButton(G& g,bool hover,bool down) override {
        auto r=getLocalBounds().toFloat();
        g.setColour(C(0xff0b0b0c));g.fillRoundedRectangle(r,3);
        g.setColour(C(hover||hasKeyboardFocus(true)?0xffffce85:0xffa49d90));
        g.drawRoundedRectangle(r.reduced(.5f),3,1);
        auto cap=r.reduced(2.5f);
        if(down || getToggleState())cap.removeFromTop(2);
        const auto top=C(getToggleState()?0xffaa4d38:0xff525358);
        g.setGradientFill({top,cap.getTopLeft(),top.darker(.9f),cap.getBottomLeft(),false});
        g.fillRoundedRectangle(cap,2);
        g.setColour(C(0xfffff8e8));g.setFont(juce::FontOptions(13.f,juce::Font::bold));
        g.drawText(getToggleState()?"ON":"OFF",cap,juce::Justification::centred);
    }
};
} // namespace spectralforge::postMotion
