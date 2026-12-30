#pragma once
#include "PedalStudioHardware.h"
#include "PedalCastings.h"
#include <ChimeraArtworkData.h>
#include <optional>

namespace spectralforge::pedalStudio {
// Decode only as the editor needs each sheet. Each face is printed once, in
// local coordinates, and shared by all positions and open editor windows.
struct Artwork {
    using Image=juce::Image;
    using Colour=juce::Colour;
    using Pixels=Image::BitmapData;
    Image deck=juce::ImageFileFormat::loadFrom(ChimeraArtworkData::preboard_png,ChimeraArtworkData::preboard_pngSize);
    Image metal=juce::ImageFileFormat::loadFrom(ChimeraArtworkData::prepedals_png,ChimeraArtworkData::prepedals_pngSize);
    Image a,b,c,cthulhu;
    struct Face {Image plate,stamp,mixerFinish;};
    std::array<Face,pedalModelCount> cache;
    std::array<Face,pedalModelCount> compactCache;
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
            case Sheet::cthulhu:return load(cthulhu,precthulhu_png,precthulhu_pngSize);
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
        const auto ink=model==43?enamel(d.accent):print(model),spot=enamel(d.accent);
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
    // Register the existing serpent engraving to the round casing. Keep its
    // angular detail, but place the broad knotwork outside the controls. The
    // source centre and radius are relative to the trimmed 307 x 306 plate.
    static void printOuroboros(Image& surface,const Image& stamp,const Layout& spec) {
        if(stamp.isNull())return;
        const Pixels src(stamp,Pixels::readOnly);
        Pixels dest(surface,Pixels::readWrite);
        const float scale=float(surface.getWidth())/200.f;
        const auto centre=spec.body.toFloat().withTrimmedBottom(4.f).getCentre();
        const float rim=spec.body.getWidth()*.5f-9.f;
        for(int y=0;y<dest.height;++y)for(int x=0;x<dest.width;++x) {
            const float dx=(float(x)+.5f)/scale-centre.x,dy=(float(y)+.5f)/scale-centre.y;
            const float r=std::sqrt(dx*dx+dy*dy);
            if(r>rim+1.f || r<rim-34.f)continue;
            // The lower knot extends to radius 75 on the source plate.
            // Fit it inside the rim with clearance around the plunger.
            const float compression=2.2f+.62f*juce::jmax(0.f,dy/r);
            const float factor=(150.f+(r-rim)*compression)/r;
            const float u=154.f+dx*factor,v=155.f+dy*factor;
            const int i=int(u),j=int(v);
            if(i<0 || j<0 || i+1>=src.width || j+1>=src.height)continue;
            const auto lerp=[&](int row) {
                return src.getPixelColour(i,row).interpolatedWith(src.getPixelColour(i+1,row),u-float(i));
            };
            const auto ink=lerp(j).interpolatedWith(lerp(j+1),v-float(j));
            if(!ink.isTransparent())dest.setPixelColour(x,y,dest.getPixelColour(x,y).overlaidWith(ink));
        }
    }
    // The rubber surface moves independently of the chassis. Cache its ink
    // at print resolution once, shared by the full and compact controls.
    Image powerInk,manualInk,multiInk,arcInk;
    Image rockerPrint(int model) {
        auto& ink=model==30?manualInk:model==47?multiInk:model==51?arcInk:powerInk;
        if(ink.isNull()) {
            ink=engraving(model);
            if(model==51)ink=redArc::rubberPrint(ink);
            if(model==43) {
                ink=ink.rescaled(458,916,juce::Graphics::highResamplingQuality);
                cthulhu=Image{};
            }
        }
        return ink;
    }
    Face& face(int model,bool compact=false) {
        auto& item=(compact?compactCache:cache)[size_t(model)];
        if(item.plate.isNull()) {
            const auto spec=layout(model,compact);
            const int resolution=model==17?3:2;
            const auto size=canvas(model,compact);
            item.plate=Image(Image::ARGB,size.getWidth()*resolution,size.getHeight()*resolution,true,juce::SoftwareImageType{});
            const auto stamp=printedTread(model) && model!=51?rockerPrint(model):engraving(model);
            {
                juce::Graphics layer(item.plate);
                layer.addTransform(juce::AffineTransform::scale(float(resolution)));
                paintCasting(layer,model,spec,casting(model));
                layer.setOpacity(1.f);
                layer.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
                if(model!=17 && !printedTread(model))layer.drawImage(stamp,spec.art.toFloat(),juce::RectanglePlacement::centred);
            }
            if(model==17)printOuroboros(item.plate,stamp,spec);
            item.stamp=Image(Image::ARGB,108,80,true,juce::SoftwareImageType{});
            juce::Graphics thumb(item.stamp);
            thumb.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
            thumb.drawImage(stamp,item.stamp.getBounds().toFloat(),juce::RectanglePlacement::centred);
        }
        return item;
    }
    void draw(juce::Graphics& g,Bounds slot,int model) {
        juce::Graphics::ScopedSaveState scope(g);
        if(model<=0) {
            const auto r=slot.toFloat();
            g.setColour(Colour(0xb9121212));g.fillRoundedRectangle(r,13);
            g.setColour(Colour(0x986e665a));g.drawRoundedRectangle(r.reduced(1),13,1.4f);
            return;
        }
        g.reduceClipRegion(slot);
        g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
        g.setOpacity(1.f);
        const bool compact=compactRocker(slot,model);
        const auto target=project(slot,canvas(model,compact),model);
        g.drawImage(face(model,compact).plate,target.toFloat(),juce::RectanglePlacement::stretchToFit);
    }
    void drawMixer(juce::Graphics& g,int x,int model) {
        auto& item=face(model);
        juce::Graphics::ScopedSaveState scope(g);
        g.setOrigin(x,0);
        g.setOpacity(1.f);
        if(item.mixerFinish.isNull())item.mixerFinish=casting(model);
        g.drawImage(item.mixerFinish,{0,46,220,352},juce::RectanglePlacement::stretchToFit);
        g.setColour(Colour(0xf4111214));g.fillRoundedRectangle(6,50,208,67,5);
        g.fillRoundedRectangle(6,315,208,75,5);
        g.setColour(model==43?Colour(0xff131719):enamel(design(model).enamel));g.fillRoundedRectangle(10,54,56,42,4);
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
        const auto name=box.getText().toUpperCase();
        if(model==51) {
            redArc::title(g,area.toFloat(),name);
            return;
        }
        if(sideWah(model)) {
            auto lettering=juce::Font(juce::FontOptions(float(height)*(model==30?.91f:1.06f),juce::Font::bold));
            lettering.setExtraKerningFactor(model==30?.075f:.12f);
            g.setFont(lettering);g.drawFittedText(name,area.reduced(1,0),juce::Justification::centred,1,.55f);
            return;
        }
        if(model==43) {
            auto type=juce::Font(juce::FontOptions(float(height)*.93f,juce::Font::bold));
            type.setExtraKerningFactor(.115f);
            g.setFont(type);g.drawFittedText(name,area.reduced(2,0),juce::Justification::centred,1,.5f);
            return;
        }
        const auto font=juce::Font(juce::FontOptions(juce::jmin(19.f,float(height)*.88f),juce::Font::bold));
        const float pixels=juce::jmax(1.f,juce::GlyphArrangement::getStringWidth(font,name));
        const float scale=juce::jmin(.77f,juce::jmax(1.f,float(width)-8.f)/pixels);
        g.setFont(font.withHorizontalScale(scale));
        const int margin=juce::jmax(0,(width-juce::roundToInt(pixels*scale))/2-6);
        g.drawText(name,area,juce::Justification::centred,false);
        if(margin>5)for(int x:{0,width-margin})g.fillRect(x,height/2-1,margin,2);
    }
};
} // namespace spectralforge::pedalStudio
