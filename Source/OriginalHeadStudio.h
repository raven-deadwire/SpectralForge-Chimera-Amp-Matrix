#pragma once
#include "CabHeadView.h"
#include <optional>
#include <tuple>

namespace spectralforge::originalHead {
inline bool supports(int model) noexcept {
    return model==firstOriginalAmpModel || model==niflheimrAmpModel;
}

inline juce::Colour accent(int model) {
    return juce::Colour(model==niflheimrAmpModel ? 0xff99dfff : 0xffffce82);
}

// Share only the visible part of the existing cabinet and the wordmark. This
// scene never loads a second head, a CAB simulation or a process-static image.
struct Artwork {
    static juce::Image load(const char* key,juce::Rectangle<int> crop,int width=0) {
        jassert(juce::MessageManager::getInstance()->isThisTheMessageThread());
        int size=0;
        const auto* data=ChimeraArtworkData::getNamedResource(key,size);
        if(!data || size<=0)return {};
        auto image=juce::ImageFileFormat::loadFrom(data,size_t(size)).getClippedImage(crop);
        if(!image.isValid())return {};
        if(!width)return image.createCopy();
        return image.rescaled(width,juce::roundToInt(float(image.getHeight())*width/image.getWidth()),
                              juce::Graphics::highResamplingQuality);
    }
    const juce::Image cabinet=load("cabguitar412_png",{0,0,1254,260});
    const juce::Image logo=load("chimerawordmark_png",{0,160,1983,490},480);

    void drawStage(juce::Graphics& g,juce::Rectangle<float> area,juce::Rectangle<float> head,int model) const {
        const juce::Graphics::ScopedSaveState saved(g);
        const auto dark=juce::Colour(0xff07080a);
        g.fillAll(dark);
        // Soft, vertical acoustic baffles. The warm/cool light sits behind
        // the hardware, so no tint or gradient obscures the faceplate.
        const float width=area.getWidth(),step=width/17.f;
        for(int i=0;i<17;++i) {
            const float x=float(i)*step;
            juce::ColourGradient slat(dark,x,0.f,dark,x+step,0.f,false);
            slat.addColour(.27,juce::Colour(0xff26282c));
            slat.addColour(.67,juce::Colour(0xff121316));
            slat.addColour(.85,dark);
            g.setGradientFill(slat);
            g.fillRect(x,0.f,step,area.getHeight());
        }
        g.setGradientFill({accent(model).withAlpha(.13f),width*.06f,0.f,
                           accent(model).withAlpha(0.f),width*.35f,area.getHeight()*.4f,true});
        g.fillRect(area);
        g.setGradientFill({dark.withAlpha(0.f),0.f,0.f,dark.withAlpha(.86f),0.f,head.getBottom(),false});
        g.fillRect(area);
        // The feet land on the top plane, just behind the rolled tolex edge.
        const float scale=head.getWidth()*1.19f/1254.f;
        if(cabinet.isValid()) {
            g.setOpacity(.86f);
            g.drawImageTransformed(cabinet,juce::AffineTransform::scale(scale).translated(
                head.getCentreX()-cabinet.getWidth()*scale*.5f,head.getBottom()-88.f*scale));
        }
        // Feather the contact shadow into the cabinet at both ends.
        for(int i=0;i<12;++i) {
            const float inset=(38.f-3.f*i)*scale;
            g.setColour(juce::Colours::black.withAlpha(.13f));
            g.fillRoundedRectangle(head.getX()+inset,head.getBottom()-22.f*scale,
                                   head.getWidth()-2.f*inset,(28.f+i)*scale,15.f*scale);
        }
    }
};

// This is an illustration of the input plug, never an extra control. Jack
// centres are measured on the same source images as the channel windows.
inline void drawLead(juce::Graphics& g,juce::Rectangle<float> head,int model) {
    const juce::Graphics::ScopedSaveState saved(g);
    const auto transform=cabHead::geometry(head,model).sourceToView;
    const float jackX=model==niflheimrAmpModel?154.f:157.f;
    g.addTransform(juce::AffineTransform::translation(jackX,635.f).followedBy(transform));
    juce::Path lead;
    lead.startNewSubPath(-25.f,54.f);
    lead.cubicTo(-80.f,157.f,-33.f,255.f,-132.f,520.f);
    for(const auto& [thickness,offset,colour]:std::array<std::tuple<float,float,juce::uint32>,5>{{
        {26.f,6.f,0x66000000},{20.f,0.f,0xff030407},{16.f,-1.f,0xff131416},
        {8.f,-4.f,0xff303136},{3.f,-5.f,0xff585961}}}) {
        g.setColour(juce::Colour(colour));
        g.strokePath(lead,juce::PathStrokeType(thickness),juce::AffineTransform::translation(offset,0.f));
    }
    g.addTransform(juce::AffineTransform::rotation(.424f));
    juce::ColourGradient barrel(juce::Colour(0xff111214),-17.f,0.f,juce::Colour(0xff040406),17.f,0.f,false);
    barrel.addColour(.18,juce::Colour(0xff626268));
    barrel.addColour(.32,juce::Colour(0xffc9c4ba));
    barrel.addColour(.47,juce::Colour(0xff4d4f50));
    barrel.addColour(.72,juce::Colour(0xff101014));
    g.setGradientFill(barrel);
    g.fillRoundedRectangle(-16.f,-9.f,32.f,60.f,8.f);
    g.fillRoundedRectangle(-12.f,46.f,24.f,22.f,4.f);
    g.setColour(juce::Colours::black.withAlpha(.64f));
    for(int y=9;y<=45;y+=4)g.drawHorizontalLine(y,-16.f,16.f);
    g.setColour(juce::Colour(0xffcac4b9));
    g.drawHorizontalLine(5,-15.f,15.f);
    g.drawHorizontalLine(47,-14.f,14.f);
}

// The same buttons, keyboard focus and callbacks serve both presentations.
class Button final : public juce::TextButton {
    juce::Colour highlight;
public:
    using juce::TextButton::TextButton;
    void setHighlight(juce::Colour next) {
        if(highlight!=next){highlight=next;repaint();}
    }
    void paintButton(juce::Graphics& g,bool over,bool down) override {
        if(highlight.isTransparent()){juce::TextButton::paintButton(g,over,down);return;}
        auto bounds=getLocalBounds();
        if(over || down){g.setColour(highlight.withAlpha(down?.19f:.09f));g.fillRect(bounds);}
        const bool selected=getToggleState();
        g.setColour(selected || over ? highlight : juce::Colour(0xffeee9de));
        g.setFont(juce::FontOptions(14.f,juce::Font::bold));
        g.drawFittedText(getButtonText().toUpperCase(),bounds.reduced(2,0),juce::Justification::centred,1);
        if(selected)g.fillRect(bounds.reduced(getWidth()/6,0).removeFromBottom(3));
        if(hasKeyboardFocus(true)){g.setColour(highlight);g.drawRect(bounds.reduced(2),1);}
    }
};

// Global I/O levels, not per-rig gain controls. Redraw only the small meter
// that changed and never drive the APVTS from an editor timer.
class Meter final : public juce::Component {
    static constexpr int segments=30;
    int lit{};
    bool clipping{};
    const bool input;
    juce::Colour highlight;
public:
    explicit Meter(bool isInput):input(isInput) {
        setComponentID(input?"ampHeadInputMeter":"ampHeadOutputMeter");
        setName(input?"Global input level":"Global output level");
        setInterceptsMouseClicks(false,false);
        setOpaque(true);
    }
    void update(float peak,juce::Colour colour) {
        const float db=juce::Decibels::gainToDecibels(peak,-60.f);
        const int bars=juce::jlimit(0,segments,int(std::ceil((juce::jmin(0.f,db)+60.f)*.5f)));
        if(lit==bars && clipping==(peak>=1.f) && highlight==colour)return;
        lit=bars;clipping=peak>=1.f;highlight=colour;repaint();
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff0c0d0f));
        auto row=getLocalBounds();
        g.setColour(juce::Colour(0xffede7d9));g.setFont(juce::FontOptions(13.f,juce::Font::bold));
        g.drawText(input?"INPUT":"OUTPUT",input?row.removeFromLeft(54):row.removeFromRight(64),
                   input?juce::Justification::centredLeft:juce::Justification::centredRight);
        const int width=row.getWidth()/segments;
        const int left=input?row.getX():row.getRight()-segments*width;
        for(int i=0;i<segments;++i) {
            const auto lamp=clipping && i==segments-1 ? juce::Colour(0xffff6247)
                          : i>=segments-6 ? highlight : juce::Colour(0xffeee7d7);
            g.setColour(i<lit?lamp:juce::Colour(0xff393939));
            g.fillRect(left+i*width,row.getCentreY()-5,width-1,11);
        }
    }
};
}
