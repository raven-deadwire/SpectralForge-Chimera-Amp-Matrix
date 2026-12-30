#pragma once
#include "PedalGeometry.h"

namespace spectralforge::pedalStudio::modPanels {
using G=juce::Graphics;
using Rect=juce::Rectangle<float>;
using C=juce::Colour;

// Individual cap and track sizes follow each projected bay, including
// fractional-width bays when the adjacent column carries an expression pedal.
inline void slider(G& g,Rect r,float value,bool active,int model) {
    if(r.getWidth()<4.f || r.getHeight()<11.f)return;
    const G::ScopedSaveState save(g);
    const bool compact=model==46;
    const float w=juce::jmin(11.5f,r.getWidth()-2.f),h=compact?11.f:8.5f;
    const float travel=juce::jmax(0.f,r.getHeight()-h-5.f);
    const float x=r.getCentreX(),y=r.getCentreY()+(.5f-juce::jlimit(0.f,1.f,value))*travel;
    const int steps=compact?3:4;
    g.setColour(C(compact?0xffefedde:0xff252933));
    for(int i=-steps;i<=steps;++i) {
        const float v=r.getCentreY()+i*travel/(2.f*steps);
        const float half=r.getWidth()*(i==0?.5f:.34f);
        g.drawLine(x-half,v,x+half,v,i==0?1.3f:.8f);
    }
    const auto track=r.withSizeKeepingCentre(w*.38f,travel+5);
    g.setColour(C(0x65fffbec));g.drawRoundedRectangle(track.translated(0,.45f),1.1f,.85f);
    g.setColour(C(0xff090910));g.fillRoundedRectangle(track,1.1f);
    const Rect cap(x-w*.5f,y-h*.5f,w,h);
    g.setColour(C(0x9c060513));g.fillRoundedRectangle(cap.translated(.5f,1.6f),2.f);
    juce::ColourGradient grad(C(compact?0xfffffef5:0xff595969),x,cap.getY(),
                              C(compact?0xffb5aa97:0xff0a0b14),x,cap.getBottom(),false);
    grad.addColour(.52,C(compact?0xffeeeada:0xff1b1c22));
    g.setGradientFill(grad);g.fillRoundedRectangle(cap,compact?3.f:1.4f);
    g.setColour(C(compact?0xff6d6259:0xff0b1322));g.drawRoundedRectangle(cap,compact?3.f:1.4f,.7f);
    if(!compact) {
        g.setColour(C(0xff1657ff));g.fillRoundedRectangle(cap.withSizeKeepingCentre(w*.87f,3.4f),.8f);
        g.setColour(C(0xffbceeff));g.fillRect(cap.withSizeKeepingCentre(w*.73f,1.4f));
    } else {
        g.setColour(C(0xff988c7c));g.drawLine(x-w*.33f,y,x+w*.33f,y,.9f);
    }
    if(active){g.setColour(C(0xffffb33c));g.drawRoundedRectangle(cap.expanded(.25f),2.f,1.35f);}
}

inline void legend(G& g,const char* text,Rect r,C pigment,float size=7.f) {
    g.setFont(juce::FontOptions(size,juce::Font::bold));g.setColour(pigment);
    g.drawFittedText(text,r.toNearestInt(),juce::Justification::centred,1,.6f);
}

inline void hinged(G& g,int model,const Layout& l,Rect face) {
    const auto white=C(0xfffbf9ef);
    const bool brown=model==38;
    const auto ink=print(model);
    const float axis=model==46?87.f:81.f;
    const auto tray=face.reduced(5.f).withBottom(axis-2.f);
    g.setColour(C(0xabf8f7f3));g.drawRoundedRectangle(tray.translated(0,1),3.f,2.2f);
    g.setColour(C(0xff141416));g.drawRoundedRectangle(tray,3.f,1.f);
    g.setGradientFill({C(brown?0xff814332:0xff33333a),100,tray.getY(),
                       C(brown?0xff5c261a:0xff111217),100,axis,false});
    g.fillRoundedRectangle(tray,3.f);
    if(model!=46)legend(g,"CHECK",{85,11,30,8},white,6.7f);
    if(model==33) {
        // Index stripe below the three continuous parameters.
        for(int i=0;i<3;++i) {
            const auto p=l.controls[size_t(i)].area.toFloat();
            g.setColour(white.withAlpha(.51f));g.drawRect(p.reduced(3.f,1.f),.75f);
            g.setColour(C(0xffe23341));g.fillRect(p.getCentreX()-4,72.f,8.f,2.f);
        }
    }
    const auto lid=face.reduced(2.5f).withTop(axis+2);
    g.setColour(C(0xff302f31));g.fillRect(face.getX(),axis,face.getWidth(),1.9f);
    g.setColour(C(0x96fffdea));g.drawRoundedRectangle(lid,2.3f,1.5f);
    g.setGradientFill({C(0x46fffee9),lid.getX(),axis,C(0x39110b09),lid.getRight(),lid.getBottom(),false});
    g.fillRoundedRectangle(lid,2.3f);
    for(bool left:{true,false}) {
        const float x=left?face.getX()+1.f:face.getRight()-4.f;
        g.setGradientFill({white,x,axis,C(0xff382c29),x+3.f,axis,false});g.fillRoundedRectangle(x,axis+6,3.f,16.f,1.f);
        const float tx=left?41.f:132.f;
        const float ty=axis+(model==46?16.f:17.f);
        g.setColour(ink);g.drawLine(tx,ty,tx+7,ty,1.45f);
        for(float d:{-3.f,3.f})g.drawLine(tx,ty,tx+3.5f,ty+d,1.45f);
        legend(g,left?"OUT":"IN",{tx+8,ty-5,18,10},ink,8.f);
    }
    g.setColour(C(0x99131318));g.drawRoundedRectangle(l.foot.toFloat().expanded(.5f),4.f,1.3f);
    g.setColour(C(0xff1a191b));g.fillRoundedRectangle(92,223,16,7,1.5f);
    g.setColour(C(0xff504f55));for(int i=94;i<107;i+=2)g.fillRect(i,224,1,5);
}

inline void paint(G& g,int model,const Layout& l,Rect top) {
    const G::ScopedSaveState saved(g);
    const auto ink=print(model),spot=enamel(design(model).accent);
    const auto ivory=C(0xfff7f3e9),black=C(0xff111115);
    const auto name=l.name.toFloat();
    switch(model) {
        case 31: {
            g.setColour(ink);g.drawRect(9.f,57.f,182.f,70.f,.92f);
            for(float x:{26.f,174.f})g.drawLine(x,57.f,x,127.f,.82f);
            const auto box=name.expanded(1.f);
            g.drawRoundedRectangle(box,2.f,1.55f);
            legend(g,"TEN BAND EQ",{16,166,62,10},ink,8.f);
            break;
        }
        case 32:case 33:case 38:case 46:hinged(g,model,l,top);break;
        case 34: {
            auto inset=top.reduced(8.f,13.f);
            g.setColour(black);g.fillRoundedRectangle(inset,4.f);
            g.setColour(C(0xffc34713));g.fillRoundedRectangle(inset.withTop(135.f).reduced(2.f),2.f);
            legend(g,"STATUS",{56,69,32,9},ivory);
            break;
        }
        case 35: {
            const auto inset=top.reduced(11.f,8.f);
            g.setColour(black);g.fillRoundedRectangle(inset,13.f);
            g.setColour(C(0xffb31769));g.drawRoundedRectangle(inset.reduced(3),11.f,1.7f);
            legend(g,"STEREO",{42,93,45,11},spot,9.f);
            break;
        }
        case 36:
            // Silkscreened tide lines wind down the teal face.
            for(int i=0;i<14;++i) {
                const float x=49.f+7.4f*i;
                juce::Path line;line.startNewSubPath(x,18);
                line.cubicTo(x+23,53,x-29,69,x+3,92);
                line.quadraticTo(x+13,111,x-8,125);
                g.setColour(spot.withAlpha(i%3==0?.69f:.36f));g.strokePath(line,juce::PathStrokeType(i%3==0?2.6f:1.f));
            }
            legend(g,"VIBRATO",{51,105,40,10},ink,8.f);break;
        case 37: {
            const auto field=top.reduced(5);
            juce::Path sweep;sweep.addQuadrilateral(field.getX(),157,field.getRight(),141,
                                                   field.getRight(),field.getBottom(),field.getX(),field.getBottom());
            g.setColour(black);g.fillPath(sweep);
            g.setColour(spot);g.drawLine(field.getX(),155,field.getRight(),139,2.f);
            legend(g,"STEREO TREMOLO",{55,199,90,10},ivory,8.f);break;
        }
        case 39:
            g.setColour(ivory);g.drawRoundedRectangle(top.reduced(6),4.f,1.55f);
            for(float x:{51.f,149.f})for(float y=75;y<126;y+=4.f){
                g.setColour(ink.withAlpha(.45f));g.fillRect(x,y,1.5f,1.5f);
            }
            break;
        case 40:
            for(float x:{80.f,120.f}) {
                g.setColour(ink.withAlpha(.6f));g.drawLine(x,16,x,122,.8f);
            }
            legend(g,"BYPASS",{118,216,42,11},ink,8.f);
            for(int i=0;i<3;++i) {
                const float x=60.f+40*i;
                for(float side:{-1.f,1.f}) {
                    const float a=x+side*12.f;
                    juce::Path bell;bell.startNewSubPath(a-4,24);
                    bell.quadraticTo(a,side<0?18.f:12.f,a+4,24);
                    g.setColour(ink);g.strokePath(bell,juce::PathStrokeType(.85f));
                }
            }
            break;
        case 41: {
            // Split blue bands fold in towards the switch, leaving the
            // piston print and the black paint visible between the banks.
            for(int i=0;i<4;++i) {
                const float x=45.f+3.2f*i, y=float(l.foot.getY()-8)+11.f*i, width=7.8f-1.15f*i;
                juce::Path band;
                band.startNewSubPath(x,y);band.lineTo(72.f,y+4.f);
                band.lineTo(87.f,y+12.f);band.lineTo(85.f,y+12.f+width);
                band.lineTo(70.f,y+4.f+width);band.lineTo(x,y+width);
                band.closeSubPath();
                g.setColour(C(0xff128ce7).interpolatedWith(C(0xff1460c6),float(i)/3.f));
                g.fillPath(band);
                g.fillPath(band,juce::AffineTransform(-1,0,200,0,1,0));
            }
            break;
        }
        case 44:
            // Small waveform key indicates the synthesis family.
            for(int i=0;i<3;++i) {
                const float x=105.f+17.f*i;
                juce::Path p;p.startNewSubPath(x,21);
                if(i==0)p.lineTo(x+5,15);
                if(i==1){p.lineTo(x+10,15);}
                if(i==2){p.lineTo(x,15);p.lineTo(x+10,15);}
                p.lineTo(x+10,21);
                g.setColour(i==0?C(0xffffaa4e):spot);g.strokePath(p,juce::PathStrokeType(1.3f));
            }
            legend(g,"VOICE",{49,14,30,10},ink);
            g.setColour(ink);g.drawRoundedRectangle(l.art.toFloat().reduced(2.f),4.f,1.2f);
            break;
        case 45: {
            // Lobed borders around the paired frequency controls.
            for(int j=0;j<3;++j) {
                const float cx=60.f+j*40.f;
                for(float side:{-1.f,1.f}) {
                    const float x=cx+side*17.f;
                    juce::Path branch;branch.startNewSubPath(x-side*5,10);
                    for(float y:{10.f,56.f}) {
                        branch.cubicTo(x+side*7,y+7,x-side*5,y+17,x,y+22);
                        branch.cubicTo(x+side*6,y+33,x-side*7,y+28,x-side*5,y+45);
                    }
                    g.setColour(ink.withAlpha(.48f));g.strokePath(branch,juce::PathStrokeType(1.f));
                }
            }
            legend(g,"BYPASS",{117,217,42,11},ink,8.f);break;
        }
        case 48: {
            const auto field=top.reduced(6);
            g.setColour(C(0xffbe432d));g.drawRoundedRectangle(field,3.f,2.5f);
            for(int i=0;i<8;++i) {
                const float y=100.f+i*10.f;
                g.setColour(C(0x99b33a23));g.drawLine(10,y,186,y-45,3.5f+i%3);
            }
            legend(g,"ON",{20,179,32,10},ink,8.f);break;
        }
        case 49:
            g.setColour(C(0xffd1b9e4));g.drawRoundedRectangle(top.reduced(9.f,7.f),5.f,1.55f);
            g.setColour(C(0xff292731));g.fillRect(name.expanded(1.f));
            g.setColour(C(0xffc7bec8));g.drawRect(name.expanded(1.f),1.f);
            break;
        case 50:
            g.setColour(ink);g.drawLine(60,174,140,174,.7f);
            legend(g,"OPEN",{85,62,30,10},ivory,6.5f);
            break;
        default:break;
    }
}
} // namespace spectralforge::pedalStudio::modPanels
