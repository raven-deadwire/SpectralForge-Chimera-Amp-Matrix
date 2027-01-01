#pragma once
#include "PostMotionPlans.h"

namespace spectralforge::postMotion {
// Face artwork is engraved below the interactive controls. The common
// chassis owns the mounting ears; no decoration extends across their seams.
struct Engraving {
    G& g;
    const Plan& p;
    void panel(F b,U colour,float corner=3) const {
        g.setColour(C(colour));g.fillRoundedRectangle(b,corner);
    }
    void edge(F b,U colour,float corner=3,float weight=1) const {
        g.setColour(C(colour));g.drawRoundedRectangle(b,corner,weight);
    }
    void line(float x,float y,float u,float v,U colour,float weight=1) const {
        g.setColour(C(colour));g.drawLine(x,y,u,v,weight);
    }
    void print(F b,const char* text,U colour,float size=11.f) const {
        g.setColour(C(colour));g.setFont(juce::FontOptions(size,juce::Font::bold).withKerningFactor(.10f));
        g.drawText(text,b,juce::Justification::centred,false);
    }
    void ring(float x,float y,float radius,U colour,float weight=1) const {
        g.setColour(C(colour));g.drawEllipse(x-radius,y-radius,radius*2,radius*2,weight);
    }
    void louvres(F area,int rows) const {
        const float h=area.getHeight()/float(rows);
        for(int i=0;i<rows;++i) {
            F r(area.getX(),area.getY()+i*h,area.getWidth(),h*.68f);
            panel(r.translated(0,1),0x70ffe2b7,2);
            g.setGradientFill({C(0xff0c0c0a),r.getBottomLeft(),C(0xff45362a),r.getTopLeft(),false});
            g.fillRoundedRectangle(r,2);
        }
    }
    void walnut(F area) const {
        const G::ScopedSaveState scope(g);g.reduceClipRegion(area.toNearestInt());
        g.setGradientFill({C(0xff92603d),area.getTopLeft(),C(0xff432416),area.getBottomLeft(),false});
        g.fillRect(area);
        for(int i=0;i<76;++i) {
            const float y=area.getY()+i*2.8f;
            juce::Path grain;grain.startNewSubPath(area.getX(),y);
            grain.cubicTo(area.getCentreX()-24,y+8*std::sin(i*.35f),area.getCentreX()+11,y-5,area.getRight(),y+4);
            g.setColour(C(i%3?0x39271410:0x28ffc27a));g.strokePath(grain,juce::PathStrokeType(1.2f));
        }
    }
    void modulation() const {
        switch(p.model) {
            case 0: {
                panel({239,13,334,174},0xff1e2429,9);
                edge({244,18,324,164},0xff687078,6);
                line(479,43,479,156,0xff657782);
                for(int i=0;i<3;++i) {
                    juce::Path wave;
                    wave.startNewSubPath(80,47+i*6.f);
                    for(int j=0;j<5;++j) {
                        const auto x=80.f+j*25,y=47.f+i*6,a=j%2?11.f:-11.f;
                        wave.cubicTo(x+7,y+a,x+18,y+a,x+25,y);
                    }
                    g.setColour(C(0xff244462));g.strokePath(wave,juce::PathStrokeType(2));
                }
                print({583,86,76,25},"CHORUS",p.ink);break;
            }
            case 1:
                panel({39,11,213,178},0xff1a1e23);
                for(int i=0;i<4;++i) {
                    constexpr U colours[]{0xffbcc88d,0xffe7c85c,0xffd98b42,0xffd55a44};
                    panel({54.f+i*45,82,42,5},colours[i],.5f);
                }
                print({52,91,180,19},"DIMENSION   /   STEREO",ivory);
                line(269,41,582,41,0xffbcc2ba);line(269,169,582,169,0xff96938b);
                line(376,51,376,158,0x68dedcd1);line(475,51,475,158,0x68dedcd1);
                for(int i=0;i<5;++i)print({634,24.f+i*32,28,12},i==0?"0":i==1?"-15":i==2?"-30":i==3?"-45":"-60",ivory,10);
                break;
            case 2:
                for(int i=0;i<7;++i)ring(350,102,75+i*3.f,0xffdf673a,1.6f);
                panel({326,15,48,21},p.finish,6);
                for(int i=0;i<7;++i)line(44,25+i*8.f,115-i*5.f,25+i*8.f,i<4?0xfff79646:0xffd75030,4);
                print({453,61,172,16},"PHASE  SHIFTER",0xffffbc7d);
                break;
            case 3:
                panel({96,13,143,174},0xff242429,1);panel({455,13,124,174},0xff242429,1);
                for(int i=0;i<5;++i) {
                    const auto y=71.f+i*4;
                    line(239,y,455,y,0xffbf386c,1.9f);
                }
                panel({293,83,116,100},0xffd4d4cc);
                line(590,56,651,56,0xff232320,4);
                print({581,24,82,26},"FLANGE",p.ink);
                break;
            case 4:
                for(int j=0;j<8;++j) {
                    juce::Path path;
                    for(int i=0;i<=128;++i) {
                        const auto x=30.f+5*i,y=112.f+j*8+std::sin(i*.15f+j*.2f)*23;
                        if(i)path.lineTo(x,y);else path.startNewSubPath(x,y);
                    }
                    g.setColour(C(0x669dfaea));g.strokePath(path,juce::PathStrokeType(2));
                }
                ring(396,109,68,0xb4f9edc9,2);
                print({474,56,171,16},"ANALOG  VIBRATO",ivory);
                break;
            case 5: {
                juce::Path wedge;
                wedge.addTriangle(35,185,228,18,230,185);
                wedge.addTriangle(449,180,575,180,586,13);
                g.setColour(C(0x36cf4123));g.fillPath(wedge);
                for(int i=0;i<4;++i) {
                    const float x=592+i*15.f;
                    line(x,56,x+7,56,p.ink,3);line(x+7,56,x+7,80,p.ink,3);
                    line(x+7,80,x+15,80,p.ink,3);line(x+15,80,x+15,56,p.ink,3);
                }
                edge({237,9,211,178},0xff302c2b,2,2);
                break;
            }
            case 6:
                walnut({28,3,644,194});
                panel({47,22,185,52},0xff34271c,10);edge({47,22,185,52},0xffcaa16c,10,2);
                louvres({250,15,400,53},4);
                panel({235,73,426,115},0xff30241d,6);edge({235,73,426,115},0xffbe925e,6,1.6f);
                line(577,82,577,177,0xffb38e5a);
                break;
            case 7:
                for(int i=0;i<8;++i)ring(350,97,16+i*3.f,i%2?0xffd4ae6a:0xff73675d);
                for(int i=0;i<14;++i) {
                    const float angle=i*juce::MathConstants<float>::twoPi/14;
                    const juce::Point<float> centre(350,97);
                    g.setColour(C(0xffd5bd89));
                    g.drawLine(juce::Line<float>(centre.getPointOnCircumference(41,angle),centre.getPointOnCircumference(49,angle)),1.4f);
                }
                line(177,77,177,170,0xffe2c592);
                line(524,64,524,170,0xffe2c592);
                print({529,81,125,20},"OPTICAL",0xffe2c592,12);
                break;
            default:
                walnut({28,3,41,194});walnut({654,3,18,194});
                edge({75,13,245,171},0xffdfd7bf,9);
                edge({379,13,268,171},0xffdfd7bf,9);
                line(85,67,309,67,0xffdfd7bf);line(510,23,510,174,0xffdfd7bf);
                print({385,19,121,22},"CARRIER",ivory,12);
                print({518,21,113,20},"RING MOD",p.accent);
                break;
        }
    }
    void delay() const {
        switch(p.model) {
            case 0:
                panel({35,7,629,55},0xff14161c,1);
                panel({196,8,286,52},0xff09090b,2);
                print({487,18,164,25},"DYNAMIC   DELAY",0xffeeece4,13);
                line(36,65,664,65,0xffba4334,2);
                for(float x:{42,191,340})edge({x,69,133,118},0xff8b9193,4);
                edge({481,69,108,118},0xff8b9193,4);
                print({487,164,95,15},"CLOCK",0xffaeb3bb);
                break;
            case 1: {
                panel({38,53,624,136},0xff0b1615,3);
                panel({213,51,371,138},0xff196359,2);edge({213,51,371,138},0xff93b7a4,2);
                line(351,57,351,181,0xffaac6ab);
                panel({207,8,320,37},0xff0b100f,12);
                // Capstans and a continuous oxide-coloured tape path.
                for(float x:{233,501}) {
                    ring(x,26,13,0xffb8afa0,2);ring(x,26,5,0xff878580,2);
                    for(int j=0;j<3;++j) {
                        auto pt=juce::Point<float>(x,26).getPointOnCircumference(9,j*2.0944f);
                        g.setColour(C(0xffcec9b2));g.fillEllipse(F(4,4).withCentre(pt));
                    }
                }
                line(233,12,501,12,0xffbf7f49,1.5f);line(233,40,501,40,0xffbf7f49,1.5f);
                print({250,14,236,24},"MAGNETIC   TAPE   ECHO",0xfff1dcaa);
                panel({530,8,128,54},0xff172621);
                break;
            }
            case 2: {
                juce::Path stripe;
                stripe.startNewSubPath(29,4);stripe.lineTo(516,4);stripe.lineTo(467,127);stripe.lineTo(29,127);stripe.closeSubPath();
                g.setColour(C(0xff232326));g.fillPath(stripe);
                for(int i=0;i<3;++i)line(520+7.f*i,6,471+7.f*i,128,0xffcb3928,4);
                line(226,21,226,115,0xffb84732,2);
                print({157,138,119,35},"ANALOG",0xff73271e,14);
                line(36,183,664,183,0xffaf3a2c,4);
                break;
            }
            case 3:
                line(195,20,195,180,0xff26343b,2);
                line(491,20,491,180,0xff26343b,2);
                print({503,57,135,21},"OUTPUT",p.ink);
                for(int i=0;i<6;++i) {
                    float y=93+i*14.f,w=24.f-3.f*i;
                    line(343-w,y,343+w,y,0xff1b5866,3);
                    ring(343,y,4,0xffdceaea,2);
                }
                line(210,68,473,68,0xff1b5866);
                line(210,72,473,72,0xff1b5866);
                break;
            case 4:
                for(int i=0;i<16;++i) {
                    juce::Path petal;petal.addEllipse(324,5,28,66);
                    g.setColour(C(i%2?0x89ffbfa8:0x8cec8fdb));
                    g.strokePath(petal,juce::PathStrokeType(1.8f),juce::AffineTransform::rotation(i*juce::MathConstants<float>::pi/8,338,101));
                }
                g.setColour(C(0xff58234e));g.fillEllipse(275,38,126,126);
                ring(338,101,63,0xffe7a2b9,2);
                panel({315,24,46,18},p.finish,6);
                line(575,75,575,175,0x92efc2cb);
                break;
            default:
                edge({45,13,315,176},0xff622339,7,2);
                line(188,78,188,170,0xff622339,2);
                line(51,68,354,68,0xff622339,2);
                for(int i=0;i<4;++i)line(487,61+i*4.f,647,61+i*4.f,0xff622339,1.8f);
                ring(424,107,54,0xff963e6c,2);ring(424,107,51,0xfff9bfcf,1);
                break;
        }
    }
    void reverb() const {
        switch(p.model) {
            case 0:
                edge({43,13,164,105},0xffbfb6a2,2,1.3f);
                edge({46,16,158,99},0xffbfb6a2,2);
                print({60,62,123,17},"PLATE",ivory);
                for(float y:{22,175}) {
                    panel({230,y,192,6},0xff201c18,2);
                    line(232,y+4,418,y+4,0xffbfab84,2);
                    for(float x:{240,412})ring(x,y+3,6,0xffcdbc98,2);
                }
                line(434,14,434,185,0xffac9d83,2);line(448,99,660,99,0xffac9d83);
                break;
            case 1:
                panel({38,7,465,45},0xff232328,3);
                print({342,13,155,32},"REVERB   TIME",ivory,12);
                for(int i=0;i<6;++i) {
                    const float x=43.f+76*i;
                    if(i)line(x-2,61,x-2,181,0xff89816b);
                    panel({x+3,185,66,4},i<3?0xff313238:i==3?0xff923535:0xff27526b,1);
                }
                panel({546,52,116,3},0xff2f3340,1);
                line(546,133,662,133,0xff8f856d);
                break;
            case 2: {
                // Interwoven thread and a raised cord above the brown panel.
                {
                    G::ScopedSaveState clip(g);g.reduceClipRegion(R(28,4,644,66));
                    for(int i=-18;i<172;++i) {
                        const auto x=4.f*i;
                        line(x,4,x+41,71,i%4?0xffaa7a4f:0xffd4ae7c,2);
                        line(x,71,x+41,4,0x542c251f,1.3f);
                    }
                }
                panel({45,12,184,55},0xff48271c,12);edge({45,12,184,55},0xffe0b782,12,1.8f);
                panel({241,6,111,61},0xff452a1c,4);
                line(29,71,671,71,0xffefd8a6,3);line(29,75,671,75,0xff402818,2);
                line(285,85,285,174,0xffad8056,2);
                line(29,184,671,184,0xffcfab72,2);
                break;
            }
            case 3:
                panel({34,10,258,179},0xff141519,3);panel({431,10,236,179},0xff18191e,3);
                line(37,79,245,79,0xff777a7a);line(435,79,662,79,0xff777a7a);
                ring(363,108,62,0xff969796,2);ring(363,108,64,0xff101117,2);
                line(63,181,228,181,0xffb72e25,2);line(449,181,649,181,0xffb72e25,2);
                break;
            case 4:
                for(int i=0;i<43;++i) {
                    const auto x=36.f+float((i*73)%622),y=13.f+float((i*47)%169);
                    g.setColour(C(i%3?0x6da8c5ee:0xb8c8affe));g.fillEllipse(x,y,i%3?1.4f:2.5f,i%3?1.4f:2.5f);
                }
                for(int i=0;i<9;++i) {
                    juce::Path orbit;orbit.addEllipse(281,23,138,164);
                    g.setColour(C(i%3?0x6467a9df:0x8dba91ff));
                    g.strokePath(orbit,juce::PathStrokeType(1.4f),juce::AffineTransform::rotation(i*.37f,350,105));
                }
                break;
            default:
                panel({38,6,174,183},0xff181a1b,3);
                print({57,109,140,21},"REVERB   TIME",0xffd9c7a5,12);
                for(int i=0;i<4;++i) {
                    const float x=220.f+i*89;
                    panel({x,9,86,88},0xff25272a,2);panel({x,101,86,87},0xff2e3134,2);
                    line(x+4,9,x+82,9,i<2?0xffdaa146:0xffa6a09b,2);
                    line(x+4,188,x+82,188,0xff89aaae,2);
                }
                louvres({584,11,68,34},4);
                break;
        }
    }
};
} // namespace spectralforge::postMotion
