#pragma once
#include "PostHardwareLook.h"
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

// Only the silhouette, silkscreen and hardware are printed here. Readouts,
// parameter values and signal levels belong to the live controls beside it.
inline void miniature(juce::Graphics& g,juce::Rectangle<float> box,int section,int model) {
    const auto l=outboard::layout(section,model);
    const auto& spec=postNativeModel(section,model);
    juce::Graphics::ScopedSaveState saved(g);
    g.addTransform(juce::RectanglePlacement(juce::RectanglePlacement::centred).getTransformToFit(l.body.toFloat(),box));
    outboard::paint(g,section,model,l);
    for(int i=0;i<spec.controlCount;++i) {
        auto r=l.controls[size_t(i)].toFloat().withTrimmedTop(13);
        const auto& c=spec.controls[size_t(i)];
        if(c.kind==PostNativeControlKind::toggle || (c.kind==PostNativeControlKind::choice && r.getHeight()<48)) {
            g.setColour(juce::Colour(0xff191b1f));
            g.fillRoundedRectangle(r.reduced(8,4),3);
        } else {
            const float v=(c.initial-c.minimum)/juce::jmax(.001f,c.maximum-c.minimum);
            pedalStudio::dial(g,r,v,l.ink.getBrightness()>.55f,false,finish(l.styles[size_t(i)]));
        }
    }
}

inline juce::Image preview(int family,int model) {
    const juce::int64 key=0x5346505253540000LL+family*16+model;
    auto image=juce::ImageCache::getFromHashCode(key);
    if(image.isValid())return image;
    image=juce::Image(juce::Image::ARGB,previewWidth*2,128,true);
    juce::Graphics g(image);g.addTransform(juce::AffineTransform::scale(2.f));
    const juce::Rectangle<float> area(6,3,previewWidth-12,58);
    if(outboardFamily(family))miniature(g,area,family-7,model);
    else postMotion::thumbnail(g,area,family,model);
    juce::ImageCache::addImageToCache(image,key);
    return image;
}
inline void rack(juce::Graphics& g,juce::Rectangle<float> r,int family,int model) {
    model=juce::jmax(0,model);
    const juce::Colour finishColour=outboardFamily(family)?outboard::layout(family-7,model).finish:juce::Colour(postMotion::plan(family,model).finish);
    const auto base=juce::Colour(0xff1a1d1f).interpolatedWith(finishColour,.13f);
    g.setGradientFill({base.brighter(.08f),r.getTopLeft(),base.darker(.45f),r.getBottomLeft(),false});
    g.fillRoundedRectangle(r,4);
    g.setColour(juce::Colour(0x35e1d5bd));g.drawRoundedRectangle(r.reduced(.5f),4,1);
    auto bay=r.removeFromLeft(previewWidth);
    g.setColour(juce::Colour(0xff0e1011));g.fillRoundedRectangle(bay.reduced(2,1),3);
    g.setColour(juce::Colour(0xff2a2b2a));
    for(int i=0;i<12;++i)g.fillRect(bay.getX()+7,bay.getY()+9.f+4.f*float(i),bay.getWidth()-14,1.f);
    g.drawImage(preview(family,model),bay);
    g.setColour(finishColour.brighter(.28f));g.fillRect(r.getX()+74,r.getY()+6,1.5f,52.f);
}
inline void layoutMotion(juce::Slider& control,juce::Label& label,int family,int model,int index,int x,int y) {
    const int cell=(1130-controlsX)/3;
    const int column=postMotion::compactPosition(family,juce::jmax(0,model),index);
    const int left=x+controlsX+cell*column+(cell-144)/2;
    label.setBounds(left,y+2,144,16);control.setBounds(left,y+17,144,45);
}
}
