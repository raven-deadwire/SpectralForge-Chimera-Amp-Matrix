#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PostOutboardFaces.h"

namespace spectralforge::outboard {
// Static casework is cached separately from the needle and editable widgets.
// All three layers use the same transform, also in a constrained viewport.
class Surface final : public juce::Component {
public:
    static constexpr int width=960,height=408;
    void select(int section,int model) {
        face=layout(section,model);
        plate=juce::Image(juce::Image::ARGB,width*2,340*2,true);
        juce::Graphics canvas(plate);
        canvas.addTransform(juce::AffineTransform::scale(2.f));
        outboard::paint(canvas,section,model,face);
        needle=-1;
        repaint();
    }
    juce::Rectangle<int> box(juce::Rectangle<int> r) const {
        return r.toFloat().transformedBy(transform()).toNearestIntEdges();
    }
    juce::Rectangle<int> control(int i,int n) const {
        if(i<n)return box(face.controls[size_t(i)]);
        return box({i==n?222:592,346,146,60});
    }
    void updateNeedle(float value) {
        if(face.vu.isEmpty() || juce::approximatelyEqual(value,needle))return;
        needle=value;repaint(box(face.vu).expanded(2));
    }
    void paint(juce::Graphics& g) override {
        if(!plate.isValid())return;
        g.fillAll(juce::Colour(0xff111315));
        g.addTransform(transform());
        const auto body=face.body.toFloat();
        for(int i=8;i>0;--i) {
            g.setColour(juce::Colour(0x16000000));
            g.fillRoundedRectangle(body.translated(1,4).expanded(float(i)),5);
        }
        // JUCE also applies the current brush opacity to image draws.
        g.setOpacity(1.f);
        g.drawImageTransformed(plate,juce::AffineTransform::scale(.5f));
        if(needle>=0)paintNeedle(g,face,needle);
        g.setGradientFill({juce::Colour(0xff2a2c2e),0,344,juce::Colour(0xff18191a),0,408,false});
        g.fillRoundedRectangle(0,344,width,64,3);
        g.setColour(juce::Colour(0xffa79b88));
        g.setFont(juce::FontOptions(12.f,juce::Font::bold));
        g.drawText("CHIMERA",398,360,164,17,juce::Justification::centred);
        g.setFont(juce::FontOptions(10.f));
        g.drawText("GAIN STAGING",398,377,164,14,juce::Justification::centred);
        for(int x:{16,756})for(int i=0;i<6;++i) {
            g.setColour(juce::Colour(0xff0d1011));g.fillRoundedRectangle(float(x),356.f+float(i)*7,188,3,1);
        }
    }
    Layout face;
private:
    juce::Image plate;
    float needle{-1};
    juce::AffineTransform transform() const {
        const auto scale=juce::jmin(1.f,float(getWidth())/float(width));
        return juce::AffineTransform::scale(scale).translated((float(getWidth())-scale*width)*.5f,0);
    }
};
}
