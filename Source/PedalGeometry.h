#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PedalDesigns.h"
#include "PedalFootprint.h"

namespace spectralforge::pedalStudio {
using Bounds=juce::Rectangle<int>;
enum class Shape {box, square, wedge, round, compact, mini, wide, rack, treadle, bevel, split, slope};
enum class Actuator { stud, pad, bar, plunger, soft, rocker, toe, toggle };
enum class ControlType { dial, lever, slide, tread, stomp };
struct Placement {
    Bounds area;
    ControlType kind=ControlType::dial;
    const char* caption=nullptr;
};
struct Layout {
    Shape shape=Shape::box;
    Actuator actuator=Actuator::stud;
    Bounds body,foot,led,art,name;
    std::array<Placement,pedalMaxControls> controls{};
};
inline bool sideWah(int model) noexcept {return model==30 || model==47;}
inline bool wideDeck(int model) noexcept {return model==43 || model==51;}
inline constexpr int wideDeckWidth=310,wideDeckHeight=496;
inline bool printedTread(int model) noexcept {return sideWah(model) || wideDeck(model);}
inline bool topLegend(int model) noexcept {return model==15 || model==32 || model==33 || model==38 || model==46;}
inline int frontControls(int model) {
    if(model==4 || model==31 || model==40 || model==46)return pedalModel(model).controlCount;
    if(model==45 || model==48)return 7;
    return juce::jmin(6,pedalModel(juce::jmax(0,model)).controlCount);
}

// Panel drawings in design units. The same rectangles drive hit testing,
// the cached plate, accessible controls and illuminated power indicators.
// The drawing origin is the top left of the unscaled design canvas.
inline Bounds canvas(int model,bool compact=false) {
    if(compact || !fullHeight(model))return {0,0,200,242};
    return {0,0,wideDeck(model)?wideDeckWidth:200,530};
}
inline Layout layout(int model,bool compact=false) {
    using S=Shape;using A=Actuator;using T=ControlType;
    Layout l;
    const auto body=[&](S shape,int w,int h) {
        l.shape=shape;l.body=canvas(model,compact).withSizeKeepingCentre(w,h);
    };
    const auto wideBody=[&]{body(S::treadle,compact?192:wideDeckWidth,compact?236:wideDeckHeight);};
    const auto title=[&](int y,int w,int x=100,int h=22){l.name={x-w/2,y,w,h};};
    const auto light=[&](int x,int y,int d=13){l.led={x-d/2,y-d/2,d,d};};
    const auto foot=[&](int x,int y,int w,int h,A kind=A::stud) {
        l.foot={x-w/2,y,w,h};l.actuator=kind;
    };
    const auto control=[&](int i,int cx,int y,int w,int h,T kind=T::dial,const char* caption=nullptr) {
        l.controls[size_t(i)]={{cx-w/2,y,w,h},kind,caption};
    };
    const auto row=[&](int first,int count,int centre,int y,int step,int h,T kind=T::dial) {
        // One shared left edge keeps odd-width knobs from overlapping at centre.
        const int left=centre-count*step/2;
        for(int i=0;i<count;++i)control(first+i,left+i*step+step/2,y,step,h,kind);
    };
    const auto sliderBank=[&](int n,int w,int top,int height) {
        constexpr const char* ten[]{"31","62","125","250","500","1k","2k","4k","8k","16k","IN","OUT"};
        constexpr const char* seven[]{"100","200","400","800","1k6","3k2","6k4","LVL"};
        for(int i=0;i<n;++i) {
            const int x=100-w/2+i*w/n;
            l.controls[size_t(i)]={{x,top,100-w/2+(i+1)*w/n-x,height},T::slide,n==8?seven[i]:ten[i]};
        }
    };
    switch(model) {
        case 1: // Raised pot shelf above a square, metal momentary switch.
            body(S::compact,130,238);
            control(0,64,14,46,54,T::dial,"DRIVE");control(1,100,54,26,36);
            control(2,136,14,46,54);light(100,19,12);
            title(110,91,100,19);l.art={64,130,72,48};foot(100,179,56,41,A::bar);break;
        case 2: // Die-cast gold housing, offset plunger and pilot.
            body(S::wedge,198,156);row(0,3,100,57,54,50);
            l.art={15,110,83,66};title(114,82,139,22);light(13,99,11);
            foot(130,138,39,40,A::plunger);break;
        case 3: // Folded black steel shell.
            body(S::square,184,222);row(0,3,100,36,52,58);
            l.controls[0].caption="DIST";
            title(98,115,100,25);l.art={61,126,78,48};light(148,152,11);
            foot(100,175,43,43);break;
        case 4: // Five along the rail, mid and bass underneath it.
            body(S::wide,198,156);
            control(1,28,51,34,42,T::dial,"LVL");control(2,64,51,34,42);
            control(3,100,51,34,42,T::dial,"TREB");control(0,172,51,34,42,T::dial,"DRV");
            control(4,82,94,34,38);control(5,118,94,34,38);
            control(6,136,51,34,42,T::dial,"PRES");
            control(7,29,100,28,34,T::lever,"MID");control(8,54,100,22,34,T::lever,"LO");
            l.art={13,136,49,44};title(145,78,103,23);light(151,123,12);
            foot(171,146,38,38,A::plunger);break;
        case 5: // Micro bass overdrive, four large discs and two mini toggles.
            body(S::box,132,234);row(0,2,100,14,60,46);row(2,2,100,61,60,47);
            control(4,63,108,44,36,T::lever,"GRUNT");control(5,137,108,44,36,T::lever,"MID");
            light(100,122,10);title(146,106,100,18);
            l.art={75,165,50,31};foot(100,196,32,32,A::plunger);break;
        case 6: // Five pots in a quincunx, with gain-reduction strip at the top.
            body(S::box,124,228);
            control(0,62,24,38,43,T::dial,"REL");control(1,138,24,38,43,T::dial,"ATK");
            control(2,62,69,38,42);control(3,100,54,38,43);control(4,138,69,38,42);
            l.art={72,112,56,34};light(100,152,11);foot(100,159,40,42);
            title(202,110,100,20);break;
        case 7:
            body(S::box,120,220);row(0,2,100,24,54,66);l.controls[1].caption="SENS";
            l.art={68,95,64,44};light(100,148,14);foot(100,156,44,44);
            title(201,105,100,17);break;
        case 8: // Internal EQ and high-cut are available through two service switches.
            body(S::box,166,210);row(0,3,100,30,47,57);
            control(3,47,108,40,37,T::lever);control(4,153,108,40,37,T::lever,"HI CUT");
            l.art={68,92,64,52};title(146,140,100,18);light(100,171,12);
            foot(100,178,40,39,A::plunger);break;
        case 9: // Dry, output, input, then ratio, attack and release.
            body(S::square,130,236);
            control(2,62,21,38,46);control(1,100,21,38,46);control(0,138,21,38,46);
            row(3,3,100,70,38,43);l.controls[4].caption="ATK";l.controls[5].caption="REL";
            title(114,106,100,19);light(100,158,14);l.art={68,166,64,29};
            foot(100,195,35,35,A::plunger);break;
        case 10: // One linked rack channel at board scale. Keep both VU windows.
            body(S::rack,200,118);title(68,100,100,17);
            control(0,100,85,34,46,T::dial,"IN");
            control(1,30,131,32,37,T::dial,"THR");control(2,62,131,32,37,T::dial,"ATK");
            control(3,138,131,32,37,T::dial,"REC");control(4,170,131,32,37,T::dial,"OUT");
            control(5,67,88,30,39,T::lever);l.art={117,88,31,39};light(100,137,10);
            foot(100,145,37,23,A::rocker);break;
        case 11: // Six-rotary reissue. The two-state knobs remain rotary.
            body(S::wide,198,170);row(0,6,100,54,30,40);
            l.controls[1].caption="SWP";l.controls[2].caption="RNG";
            title(100,102,134,24);l.art={13,108,63,67};light(100,143,11);
            foot(100,150,42,41,A::plunger);break;
        case 12:case 13: {
            // Shared vintage circuit. Three stacked pots and two horizontal
            // rocker switches on the raised deck, with a bare aluminium toe.
            const bool reverse=model==13;
            body(S::wedge,reverse?146:144,reverse?234:238);
            const int cx=reverse?69:68;
            control(2,cx,16,48,46);control(1,cx,63,48,46);control(0,cx,110,48,46);
            control(3,131,62,50,39,T::lever);control(4,131,103,50,38,T::lever);
            title(159,119,100,19);l.art={101,15,57,42};light(131,149,11);
            foot(100,181,reverse?40:38,39,A::plunger);break;
        }
        case 14:
            body(S::box,122,226);row(0,2,100,16,44,45);row(2,3,100,62,36,44);
            l.art={70,107,60,35};light(100,148,11);foot(100,155,39,42);
            title(199,109,100,21);break;
        case 15:
            // 73 x 129 mm envelope wah. The raised mode selector clears the
            // printing on the right of the recessed black control panel.
            body(S::compact,134,236);row(0,4,100,24,30,40);
            l.controls[1].caption="MAN";l.controls[3].area.translate(0,-6);light(100,18,10);
            l.art={74,84,52,39};title(124,121,100,20);foot(100,147,120,76,A::pad);break;
        case 16: // Folded sheet, long control strip, lamp tucked between VOL and TONE.
            body(S::square,190,240);control(0,44,16,42,54);control(1,100,16,42,54);
            control(2,156,16,45,54);
            title(73,156,100,24);l.art={61,99,78,78};light(73,41,11);
            foot(100,179,45,45,A::plunger);break;
        case 17:
            // The decorated rim is also a grip. Keep the controls and type
            // within the open centre, with the head unobstructed at the top.
            body(S::round,198,198);row(0,2,100,71,52,46);
            l.art={56,33,88,36};title(117,116,100,21);light(61,151,12);
            foot(100,139,42,41,A::plunger);break;
        case 18: // Hammered, tapering two-piece casting.
            body(S::slope,130,238);title(18,105,100,25);row(0,2,100,48,53,57);
            l.art={59,121,82,52};foot(100,175,40,43,A::plunger);light(135,189,11);break;
        case 19: // Both landscape pedals have a centre switch between the two prints.
            body(S::wide,199,114);row(0,4,100,72,45,46);
            l.art={11,119,63,47};title(119,77,153,18);light(140,153,10);
            foot(95,123,38,41,A::soft);break;
        case 20:
            body(S::wide,200,112);row(0,5,100,75,36,43);
            l.controls[0].caption="VOL";l.controls[3].caption="DRV";
            l.art={11,118,63,47};title(126,77,153,18);light(148,155,10);
            foot(95,124,38,41,A::stud);break;
        case 21:
            body(S::box,120,224);row(0,2,100,22,48,48);row(2,2,100,71,48,46);
            light(100,18,8);title(119,88,100,19);foot(100,164,39,41,A::soft);
            l.art={71,138,58,26};break;
        case 22: // Amp-top unit: on/off rocker at left, SET in the centre, engraving on the right.
            body(S::rack,196,133);title(71,107,70,21);
            foot(39,111,29,45,A::rocker);light(39,102,10);control(0,94,104,54,60);
            l.art={125,93,61,57};break;
        case 23:
            body(S::box,115,211);control(0,100,31,78,66);
            l.art={65,98,70,35};light(100,143,14);foot(100,152,37,37);
            title(192,94,100,18);break;
        case 24: // Bring the two internal DIP switches out to the heel.
            body(S::mini,94,195);control(0,100,36,68,55);light(100,98,11);
            title(105,80,100,18);l.art={73,123,54,25};foot(100,149,31,30,A::soft);
            control(1,82,180,36,28,T::lever,"+3 dB");control(2,118,180,36,28,T::lever,"EQ");break;
        case 25:
            body(S::bevel,120,220);control(0,100,36,65,58);
            light(100,103,13);title(115,88,100,23);foot(100,140,36,36,A::plunger);
            l.art={67,180,66,34};break;
        case 26:
            body(S::compact,134,236);
            control(2,66,15,43,53);control(1,100,41,25,39);control(0,134,15,43,53);
            light(100,22,11);l.art={63,91,74,40};title(131,114,100,19);
            foot(100,153,118,75,A::pad);break;
        case 27: // V2 peak switch above pilot and central tone control.
            body(S::square,120,218);control(0,66,23,41,53);control(1,134,23,41,53);
            control(2,100,76,55,47);control(3,100,21,27,35,T::lever,"HP/LP");
            light(100,65,12);title(123,102,100,22);
            foot(100,146,38,38,A::stud);l.art={67,185,66,31};break;
        case 28:
            body(S::box,115,211);control(1,75,32,50,57);control(0,125,32,50,57,T::dial,"DIST");
            l.art={66,96,68,37};light(100,143,14);foot(100,152,37,37);
            title(192,99,100,18);break;
        case 29: // Two rows separate the A/B pots. Mode and A/B toggle stay at the right.
            body(S::compact,134,236);
            control(1,61,15,38,41,T::dial,"A LVL");control(0,100,15,38,41,T::dial,"A DRV");
            control(3,61,56,38,41,T::dial,"B LVL");control(2,100,56,38,41,T::dial,"B DRV");
            control(4,139,15,38,41);control(5,139,57,38,39,T::lever,"A / B");
            light(100,105,10);l.art={59,110,82,29};title(139,115,100,18);
            foot(100,159,118,69,A::pad);break;
        case 30:
            // Chrome shoe, toe plunger and two discreet side trims. Retain
            // the original Manual Wah RANGE and Q IDs in both footprints.
            if(compact) {
                body(S::treadle,138,236);foot(100,5,28,21,A::toe);light(121,15,9);
                l.art={131,8,26,14};control(0,100,26,86,184,T::tread);
                control(1,155,57,24,45);control(2,45,57,24,45);
                title(211,96,100,18);break;
            }
            body(S::treadle,200,496);foot(100,19,38,30,A::toe);light(128,34,11);
            l.art={139,26,39,16};control(0,100,49,148,428,T::tread);
            control(1,187,86,26,50);control(2,13,86,26,50);
            title(482,128,100,22);break;
        case 31: {
            // The left trim is volume and the right trim is input gain.
            // Move their rectangles only. Host order stays bands, input, output.
            body(S::wide,200,152);sliderBank(12,178,60,65);
            const auto sliders=l.controls;
            for(int i=0;i<10;++i)l.controls[size_t(i)].area=sliders[size_t(i+1)].area;
            l.controls[11].area=sliders[0].area;l.controls[10].area=sliders[11].area;
            l.controls[11].caption="VOL";l.controls[10].caption="IN";
            title(141,72,47,21);l.art={127,136,60,46};light(100,134,10);foot(100,143,34,41);break;
        }
        case 32: // The additional wet trim tucks under the CHECK lamp.
            body(S::compact,132,234);control(0,61,16,44,59);control(1,139,16,44,59);
            control(2,100,37,32,39);light(100,26,10);
            l.art={72,88,56,36};title(125,113,100,20);foot(100,149,114,72,A::pad);break;
        case 33: // Preserve the three continuous controls in the selector recess.
            body(S::compact,132,234);row(0,3,100,32,38,44);light(100,23,10);
            l.art={73,89,54,34};title(124,111,100,21);foot(100,146,114,75,A::pad);break;
        case 34: // Black inset, orange heel and the large rate pot on the right.
            body(S::box,120,220);control(0,124,33,48,59);
            control(1,116,93,39,40);control(2,76,93,39,40);
            light(72,60,12);title(136,94,100,19);l.art={75,155,50,26};
            foot(100,182,35,34);break;
        case 35:
            body(S::wide,172,218);row(0,3,100,35,46,55);
            title(106,139,100,24);l.art={55,130,90,40};
            foot(100,172,41,38,A::plunger);light(100,98,10);break;
        case 36:
            body(S::bevel,118,216);control(0,131,25,42,51);
            control(1,131,77,42,49);control(2,71,25,42,51);
            light(71,91,12);title(127,102,100,19);l.art={58,146,84,35};
            foot(100,182,33,33);break;
        case 37:
            body(S::box,122,214);control(0,128,74,44,47);control(1,128,24,44,49);
            control(2,72,24,44,49);light(100,84,10);l.art={48,88,44,33};
            title(122,106,100,24);foot(100,155,42,42,A::stud);break;
        case 38:
            body(S::compact,132,234);control(0,100,36,34,40,T::dial,"DRY");
            control(1,138,17,39,54,T::dial,"OCT 1");control(2,62,17,39,54,T::dial,"OCT 2");
            light(100,25,10);l.art={73,89,54,35};title(124,111,100,21);foot(100,147,114,74,A::pad);break;
        case 39:
            body(S::bevel,120,218);control(1,70,24,44,50,T::dial,"SUB");
            control(2,130,24,44,50);control(0,100,75,45,41);light(100,124,11);
            title(130,99,100,22);foot(100,153,37,36);l.art={71,189,58,27};break;
        case 40: {
            body(S::box,132,236);
            for(int band=0;band<3;++band) {
                const int x=60+band*40,i=band*3;
                control(i+2,x,14,40,32,T::lever,"Q");
                control(i,x,47,40,40,T::dial,"Hz");
                control(i+1,x,88,40,40,T::dial,band==0?"LOW":band==1?"MID":"HIGH");
            }
            title(129,115,100,18);control(9,100,149,40,37,T::dial,"BOOST");
            control(10,61,181,37,44,T::stomp,"BOOST");
            foot(139,182,35,34,A::soft);light(139,168,10);l.art={80,189,40,31};break;
        }
        case 41:
            // The main pair straddles the pilot. The three trims share one
            // baseline, leaving the entire width below for the printed name.
            body(S::bevel,124,216);
            control(0,69,20,46,54);control(1,131,20,46,54);light(100,40,12);
            row(2,3,100,76,38,42);
            l.controls[3].kind=T::lever;l.controls[4].caption="BAL";
            title(120,110,100,28);l.art={68,149,64,28};foot(100,178,39,40);break;
        case 42:
            body(S::box,124,234);control(0,100,24,73,65);light(100,100,13);
            l.art={53,108,94,52};foot(100,161,40,39,A::plunger);title(201,95,100,33);break;
        case 43:
            // Tel-Ray style. The centre rocker carries the engraving.
            // The nameplate above it is the unobstructed drag handle.
            wideBody();
            if(compact) {
                control(0,100,31,116,178,T::tread);
                foot(100,7,28,23,A::toggle);light(122,18,10);l.art={133,10,57,16};
                control(1,23,109,36,44,T::dial,"LEVEL");
                control(2,177,160,36,48,T::stomp,"WAH");
                control(3,23,160,36,48,T::stomp,"BOOST");
                title(211,104,100,19);break;
            }
            control(0,155,53,226,418,T::tread);
            foot(155,21,36,32,A::toggle);light(188,37,13);l.art={207,27,90,20};
            control(1,22,317,40,57,T::dial,"LEVEL");
            control(2,288,413,40,54,T::stomp,"WAH");
            control(3,22,413,40,54,T::stomp,"BOOST");
            title(477,156,155,25);break;
        case 44: // Signal-source levels in column one, filter and motion to the right.
            body(S::box,130,232);
            control(0,60,26,39,46);control(2,100,26,39,46);control(4,140,26,39,46,T::dial,"ENV");
            control(1,60,73,39,46,T::dial,"SUB");control(3,100,73,39,46,T::dial,"RES");control(5,140,73,39,46);
            l.art={62,121,76,30};light(100,158,11);foot(100,166,36,36);title(203,111,100,20);break;
        case 45:
            body(S::box,132,236);row(0,3,100,15,40,45);row(3,3,100,61,40,45);
            title(153,115,100,17);foot(138,182,36,36,A::soft);light(138,176,10);
            l.art={53,107,94,45};control(6,62,182,36,47,T::stomp,"GATE");break;
        case 46:
            body(S::compact,132,234);sliderBank(8,112,14,69);
            light(147,94,10);l.art={72,94,56,33};title(128,112,100,20);foot(100,151,114,70,A::pad);break;
        case 47:
            // The 535 side controls follow the physical unit viewed toe up.
            // VOL is the gain of BOOST, which retains its own on/off switch.
            if(compact) {
                body(S::treadle,146,236);foot(100,5,28,21,A::toe);light(121,15,9);
                l.art={131,8,26,14};control(0,100,26,82,182,T::tread);
                control(1,156,41,28,48);control(2,44,74,27,38);
                control(3,44,33,27,39,T::dial,"VOL");
                control(4,156,157,28,47,T::stomp,"BOOST");
                title(210,80,100,20);break;
            }
            body(S::treadle,200,498);foot(100,18,38,30,A::toe);light(128,33,11);
            l.art={139,25,39,16};control(0,100,49,140,426,T::tread);
            control(1,185,77,30,58);control(2,15,137,30,47);
            control(3,15,83,30,47,T::dial,"VOL");
            control(4,185,399,30,50,T::stomp,"BOOST");
            title(480,106,100,25);break;
        case 48: // Five pots in a single line. The octave-up switch is on the right.
            body(S::wide,198,150);control(0,30,56,35,40,T::dial,"VOL");
            control(2,65,56,35,40);control(1,100,56,35,40);
            control(3,135,56,35,40,T::dial,"SUB");control(4,170,56,35,40,T::dial,"UP");
            control(5,136,97,38,33,T::lever,"SUB IN");title(110,98,64,20);l.art={65,132,70,53};
            foot(36,146,36,34);light(36,139,10);control(6,164,146,36,45,T::stomp,"UP");break;
        case 49:
            body(S::box,132,228);row(2,3,100,23,38,44);
            control(0,62,71,38,44,T::dial,"VOL");control(1,138,71,38,44);
            control(5,100,73,34,41,T::lever,"AGGR");
            l.controls[3].caption="MID";l.controls[4].caption="TREB";
            title(125,98,100,19);light(100,157,11);l.art={70,164,60,26};
            foot(100,191,31,31,A::soft);break;
        case 50:
            body(S::bevel,124,226);row(2,3,100,17,37,48);
            control(0,63,69,37,47,T::dial,"VOL");control(1,137,69,37,47);
            control(5,100,72,34,42,T::lever);l.art={60,117,80,34};title(151,109,100,22);
            foot(100,175,40,39);light(138,193,12);break;
        case 51: {
            // Red Arc shares Power Wah's chassis size. Project its separate
            // control column from the same coordinates as the interval keys.
            wideBody();
            const auto part=[&](int x,int y,int w,int h) {
                const auto X=[&](int u){return l.body.getX()+juce::roundToInt(float(u*l.body.getWidth())/wideDeckWidth);};
                const auto Y=[&](int v){return l.body.getY()+juce::roundToInt(float(v*l.body.getHeight())/wideDeckHeight);};
                return Bounds::leftTopRightBottom(X(x),Y(y),X(x+w),Y(y+h));
            };
            l.controls[0]={part(14,4,160,486),T::tread};
            l.controls[1]={part(222,88,34,50),T::dial};
            l.controls[2]={part(222,37,34,47),T::lever};
            l.name=part(178,228,121,36);l.art=part(177,289,118,41);
            l.led=part(260,394,14,14);l.foot=part(241,416,52,53);l.actuator=A::plunger;
            break;
        }
        case 52: // Wide valve chassis, three full-size pots, recessed options and power rocker.
            body(S::wide,198,162);
            control(0,41,48,54,52);control(1,100,48,54,52);control(2,159,48,54,52);
            control(3,100,101,40,40);control(4,41,101,46,40,T::lever);
            control(5,159,101,46,40,T::lever,"XLR/JACK");
            l.art={12,149,54,40};title(150,88,111,25);
            light(110,184,10);foot(172,154,30,32,A::toggle);break;
        case 53: // Low, chamfered enclosure with the input trim set between two main dials.
            body(S::bevel,196,139);
            control(0,49,61,62,57);control(1,151,61,62,57);
            control(2,100,70,36,43);title(124,110,73,22);
            l.art={28,147,86,34};light(135,131,11);foot(162,133,37,39,A::plunger);break;
        default: l.body={0,0,200,242};l.name={10,87,180,65};break;
    }
    return l;
}

// As on a real pedalboard, and as printed on the cases (INPUT on the right,
// OUTPUT on the left), each row runs from right to left. Slot 1 is at the top
// right. Only the drawing is mirrored: positions and processing order are not.
inline Bounds shell(int position) noexcept {
    return {60+215*(pedalParallelSplit-1-position%pedalParallelSplit),64+288*(position/pedalParallelSplit),200,242};
}

// Never create a sixth column. A free cell on the opposite rail is
// reserved by the rocker. Dense states from earlier builds keep all of
// their controls in the original cells until the opposite cell is freed.
using Bays=std::array<Bounds,pedalBoardCapacity>;
inline Bays arrange(const std::array<int,pedalBoardCapacity>& models) {
    Bays result{};
    // Share the same column boundaries across both paths. A full-size
    // rocker borrows width, never a sixth column or a signal owner.
    std::array<bool,pedalParallelSplit> wide{};
    int count=0;
    for(int col=0;col<pedalParallelSplit;++col) {
        const int a=models[size_t(col)],b=models[size_t(across(col))];
        wide[size_t(col)]=(wideDeck(a) && !b) || (wideDeck(b) && !a);
        if(wide[size_t(col)])++count;
    }
    const int gap=count?12:15;
    constexpr int deckWidths[]{0,wideDeckWidth,256,226,210,202};
    const int deck=deckWidths[count];
    int x=shell(pedalParallelSplit-1).getX(),remaining=pedalParallelSplit-count;
    int available=shell(0).getRight()-x-gap*(pedalParallelSplit-1)-count*deck;
    // Place the columns from the left edge, which holds the last slot of a row.
    for(int place=0;place<pedalParallelSplit;++place) {
        const int col=pedalParallelSplit-1-place;
        int w=deck;
        if(!wide[size_t(col)]) {
            w=available/remaining;available-=w;--remaining;
        } else if(count==pedalParallelSplit) {
            w=deck+(place<available?1:0);
        }
        for(int i:{col,across(col)}) {
            const int here=models[size_t(i)],other=models[size_t(across(i))];
            if(!here && fullHeight(other))continue;
            const auto bay=fullHeight(here) && !other?shell(col).withHeight(530):shell(i);
            result[size_t(i)]=bay.withX(x).withWidth(w);
        }
        x+=w+gap;
    }
    return result;
}
inline bool compactRocker(Bounds slot,int model) noexcept {
    return fullHeight(model) && slot.getHeight()==242;
}
// Map edges rather than rounding widths. Adjacent parts must continue to
// share an edge after scaling. Narrow boxes keep their native size.
inline Bounds project(Bounds slot,Bounds local,int model) {
    if(slot.isEmpty() || local.isEmpty())return {};
    const auto compact=compactRocker(slot,model);
    const auto source=canvas(model,compact);
    if(source.getWidth()==slot.getWidth())return local.translated(slot.getX(),slot.getY());
    const auto body=layout(model,compact).body;
    const float scale=juce::jmin(1.f,float(slot.getWidth())/float(body.getWidth()));
    const auto centre=slot.toFloat().getCentre();
    const auto origin=source.toFloat().getCentre();
    const auto x=[&](int u){return juce::roundToInt(centre.x+scale*(float(u)-origin.x));};
    const auto y=[&](int v){return juce::roundToInt(centre.y+scale*(float(v)-origin.y));};
    return Bounds::leftTopRightBottom(x(local.getX()),y(local.getY()),x(local.getRight()),y(local.getBottom()));
}
} // namespace spectralforge::pedalStudio
