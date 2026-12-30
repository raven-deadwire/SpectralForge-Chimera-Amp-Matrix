#pragma once
#include <juce_graphics/juce_graphics.h>
#include <array>

namespace spectralforge::postLettering {
using Box=juce::Rectangle<float>;
using Colour=juce::Colour;
using Text=juce::String;

// The face print is independent of type used for values, menus and legends.
// Keep each mark in its measured print area even if the OS serif changes.
enum class Cut { roman, book, italic, caps, light, mono, round, square, display };

inline juce::Path engraved(const Text& word,Cut cut,float tracking) {
    // A single-line alphabet on a 10 x 14 grid. Alternate rounded terminals
    // and flat punches let the same punches serve metal and lit displays.
    juce::Path skeleton;
    float x=0;
    for(auto c:word.toUpperCase()) {
        const auto start=[&](float a,float b){skeleton.startNewSubPath(x+a,b);};
        const auto line=[&](float a,float b){skeleton.lineTo(x+a,b);};
        const auto bend=[&](float a,float b,float u,float v){skeleton.quadraticTo(x+a,b,x+u,v);};
        float width=10;
        switch(c) {
            case 'A':start(0,14);line(4,0);line(6,0);line(10,14);start(2,9);line(8,9);break;
            case 'B':start(0,7);line(6,7);bend(10,7,10,10.5f);bend(10,14,6,14);line(0,14);line(0,0);line(6,0);bend(9,0,9,3.5f);bend(9,7,6,7);break;
            case 'C':start(10,0);line(4,0);bend(0,0,0,4);line(0,10);bend(0,14,4,14);line(10,14);break;
            case 'D':start(0,0);line(5,0);bend(10,0,10,5);line(10,9);bend(10,14,5,14);line(0,14);skeleton.closeSubPath();break;
            case 'E':start(10,0);line(0,0);line(0,14);line(10,14);start(0,7);line(8,7);break;
            case 'F':start(10,0);line(0,0);line(0,14);start(0,7);line(8,7);break;
            case 'G':start(10,0);line(4,0);bend(0,0,0,4);line(0,10);bend(0,14,4,14);line(10,14);line(10,7);line(6,7);break;
            case 'H':start(0,0);line(0,14);start(0,7);line(10,7);start(10,0);line(10,14);break;
            case 'I':start(0,0);line(0,14);width=0;break;
            case 'J':start(0,14);line(5,14);bend(9,14,9,10);line(9,0);break;
            case 'K':start(0,0);line(0,14);start(10,0);line(0,8);start(4,5);line(10,14);break;
            case 'L':start(0,0);line(0,14);line(9,14);width=9;break;
            case 'M':start(0,14);line(0,0);line(6,9);line(12,0);line(12,14);width=12;break;
            case 'N':start(0,14);line(0,0);line(10,14);line(10,0);break;
            case 'O':case '0':skeleton.addRoundedRectangle(x,0,10,14,4);break;
            case 'P':case 'R':start(0,14);line(0,0);line(6,0);bend(10,0,10,4);bend(10,8,6,8);line(0,8);
                if(c=='R'){start(5,8);line(10,14);}break;
            case 'Q':skeleton.addRoundedRectangle(x,0,10,14,4);start(6,9);line(11,15);break;
            case 'S':start(10,0);line(4,0);bend(0,0,0,3.5f);bend(0,7,4,7);line(6,7);bend(10,7,10,10.5f);bend(10,14,6,14);line(0,14);break;
            case 'T':start(0,0);line(10,0);start(5,0);line(5,14);break;
            case 'U':start(0,0);line(0,10);bend(0,14,4,14);line(6,14);bend(10,14,10,10);line(10,0);break;
            case 'V':start(0,0);line(5,14);line(10,0);break;
            case 'W':start(0,0);line(2,14);line(6,6);line(10,14);line(12,0);width=12;break;
            case 'X':start(0,0);line(10,14);start(0,14);line(10,0);break;
            case 'Y':start(0,0);line(5,8);line(10,0);start(5,8);line(5,14);break;
            case 'Z':start(0,0);line(10,0);line(0,14);line(10,14);break;
            case '1':start(0,3);line(4,0);line(4,14);width=4;break;
            case '2':start(0,0);line(7,0);line(10,2);line(10,5);line(7,7);line(3,7);line(0,9);line(0,14);line(10,14);break;
            case '4':start(0,0);line(0,8);line(10,8);start(9,0);line(9,14);break;
            case '9':start(0,14);line(7,14);line(10,11);line(10,0);line(0,0);line(0,7);line(10,7);break;
            default:width=4;break;
        }
        x+=width+4.7f+14.f*tracking;
    }
    juce::Path shape;
    using Stroke=juce::PathStrokeType;
    const auto tool=cut==Cut::round ? Stroke(2.3f,Stroke::curved,Stroke::rounded)
                   :cut==Cut::display ? Stroke(1.85f,Stroke::beveled,Stroke::butt)
                                     : Stroke(3.25f,Stroke::mitered,Stroke::square);
    tool.createStrokedPath(shape,skeleton);
    return shape;
}

inline juce::Path letters(const Text& name,Cut cut,float tracking) {
    if((cut==Cut::round || cut==Cut::square || cut==Cut::display) &&
       name.toUpperCase().containsOnly("ABCDEFGHIJKLMNOPQRSTUVWXYZ 01249"))
        return engraved(name,cut,tracking);
    using Font=juce::Font;
    const bool serif=cut==Cut::roman || cut==Cut::book || cut==Cut::italic;
    const auto& family=serif?Font::getDefaultSerifFontName()
                      :cut==Cut::mono?Font::getDefaultMonospacedFontName():Font::getDefaultSansSerifFontName();
    const int flags=cut==Cut::italic?Font::bold|Font::italic
                   :cut==Cut::book || cut==Cut::light?Font::plain:Font::bold;
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText(Font(juce::FontOptions(family,80.f,flags).withKerningFactor(tracking)),name,0,0);
    juce::Path path;glyphs.createPath(path);
    return path;
}

inline Box inset(Box b,float width,float height) {
    return b.withSizeKeepingCentre(b.getWidth()*width,b.getHeight()*height);
}

// Select ink and cutting tool independently for a catalogue name and its suffix.
// The two parts always come from the same public name as the model menu.
struct Stamp {
    juce::Graphics& g;
    Box area;
    Text name;
    Colour ink;
    Text first() const {return name.upToFirstOccurrenceOf(" ",false,false);}
    Text last() const {return name.fromFirstOccurrenceOf(" ",false,false);}
    void word(Box b,const Text& label,Cut cut,Colour colour,float tracking=0,float slant=0) const {
        if(b.isEmpty() || label.isEmpty())return;
        // Hold only the outlines, shared by preview and detail. Quantise the
        // design constants for exact cache keys independent of physical size.
        struct Block {Text text;Cut face{};int spacing{},lean{};juce::Path path;};
        static thread_local std::array<Block,127> blocks;
        const int spacing=juce::roundToInt(1000*tracking),lean=juce::roundToInt(1000*slant);
        const auto slot=(static_cast<juce::uint32>(label.hashCode())+17u*static_cast<juce::uint32>(cut))%blocks.size();
        auto& block=blocks[slot];
        if(block.text!=label || block.face!=cut || block.spacing!=spacing || block.lean!=lean) {
            block={label,cut,spacing,lean,letters(label,cut,tracking)};
            if(lean!=0)block.path.applyTransform(juce::AffineTransform::shear(-slant,0));
        }
        const auto& path=block.path;
        if(!path.isEmpty()){g.setColour(colour);g.fillPath(path,path.getTransformToScaleToFit(b,false));}
    }
    void full(Cut cut,float width,float height,float tracking=0,float slant=0,bool caps=true) const {
        word(inset(area,width,height),caps?name.toUpperCase():name,cut,ink,tracking,slant);
    }
    void pair(Cut left,Cut right,float divide,Colour accent,float slant=0) const {
        auto b=inset(area,.96f,.74f);
        const auto a=b.removeFromLeft(b.getWidth()*divide);
        word(a.withTrimmedRight(3),first().toUpperCase(),left,ink,.04f,slant);
        word(inset(b.withTrimmedLeft(3),1,.86f),last().toUpperCase(),right,accent,.07f,slant);
    }
    void tail(Colour accent) const {
        const auto b=inset(area,.90f,.90f);
        const float x=b.getX(),y=b.getBottom(),w=b.getWidth(),h=b.getHeight();
        juce::Path stroke;
        stroke.startNewSubPath(x,y);
        stroke.quadraticTo(x+w*.35f,y-h*.20f,x+w,y-h*.10f);
        stroke.quadraticTo(x+w*.18f,y-h*.06f,x,y+h*.03f);
        stroke.closeSubPath();g.setColour(accent);g.fillPath(stroke);
    }
    void flourish(Colour accent) const {
        word(inset(area,.9f,.73f).translated(0,-area.getHeight()*.08f),name,Cut::italic,ink,-.02f,.14f);
        tail(accent);
    }
    void badge(float divide,Colour ground,Cut base,Cut badgeCut) const {
        auto b=area.reduced(2,1);
        const auto a=b.removeFromLeft(b.getWidth()*divide).withTrimmedRight(6);
        word(inset(a,1,.66f),first().toUpperCase(),base,ink,.08f);
        g.setColour(ground);g.fillRoundedRectangle(b,2);
        word(inset(b,.78f,.61f),last().toUpperCase(),badgeCut,
             Colour(ground.getBrightness()>.65f?0xff17171c:0xfffff8eb),.04f);
    }
    void rails(Colour accent,float width,bool diamond=false) const {
        const float y=area.getCentreY(),run=(1.f-width)*.5f*area.getWidth()-5;
        const float left=area.getX(),right=area.getRight();
        g.setColour(accent);
        for(bool start:{true,false}){
            const float x=start?left:right,dir=start?1.f:-1.f;
            g.drawLine(x,y,x+dir*run,y,1.3f);
            if(diamond){
                juce::Path p;p.addPolygon({x+dir*run,y},4,3.3f);g.fillPath(p);
            }
        }
    }
};
} // namespace spectralforge::postLettering
