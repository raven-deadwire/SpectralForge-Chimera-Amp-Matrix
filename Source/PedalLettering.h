#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PedalDesigns.h"

namespace spectralforge::pedalStudio::lettering {
using F=juce::Rectangle<float>;
using C=juce::Colour;
using P=juce::Path;
using S=juce::String;
using J=juce::Font;

// The type block is the existing, clickable selector. All offsets below
// are in a local printing space and never move a hit region or a caption.
enum class Cut { roman, italic, book, slab, sprint, stencil, wave, arch, mono, deco, frost, electric };
struct Treatment { Cut cut;float spacing;float width;float rise; };
inline Treatment treatment(int model) {
    using T=Cut;
    switch(model) {
        case  1:return {T::sprint,-.035f,.99f,-.075f};
        case  2:return {T::roman,.045f,.97f,0};
        case  3:return {T::stencil,.085f,.91f,0};
        case  4:return {T::electric,-.02f,.96f,-.055f};
        case  5:return {T::deco,.08f,.89f,0};
        case  6:return {T::mono,.01f,.99f,0};
        case  7:return {T::sprint,0,.99f,-.07f};
        case  8:return {T::book,.025f,.82f,0};
        case  9:return {T::slab,.02f,.93f,0};
        case 10:return {T::italic,.01f,.96f,0};
        case 11:return {T::wave,.02f,.88f,-.015f};
        case 12:return {T::deco,.065f,.77f,0};
        case 13:return {T::frost,.02f,.97f,.06f};
        case 14:return {T::wave,.06f,.92f,.03f};
        case 15:return {T::electric,.005f,.97f,-.04f};
        case 16:return {T::arch,.015f,.97f,0};
        case 17:return {T::roman,.025f,.94f,0};
        case 18:return {T::slab,.05f,.87f,-.025f};
        case 19:return {T::arch,.015f,.99f,0};
        case 20:return {T::slab,0,1,0};
        case 21:return {T::italic,.02f,.95f,-.03f};
        case 22:return {T::roman,.015f,.98f,0};
        case 23:return {T::mono,.055f,.95f,0};
        case 24:return {T::book,.015f,.97f,0};
        case 25:return {T::sprint,.015f,.98f,-.02f};
        case 26:return {T::arch,.035f,.96f,0};
        case 27:return {T::book,.025f,.94f,0};
        case 28:return {T::stencil,.02f,.91f,-.03f};
        case 29:return {T::electric,.01f,.96f,-.1f};
        case 30:return {T::italic,.02f,.93f,0};
        case 31:return {T::mono,-.02f,.96f,0};
        case 32:return {T::italic,.012f,.98f,-.03f};
        case 33:return {T::deco,.035f,.96f,0};
        case 34:return {T::slab,.01f,.97f,0};
        case 35:return {T::wave,.015f,.97f,-.035f};
        case 36:return {T::wave,.01f,.95f,-.08f};
        case 37:return {T::sprint,.015f,.95f,0};
        case 38:return {T::frost,.03f,.95f,0};
        case 39:return {T::deco,.01f,.99f,0};
        case 40:return {T::roman,.07f,.89f,0};
        case 41:return {T::sprint,-.025f,.94f,-.04f};
        case 44:return {T::mono,.035f,.92f,0};
        case 45:return {T::arch,.005f,.99f,0};
        case 47:return {T::stencil,.09f,.86f,0};
        case 48:return {T::slab,.025f,.95f,-.055f};
        case 49:return {T::electric,-.025f,.99f,-.08f};
        case 50:return {T::arch,.05f,.96f,0};
        case 51:return {T::roman,.08f,.9f,0};
        default:return {T::roman,.02f,.96f,0};
    }
}
inline P textPath(const S& text,Cut cut,float spacing) {
    const bool serif=cut==Cut::roman || cut==Cut::italic || cut==Cut::book || cut==Cut::slab
                  || cut==Cut::arch || cut==Cut::wave;
    const auto family=serif?J::getDefaultSerifFontName():cut==Cut::mono?J::getDefaultMonospacedFontName():J::getDefaultSansSerifFontName();
    const int flags=J::bold | (cut==Cut::italic || cut==Cut::sprint || cut==Cut::wave ? J::italic:0);
    J font(juce::FontOptions(family,100.f,flags));
    font.setExtraKerningFactor(spacing);
    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText(font,text,0,0);
    P path;glyphs.createPath(path);
    return path;
}
inline void fit(P& path,F box) {
    if(!path.isEmpty())path.applyTransform(path.getTransformToScaleToFit(box,false));
}
inline P setType(const S& label,Treatment t) {
    const bool mixed=t.cut==Cut::italic || t.cut==Cut::wave || t.cut==Cut::book || t.cut==Cut::sprint;
    P outline=textPath(mixed?label:label.toUpperCase(),t.cut,t.spacing);
    if(outline.isEmpty())return {};
    if(t.cut==Cut::electric || t.cut==Cut::sprint)
        outline.applyTransform(juce::AffineTransform::shear(t.cut==Cut::electric?-.28f:-.11f,0));
    fit(outline,{0,0,500,100});
    if(t.cut==Cut::arch || t.cut==Cut::wave || t.cut==Cut::frost) {
        // Bend the actual contours, so counters stay open even at small sizes.
        const auto point=[&](float x,float y) {
            const float u=x/500.f;
            if(t.cut==Cut::arch)y+=24.f*(2*u-1)*(2*u-1)*(1.f-.003f*y);
            else if(t.cut==Cut::wave)y+=9.f*std::sin(juce::MathConstants<float>::twoPi*u);
            else y+=(1.f-std::abs(2*u-1))*y*.25f;
            return juce::Point<float>{x,y};
        };
        P curved;juce::PathFlatteningIterator it(outline,juce::AffineTransform(),.55f);
        while(it.next()) {
            if(it.subPathIndex==0)curved.startNewSubPath(point(it.x1,it.y1));
            curved.lineTo(point(it.x2,it.y2));
            if(it.closesSubPath)curved.closeSubPath();
        }
        outline=std::move(curved);
    }
    if(t.rise!=0.f)outline.applyTransform(juce::AffineTransform::shear(0,t.rise*.2f));
    return outline;
}
inline void tiger(juce::Graphics& g,F r,C ink) {
    // Hand-cut brush lettering for 三參 (U+4E09, U+F96B). Drawing the
    // contours keeps this selector independent of installed CJK fonts.
    static const auto brush=[] {
        P p;
        p.restoreFromString(
            // Three sweeps. A split at the tip exposes the black enamel.
            "m 22 24 q 32 27 67 14 l 73 11 q 87 11 91 19 l 82 20 85 21 "
            "q 62 22 34 33 q 26 34 22 24 z "
            "m 25 52 q 39 51 59 42 q 68 38 76 46 l 73 48 "
            "q 52 51 36 60 q 30 62 25 52 z "
            "m 2 81 q 12 84 35 77 q 58 71 79 69 l 90 66 "
            "q 103 70 108 82 l 95 79 102 83 q 74 76 40 86 l 10 94 "
            "q 5 90 2 81 z m 31 91 q 52 81 78 82 q 57 83 31 91 z "
            // Three looped silk radicals at the crown of 參.
            "m 162 0 q 169 0 174 6 l 152 17 175 13 171 7 "
            "q 192 12 182 22 l 177 17 q 158 20 143 26 l 137 20 q 155 11 162 0 z "
            "m 132 23 l 140 27 123 39 141 34 138 30 q 153 32 148 44 "
            "l 142 39 116 48 110 42 q 126 31 132 23 z "
            "m 178 20 l 186 24 169 35 190 31 186 24 q 209 31 200 41 "
            "l 192 35 162 43 157 37 q 168 31 178 20 z "
            // The shoulders open out above three descending dry strokes.
            "m 154 36 q 163 38 163 43 q 140 67 104 74 "
            "q 139 57 154 36 z "
            "m 159 44 q 182 56 221 56 l 208 60 213 61 191 68 "
            "q 176 63 159 44 z "
            "m 156 54 l 165 59 q 153 71 130 74 q 148 65 156 54 z "
            "m 165 64 l 174 69 q 158 83 128 87 q 148 79 165 64 z "
            "m 176 74 q 184 75 187 81 q 165 99 117 104 l 133 99 125 100 "
            "q 159 91 176 74 z");
        return p;
    }();
    g.setColour(ink);
    g.fillPath(brush,brush.getTransformToScaleToFit(r,true));
}
inline void seventh(juce::Graphics& g,F r,C ink) {
    g.addTransform(juce::AffineTransform::scale(r.getWidth()/128,r.getHeight()/30).translated(r.getX(),r.getY()));
    g.setColour(ink);
    P seven;
    seven.startNewSubPath(3,2);seven.lineTo(34,2);seven.lineTo(17,29);seven.lineTo(8,29);
    seven.lineTo(25,7);seven.lineTo(1,7);seven.closeSubPath();g.fillPath(seven);
    auto th=textPath("th",Cut::italic,0);fit(th,{33,3,17,12});g.fillPath(th);
    auto one=textPath("One",Cut::italic,-.03f);fit(one,{53,2,73,21});g.fillPath(one);
    P tail;tail.startNewSubPath(24,25);tail.quadraticTo(38,21,53,24);tail.quadraticTo(77,29,125,23);
    tail.quadraticTo(77,32,49,27);tail.quadraticTo(32,25,24,28);tail.closeSubPath();g.fillPath(tail);
}
} // namespace spectralforge::pedalStudio::lettering

namespace spectralforge::pedalStudio {
inline void wordmark(juce::Graphics& g,juce::Rectangle<float> area,int model,const juce::String& name,juce::Colour ink) {
    using namespace lettering;
    if(area.isEmpty() || name.isEmpty() || model<1 || model>=pedalModelCount)return;
    juce::Graphics::ScopedSaveState save(g);
    g.reduceClipRegion(area.getSmallestIntegerContainer());
    auto r=area.reduced(1.f,.8f);
    if(model==42){tiger(g,r,ink);return;}
    if(model==46){seventh(g,r,ink);return;}
    if(model==51){r=r.withTrimmedRight(r.getWidth()*.075f);ink=C(0xffffeacd);}
    const auto t=treatment(model);
    struct Mark {S name;P path;};
    // Never retain a font or a native typeface across editor lifetimes.
    static thread_local std::array<Mark,pedalModelCount> cache;
    auto& mark=cache[size_t(model)];
    if(mark.name!=name)mark={name,setType(name,t)};
    const bool under=t.cut==Cut::italic || t.cut==Cut::wave || t.cut==Cut::deco || t.cut==Cut::electric || t.cut==Cut::sprint;
    const float h=r.getHeight(),w=r.getWidth();
    auto block=r.withSizeKeepingCentre(w*t.width,h*(under?.72f:.81f)).translated(0,under?-h*.065f:0);
    const auto a=mark.path.getTransformToScaleToFit(block,false);
    const auto shadow=ink.getBrightness()>.58f ? C(0xff100d10) : C(0xffffebc2);
    g.setColour(shadow.withAlpha(.49f));
    g.fillPath(mark.path,a.translated(.55f,h*.048f));
    g.setColour(ink);
    if(t.cut==Cut::stencil || t.cut==Cut::electric || t.cut==Cut::frost) {
        const auto slit=block.getY()+block.getHeight()*(t.cut==Cut::electric?.66f:.46f);
        juce::Graphics::ScopedSaveState mask(g);
        g.excludeClipRegion(juce::Rectangle<int>(int(r.getX()),juce::roundToInt(slit),int(w)+2,juce::jmax(1,int(h*.055f))));
        g.fillPath(mark.path,a);
    } else g.fillPath(mark.path,a);
    if(under) {
        const float x=block.getX(),y=r.getBottom()-.06f*h,b=block.getWidth();
        P sweep;sweep.startNewSubPath(x,y);
        if(t.cut==Cut::wave || t.cut==Cut::italic) {
            sweep.cubicTo(x+b*.3f,y-h*.31f,x+b*.62f,y+h*.15f,x+b,y-h*.14f);
            sweep.cubicTo(x+b*.62f,y+h*.23f,x+b*.3f,y-h*.1f,x,y);
        } else if(t.cut==Cut::deco) {
            g.fillRect(x,y-1,b*.45f,1.f);g.fillRect(x+b*.55f,y-1,b*.45f,1.f);
            sweep.addStar({x+b*.5f,y-.6f},4,h*.055f,h*.13f);
        } else {
            sweep.lineTo(x+b*.04f,y-h*.085f);sweep.lineTo(x+b,y-h*.11f);
            sweep.lineTo(x+b*.65f,y-h*.035f);
        }
        sweep.closeSubPath();g.fillPath(sweep);
    }
    if(t.cut==Cut::roman || t.cut==Cut::slab) {
        const float length=w*(1-t.width)*.4f;
        for(float x:{r.getX()+length*.5f,r.getRight()-length*.5f})
            g.fillEllipse(x-1.f,r.getCentreY()-1,2.f,2.f);
    }
}
}
