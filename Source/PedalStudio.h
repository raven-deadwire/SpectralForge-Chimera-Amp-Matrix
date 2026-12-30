#pragma once
#include "PedalStudioHardware.h"
#include "PedalDesigns.h"
#include <ChimeraArtworkData.h>
#include <optional>

namespace spectralforge::pedalStudio {
inline juce::Rectangle<int> shell(int position) noexcept {
    return {60+215*(position%5),64+288*(position/5),200,242};
}
inline juce::Rectangle<int> illustration(juce::Rectangle<int> face,int model) {
    const int top=pedalModel(juce::jmax(0,model)).controlCount>3?111:79;
    return {face.getX()+8,face.getY()+top,130,200-top};
}

// Decode only as the editor needs each sheet. Each face is printed once, in
// local coordinates, and shared by all positions and open editor windows.
struct Artwork {
    using Image=juce::Image;
    using Colour=juce::Colour;
    using Pixels=Image::BitmapData;
    Image deck=juce::ImageFileFormat::loadFrom(ChimeraArtworkData::preboard_png,ChimeraArtworkData::preboard_pngSize);
    Image metal=juce::ImageFileFormat::loadFrom(ChimeraArtworkData::prepedals_png,ChimeraArtworkData::prepedals_pngSize);
    Image a,b,c;
    struct Face {Image finish,stamp;};
    std::array<Face,pedalModelCount> cache;
    static Image& load(Image& target,const char* data,int bytes) {
        if(target.isNull())target=juce::ImageFileFormat::loadFrom(data,size_t(bytes));
        return target;
    }
    Image& sheet(Sheet index) {
        using namespace ChimeraArtworkData;
        switch(index) {
            case Sheet::a:return load(a,preprintA_png,preprintA_pngSize);
            case Sheet::b:return load(b,preprintB_png,preprintB_pngSize);
            case Sheet::c:return load(c,preprintC_png,preprintC_pngSize);
            case Sheet::fuzz:case Sheet::none:break;
        }
        return metal;
    }
    Image engraving(int model) {
        const auto& d=design(model);
        const auto& src=sheet(d.sheet);
        const int width=d.right-d.left,height=d.bottom-d.top;
        if(!src.getBounds().contains(juce::Rectangle<int>(d.left,d.top,width,height)))return {};
        Image out(Image::ARGB,width,height,true,juce::SoftwareImageType{});
        const Pixels input(src,Pixels::readOnly);
        Pixels dest(out,Pixels::writeOnly);
        const auto ink=print(model),spot=enamel(d.accent);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
            const auto rgb=input.getPixelColour(d.left+x,d.top+y);
            const int red=rgb.getRed(),green=rgb.getGreen();
            // Separate the two ink channels from paper. The original fuzz
            // prints are already on coloured stock, with two reversed plates.
            int amount=255-green,colour=juce::jmax(0,red-green);
            if(d.sheet==Sheet::fuzz) {
                if(model==17 || model==20) {
                    amount=juce::jmax(0,(red-(model==17?139:65))*2);
                    colour=model==20?juce::jmax(0,red-green-70)*3:0;
                } else {
                    amount=((model==16?155:model==18?112:135)-green)*3;
                    colour=model==16?juce::jmax(0,red-green-24)*3:0;
                }
            }
            if(amount<=12)continue;
            const auto pigment=ink.interpolatedWith(spot,juce::jmin(1.f,float(colour)/float(amount)));
            dest.setPixelColour(x,y,pigment.withAlpha(juce::uint8(juce::jmin(255,amount))));
        }
        return out;
    }
    Image casting(int model) const {
        // Sample just the unprinted metal above and below the first engraving.
        // Keep the original cast lip, light, pitting and exposed edge metal.
        if(metal.getWidth()<388 || metal.getHeight()<790)return {};
        Image out(Image::RGB,362,438,false,juce::SoftwareImageType{});
        const Pixels input(metal,Pixels::readOnly);
        Pixels dest(out,Pixels::writeOnly);
        const auto base=enamel(design(model).enamel);
        for(int y=0;y<438;++y)for(int x=0;x<362;++x) {
            const auto p=input.getPixelColour(26+x,y<252?22+y:604+y-252);
            const int light=(p.getRed()+2*p.getGreen()+p.getBlue())/4;
            const int bias=light-(y<252?186:180);
            const auto channel=[bias](int value){return juce::uint8(juce::jlimit(0,255,value+bias));};
            Colour powder(channel(base.getRed()),channel(base.getGreen()),channel(base.getBlue()));
            const int wear=juce::jmax(0,std::abs(bias)-28);
            if(wear>0)powder=powder.interpolatedWith(p,juce::jmin(1.f,float(wear)/43.f));
            dest.setPixelColour(x,y,powder);
        }
        return out;
    }
    const Face& face(int model) {
        auto& item=cache[size_t(model)];
        if(item.finish.isNull())item={casting(model),engraving(model)};
        return item;
    }
    static void trim(juce::Graphics& g,int model) {
        const auto& d=design(model);
        const auto ink=print(model);
        const Colour rubber(0xff181717);
        if(d.chassis==Chassis::pad || d.chassis==Chassis::slider || d.chassis==Chassis::treadle) {
            // Ribbed tread and inset switch. The switch itself is a live button.
            g.setColour(rubber);g.fillRoundedRectangle(139,128,53,71,5);
            g.setColour(Colour(0xff524d48));g.drawRoundedRectangle(140,129,51,69,4,1.f);
            for(int y=133;y<197;y+=4)g.drawHorizontalLine(y,143,188);
            if(d.chassis==Chassis::treadle) {
                g.setColour(ink.withAlpha(.8f));
                for(int x:{9,14,186,191})g.drawVerticalLine(x,117,196);
            }
        }
        if(d.chassis==Chassis::square) {
            g.setColour(ink.withAlpha(.88f));
            g.drawRoundedRectangle(8,7,184,219,5,1.4f);
            if(model==3)g.drawRoundedRectangle(11,10,178,71,3,1.6f);
        }
        if(d.chassis==Chassis::rack || d.chassis==Chassis::console || d.chassis==Chassis::split) {
            const auto accent=enamel(d.accent);
            g.setColour((d.chassis==Chassis::split?accent:ink).withAlpha(.7f));
            g.fillRect(11,201,178,2);
            for(int x:{12,188})for(int y:{12,222}) {
                g.setGradientFill(hardware::nickel(float(x-3),float(x+3)));
                g.fillEllipse(float(x-3),float(y-3),6.f,6.f);
                g.setColour(Colour(0xff1b1815));g.drawLine(float(x-2),float(y),float(x+2),float(y),1);
            }
        }
        if(d.chassis==Chassis::wedge || d.chassis==Chassis::round) {
            g.setColour(ink.withAlpha(.62f));g.drawHorizontalLine(201,12,188);
            if(d.chassis==Chassis::round)g.drawEllipse(14,79,119,119,2);
        }
        if(model==6) {
            for(int i=0;i<8;++i) {
                g.setColour(Colour(i<5?0xff258454:i<7?0xffd19221:0xffaf3526));
                g.fillRect(76+i*6,84,4,7);
            }
        }
        if(model==12 || model==13) {
            for(int i=0;i<3;++i) {
                g.setColour(Colour(i==0?0xff862e17:i==1?0xffda6814:0xfff5ba42));
                g.fillRect(73,76+(model==12?i:2-i)*5,54,5);
            }
        }
    }
    void draw(juce::Graphics& g,juce::Rectangle<int> rect,int model) {
        juce::Graphics::ScopedSaveState scope(g);
        g.setOrigin(rect.getPosition());
        const juce::Rectangle<float> r(0,0,200,242);
        if(model<=0) {
            g.setColour(Colour(0xb9121212));g.fillRoundedRectangle(r,13);
            g.setColour(Colour(0x986e665a));g.drawRoundedRectangle(r.reduced(1),13,1.4f);
            return;
        }
        const auto& item=face(model);
        for(int i=0;i<4;++i){
            g.setColour(juce::Colours::black.withAlpha(.23f));
            g.fillRoundedRectangle(r.translated(1.f,3.f).expanded(1.2f*float(i)),14.f);
        }
        juce::Path shape;shape.addRoundedRectangle(r,14.f);
        g.reduceClipRegion(shape);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(1.f);
        g.drawImage(item.finish,r,juce::RectanglePlacement::stretchToFit);
        trim(g,model);
        g.setOpacity(1.f);
        g.drawImage(item.stamp,illustration(r.toNearestInt(),model).toFloat(),juce::RectanglePlacement::centred);
    }
    void drawMixer(juce::Graphics& g,int x,int model) {
        const auto& item=face(model);
        juce::Graphics::ScopedSaveState scope(g);
        g.setOrigin(x,0);
        g.setOpacity(1.f);
        g.drawImage(item.finish,{0,46,220,352},juce::RectanglePlacement::stretchToFit);
        g.setColour(Colour(0xf4111214));g.fillRoundedRectangle(6,50,208,67,5);
        g.fillRoundedRectangle(6,315,208,75,5);
        g.setColour(enamel(design(model).enamel));g.fillRoundedRectangle(10,54,56,42,4);
        g.setOpacity(1.f);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.drawImage(item.stamp,{11,55,54,40},juce::RectanglePlacement::centred);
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
        const auto font=juce::Font(juce::FontOptions(20.f,juce::Font::bold)).withHorizontalScale(.77f);
        g.setFont(font);
        auto name=box.getText().toUpperCase();
        const int margin=juce::jmax(3,(width-juce::roundToInt(juce::GlyphArrangement::getStringWidth(font,name)))/2-6);
        g.drawFittedText(name,area.reduced(4,0),juce::Justification::centred,1,.64f);
        if(margin>5)for(int x:{0,width-margin})g.fillRect(x,height/2-1,margin,2);
    }
};
} // namespace spectralforge::pedalStudio
