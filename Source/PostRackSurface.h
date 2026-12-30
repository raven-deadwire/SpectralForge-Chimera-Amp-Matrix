#pragma once
#include "PostHardwareLook.h"
#include "PostRackChassis.h"
#include "PostFaceLettering.h"
#include "PostOutboardFaces.h"
#include "PostMotionFaces.h"
#include "HardwareArtwork.h"

namespace spectralforge::postHardware {
inline constexpr int previewWidth=220,controlsX=576;
inline juce::Rectangle<float> meter(float x,float y) {
    return art::compactRackMeterWindow(x+previewWidth-art::compactRackMeterX,y);
}
inline juce::Rectangle<int> syncBounds(int x,int y) {
    return art::compactRackSyncBounds(x+previewWidth-art::compactRackMeterX,y);
}
inline bool outboardFamily(int family){return family>=7 && family<=9;}

// One continuous rack strip behind the name, live meter and live controls.
// Both the six POST rows and the four assignable slots use this same face.
inline void rack(juce::Graphics& g,juce::Rectangle<float> r,int family,int model) {
    using C=juce::Colour;
    const bool native=outboardFamily(family);
    model=juce::jlimit(0,(native?postNativeModelsPerSection:effectSelectableCount(family))-1,model);
    const auto finishColour=native?outboard::layout(family-7,model).finish:C(postMotion::plan(family,model).finish);
    chassis(g,r,C(0xff1c2024).interpolatedWith(finishColour,.23f));
    const auto plate=r.withWidth(previewWidth).reduced(0,5).withTrimmedLeft(25).withTrimmedRight(9);
    g.setColour(C(0x42ffffff));g.fillRoundedRectangle(plate.expanded(1).translated(0,1),3);
    g.setColour(C(0xff0b0d0e));g.fillRoundedRectangle(plate.expanded(1),3);
    if(family==2 && (model==1 || model==3)) {
        g.setColour(C(0xff221112));g.fillRoundedRectangle(plate,2);
        const auto path=postLettering::hallDisplay(model==1);
        g.setColour(C(0xffff5741));g.fillPath(path,path.getTransformToScaleToFit(plate.reduced(12,14),true));
    } else {
        const auto label=juce::String::fromUTF8(native?postNativeModel(family-7,model).name:effectFamilyMenuName(family,model));
        g.setGradientFill({finishColour.brighter(.18f),plate.getTopLeft(),finishColour.darker(.22f),plate.getBottomLeft(),false});
        g.fillRoundedRectangle(plate,2);
        g.setColour(C(0x42ffffff));g.drawRoundedRectangle(plate.reduced(.6f),2,1);
        const auto ink=C(finishColour.getPerceivedBrightness()>.58f?0xff101217:0xfffff6e5);
        postLettering::Stamp{g,plate.reduced(7,4),label,ink}.full();
    }
    const float divider=r.getX()+previewWidth+75;
    g.setColour(C(0x79000000));g.fillRect(divider,r.getY()+7,1.f,r.getHeight()-14);
    g.setColour(C(0x33ffffff));g.fillRect(divider+1,r.getY()+7,1.f,r.getHeight()-14);
}
inline void layoutMotion(juce::Slider& control,juce::Label& label,int family,int model,int index,int x,int y) {
    const int cell=(1120-controlsX)/3;
    const int column=postMotion::compactPosition(family,juce::jmax(0,model),index);
    const int left=x+controlsX+cell*column+(cell-144)/2;
    label.setBounds(left,y+2,144,16);control.setBounds(left,y+17,144,45);
}
}
