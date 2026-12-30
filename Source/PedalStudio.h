#pragma once
#include "PedalStudioHardware.h"
#include <ChimeraArtworkData.h>
#include <optional>

namespace spectralforge::pedalStudio {
// Skin choice is tied to a model, never to its current position or signal lane.
// In particular, the five original fuzzes have fixed illustrated housings.
inline int skin(int model) noexcept {
    constexpr std::array<int,52> finish{
        0, 3,2,1,4,0, 0,1,3,4,2, 2,3,0,4,1, 0,1,2,3,4, 0,3,2,1,4,
        2,1,0,4,3, 0,3,4,1,2, 0,1,3,4,0, 3,2,1,4,2, 0,3,2,4,1,3
    };
    return juce::isPositiveAndBelow(model,int(finish.size()))?finish[size_t(model)]:0;
}
inline bool dark(int model) noexcept {const int n=skin(model);return n==1 || n==4;}
inline juce::Colour print(int model) {return juce::Colour(dark(model)?0xffffe6ba:0xff191514);}
inline juce::Rectangle<int> shell(int column) noexcept {return {60+column*215,140,200,434};}

struct Artwork {
    juce::Image deck=juce::ImageFileFormat::loadFrom(ChimeraArtworkData::preboard_png,ChimeraArtworkData::preboard_pngSize);
    juce::Image faces=juce::ImageFileFormat::loadFrom(ChimeraArtworkData::prepedals_png,ChimeraArtworkData::prepedals_pngSize);
    void draw(juce::Graphics& g,juce::Rectangle<int> rect,int model) const {
        const auto r=rect.toFloat();
        if(model<=0) {
            g.setColour(juce::Colour(0xc5121212));g.fillRoundedRectangle(r,18);
            g.setColour(juce::Colour(0x805c554b));g.drawRoundedRectangle(r.reduced(1),18,1.5f);
            return;
        }
        const int n=skin(model);
        constexpr int xs[]{26,414,794,1175,1558},widths[]{362,355,356,357,362};
        // Keep the illustrated metal separate from every host control. Retain
        // the bevel and lip when stretching the blank upper panel for six dials.
        constexpr int cuts[]{282,278,265,336,328};
        const auto split=cuts[n];
        juce::Graphics::ScopedSaveState scope(g);
        for(int i=0;i<4;++i){
            g.setColour(juce::Colours::black.withAlpha(.23f));
            g.fillRoundedRectangle(r.translated(1.5f,7.f).expanded(1.8f*float(i)),20.f);
        }
        // JUCE applies the last brush opacity to image draws as well.
        g.setOpacity(1.f);
        juce::Path shape;shape.addRoundedRectangle(r,19.f);
        g.reduceClipRegion(shape);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        auto slice=[&](int y1,int y2,int top,int bottom) {
            g.drawImage(faces,rect.getX(),rect.getY()+top,rect.getWidth(),bottom-top,
                        xs[n],y1,widths[n],y2-y1);
        };
        const int upper=pedalModel(model).controlCount<=2?150:185;
        slice(21,64,0,24);slice(64,split,24,upper);slice(split,600,upper,321);
        slice(600,790,321,rect.getHeight());
    }
};

// Only a pedal selector gets this finish. Its real popup, accessibility name,
// choice list, focus and keyboard navigation still belong to PedalSelector.
struct FaceLook final : juce::LookAndFeel_V4 {
    FaceLook(){
        setColour(juce::PopupMenu::backgroundColourId,juce::Colour(0xff131416));
        setColour(juce::PopupMenu::textColourId,juce::Colour(0xffede5d8));
        setColour(juce::PopupMenu::highlightedBackgroundColourId,juce::Colour(0xffdfbd86));
        setColour(juce::PopupMenu::highlightedTextColourId,juce::Colour(0xff111113));
    }
    void positionComboBoxText(juce::ComboBox&,juce::Label& l) override {l.setBounds(0,0,0,0);}
    void drawComboBox(juce::Graphics& g,int width,int height,bool down,int,int,int,int,juce::ComboBox& box) override {
        const int model=box.getSelectedId()-1;
        auto area=box.getLocalBounds();
        const bool hovered=down || box.isMouseOver(true) || box.hasKeyboardFocus(true);
        if(hovered){
            g.setColour(juce::Colour(0x26ffcf81));g.fillRoundedRectangle(area.toFloat(),5);
            g.setColour(juce::Colour(0xffd6994c));g.drawRoundedRectangle(area.toFloat().reduced(1),5,1.4f);
        }
        if(model<1){
            g.setColour(juce::Colour(hovered?0xffffd49a:0xffc1af95));
            g.setFont(juce::FontOptions(32.f));g.drawText("+",0,0,width,40,juce::Justification::centred);
            g.setFont(juce::FontOptions(13.f,juce::Font::bold));g.drawText("ADD PEDAL",0,40,width,20,juce::Justification::centred);
            return;
        }
        g.setColour(print(model));
        const auto font=juce::Font(juce::FontOptions(23.f,juce::Font::bold)).withHorizontalScale(.77f);
        g.setFont(font);
        auto name=box.getText().toUpperCase();
        const int margin=juce::jmax(3,(width-juce::roundToInt(juce::GlyphArrangement::getStringWidth(font,name)))/2-6);
        g.drawFittedText(name,area.reduced(4,0),juce::Justification::centred,1,.64f);
        if(margin>5)for(int x:{0,width-margin})g.fillRect(x,height/2-1,margin,2);
    }
};
} // namespace spectralforge::pedalStudio
