#pragma once
#include <juce_graphics/juce_graphics.h>
#include "PedalDesigns.h"

namespace spectralforge::pedalStudio {
using Bounds=juce::Rectangle<int>;
enum class Shape {box, square, wedge, round, compact, mini, wide, rack, treadle, bevel, split, slope};
enum class Actuator { stud, pad, bar, plunger, soft, rocker, toe };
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
inline bool fullHeight(int model) noexcept {
    // The envelope-driven Dynamic Wah uses a compact stomp enclosure.
    return model==30 || model==43 || model==47 || model==51;
}
inline int frontControls(int model) {
    if(model==31 || model==40 || model==46)return pedalModel(model).controlCount;
    if(model==45 || model==48)return 7;
    return juce::jmin(6,pedalModel(juce::jmax(0,model)).controlCount);
}

// Panel drawings in design units. The same rectangles drive hit testing,
// the cached plate, accessible controls and illuminated power indicators.
// The drawing origin is the top left of the 200 x 242 (or 530) bay.
inline Layout layout(int model) {
    using S=Shape;using A=Actuator;using T=ControlType;
    Layout l;
    const auto body=[&](S shape,int w,int h) {
        l.shape=shape;l.body={(200-w)/2,((fullHeight(model)?530:242)-h)/2,w,h};
    };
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
        case 1: // Overdrive: two large caps flank the inset tone pot.
            body(S::compact,142,234);
            control(0,56,16,46,56,T::dial,"DRIVE");control(1,100,44,40,43);
            control(2,144,16,46,56);light(100,25);
            l.art={55,89,90,56};title(145,118);foot(100,170,104,53,A::bar);break;
        case 2:
            body(S::wedge,194,194);row(0,3,100,34,55,56);
            l.art={23,94,103,84};title(178,106,78);light(157,118,15);
            foot(157,146,49,52,A::plunger);break;
        case 3:
            body(S::square,188,180);row(0,3,100,42,54,52);title(97,155);
            l.art={21,121,104,75};light(154,134,11);foot(154,148,45,45);break;
        case 4: // Six front controls; the full DI bank remains in Details.
            body(S::wide,198,154);row(0,6,100,55,30,43);
            l.controls[0].caption="DRV";l.controls[1].caption="LVL";l.controls[2].caption="MIX";
            l.controls[3].caption="HI";l.controls[5].caption="LO";
            l.art={14,104,99,70};title(176,107,76,18);light(151,114);
            foot(151,128,48,48,A::plunger);break;
        case 5:
            body(S::split,156,220);row(0,2,100,20,64,54);row(2,2,100,76,64,44);
            control(4,49,125,40,38,T::lever,"GRUNT");control(5,151,125,40,38,T::lever,"MID");
            l.art={71,122,58,46};title(169,125,100,18);foot(100,188,35,35,A::soft);light(140,205,12);break;
        case 6:
            body(S::box,140,228);row(0,3,100,19,42,47);row(3,2,100,69,54,45);
            l.controls[0].caption="REL";l.controls[1].caption="ATK";
            title(115,126);l.art={42,139,74,70};foot(140,169,39,42);light(140,151,12);break;
        case 7:
            body(S::box,128,208);row(0,2,100,32,56,62);l.controls[1].caption="SENS";
            title(95,115);l.art={59,117,82,51};light(137,190,12);foot(100,170,45,45);break;
        case 8:
            body(S::bevel,158,218);row(0,3,100,27,46,54);
            control(3,53,85,44,41,T::lever);control(4,147,85,44,41,T::lever,"HI CUT");
            light(100,96,15);title(128,136);l.art={32,152,80,57};foot(138,157,42,48,A::soft);break;
        case 9:
            body(S::bevel,154,232);row(0,3,100,16,44,50);row(3,3,100,69,44,48);
            l.controls[4].caption="ATK";l.controls[5].caption="REL";
            title(120,127);l.art={34,147,82,64};light(141,151,17);foot(141,166,42,46,A::soft);break;
        case 10: // Rack panel: stepped controls and a rectangular power key.
            body(S::rack,200,126);row(0,6,100,70,28,41);
            l.controls[0].caption="IN";l.controls[1].caption="THR";l.controls[2].caption="ATK";
            l.controls[3].caption="REC";l.controls[4].caption="OUT";
            l.art={17,114,62,55};title(114,99,131,21);light(101,152,12);
            foot(149,139,60,30,A::rocker);break;
        case 11:
            body(S::bevel,184,228);row(0,3,100,21,52,48);row(3,3,100,69,52,50);
            title(120,148);l.art={25,143,101,78};light(154,153);foot(154,168,48,48);break;
        case 12:case 13: {
            const bool reverse=model==13;
            body(S::wedge,reverse?164:170,reverse?224:230);
            row(0,2,100,19,68,54);control(2,100,78,52,48);
            control(3,51,82,43,42,T::lever);control(4,149,82,43,42,T::lever);
            title(128,133);l.art={reverse?78:30,151,92,65};
            const int switchX=reverse?52:148;light(switchX,158,11);foot(switchX,172,39,42,A::plunger);break;
        }
        case 14:
            body(S::box,144,220);row(0,2,100,21,62,52);row(2,3,100,74,43,45);
            title(120,125);l.art={41,145,76,66};light(141,152,12);foot(141,167,39,44);break;
        case 15:
            body(S::compact,150,226);row(0,4,100,21,34,45);
            l.controls[1].caption="MAN";light(100,75,12);
            l.art={52,84,96,59};title(143,131,100,21);foot(100,165,120,57,A::pad);break;
        case 16:
            body(S::wedge,182,238);row(0,3,100,14,54,58);
            title(74,145);l.art={42,96,116,82};light(54,201,15);foot(100,179,47,48,A::plunger);break;
        case 17:
            body(S::round,198,198);row(0,2,100,48,59,48);
            l.art={46,97,73,61};title(158,114,100,18);light(39,130,12);
            foot(148,105,43,46,A::plunger);break;
        case 18:
            body(S::wedge,140,236);row(0,2,100,26,54,60);title(91,112);
            l.art={51,114,98,58};foot(100,179,40,44,A::plunger);light(141,191,12);break;
        case 19:
            body(S::wide,199,122);row(0,4,100,69,43,44);
            l.art={9,115,59,52};title(121,90,113,20);light(110,155,10);foot(175,123,32,37,A::soft);break;
        case 20:
            body(S::wide,200,114);row(0,5,100,74,36,43);
            l.controls[0].caption="VOL";l.controls[3].caption="DRV";
            l.art={12,119,63,47};title(122,76,113,21);light(132,155,11);foot(173,122,37,40);break;
        case 21:
            body(S::bevel,136,216);row(0,2,100,25,56,50);row(2,2,100,76,56,47);
            l.art={46,124,108,41};title(165,117,100,18);light(59,201,10);foot(100,184,37,37,A::soft);break;
        case 22:
            body(S::rack,186,112);control(0,52,80,54,55);
            l.art={82,81,58,52};title(137,112,87,20);foot(159,109,30,41,A::rocker);light(159,92,11);break;
        case 23:
            body(S::mini,112,192);control(0,100,37,68,67);
            l.art={64,104,72,50};title(154,98,100,19);foot(100,175,35,35);light(134,188,10);break;
        case 24:
            body(S::mini,96,180);control(0,100,40,58,55);
            control(1,76,97,38,33,T::lever,"+3 dB");control(2,124,97,38,33,T::lever,"EQ");
            l.art={62,132,76,32};title(164,78,100,16);foot(100,181,25,24,A::soft);light(126,192,9);break;
        case 25:
            body(S::mini,121,204);control(0,100,30,74,65);
            title(97,111,100,19);l.art={55,116,90,54};light(66,189,12);foot(100,171,44,44,A::plunger);break;
        case 26:
            body(S::compact,130,236);
            control(2,61,23,43,55);control(1,100,48,34,40);control(0,139,23,43,55);
            light(100,26,12);l.art={54,91,92,49};title(140,114);foot(100,163,107,65,A::pad);break;
        case 27:
            body(S::square,147,215);row(0,2,100,25,62,56);
            control(2,100,83,55,46);control(3,52,86,38,40,T::lever,"HP/LP");
            l.art={40,131,87,70};title(201,124,100,17);light(148,128);foot(148,150,38,49,A::stud);break;
        case 28:
            body(S::box,125,203);control(1,73,33,55,60);control(0,127,33,53,60,T::dial,"DIST");
            l.art={56,94,88,61};title(155,105,100,20);light(137,187);foot(100,175,37,39,A::stud);break;
        case 29:
            body(S::compact,158,234);row(0,4,100,15,36,42);control(4,66,61,54,40);
            l.controls[0].caption="A DRV";l.controls[1].caption="A LVL";
            l.controls[2].caption="B DRV";l.controls[3].caption="B LVL";
            control(5,135,61,54,40,T::lever,"SWITCH");light(100,73,10);
            l.art={56,102,88,44};title(146,139,100,20);foot(100,167,130,60,A::pad);break;
        case 30:
            body(S::treadle,142,514);row(1,2,100,24,58,57);
            control(0,100,90,116,295,T::tread);l.art={49,390,102,63};title(453,117,100,20);
            light(58,489,13);foot(111,477,76,32,A::toe);break;
        case 31:
            body(S::wide,200,159);sliderBank(12,182,52,68);title(125,106,69,21);
            l.art={43,147,83,42};light(160,132,12);foot(160,144,46,45);break;
        case 32:
            body(S::compact,134,230);row(0,2,100,19,56,53);
            control(2,100,75,50,37);light(61,94,11);
            l.art={53,113,94,36};title(149,114,100,18);foot(100,168,109,56,A::pad);break;
        case 33:
            body(S::rack,198,132);row(0,3,74,69,37,49);
            l.art={132,75,50,50};title(129,118,69,22);
            light(46,161,11);foot(154,133,50,36,A::rocker);break;
        case 34:
            body(S::slope,146,195);control(0,100,34,60,63);
            control(1,52,41,36,47);control(2,148,41,36,47);
            l.art={45,98,110,48};title(147,125,100,20);light(60,184,12);foot(100,167,38,40);break;
        case 35:
            body(S::wedge,190,172);row(0,3,100,48,55,55);title(106,153,100,20);
            l.art={23,127,103,64};foot(154,146,45,44,A::plunger);light(155,133,11);break;
        case 36:
            body(S::bevel,132,210);row(0,2,100,29,56,51);control(2,100,82,52,43);
            title(126,112,100,21);l.art={41,151,73,56};light(139,157,13);
            foot(139,168,36,40,A::soft);break;
        case 37:
            body(S::slope,162,205);row(0,3,100,33,46,52);
            l.art={41,87,118,66};title(154,141,100,20);foot(100,174,40,40,A::stud);light(151,193,13);break;
        case 38:
            body(S::compact,132,233);control(0,100,18,40,51,T::dial,"DRY");
            control(1,141,18,40,51,T::dial,"-1");control(2,59,18,40,51,T::dial,"-2");
            light(100,79,13);l.art={58,87,84,53};title(140,118,100,22);foot(100,162,106,64,A::pad);break;
        case 39:
            body(S::split,149,196);row(0,3,100,37,43,48);title(92,130);
            l.art={48,116,104,53};foot(100,171,39,40,A::soft);light(143,188,13);break;
        case 40: {
            body(S::wide,198,221);
            constexpr const char* legends[]{"LO Hz","LO GAIN","LO Q","MID Hz","MID GAIN","MID Q","HI Hz","HI GAIN","HI Q"};
            for(int band=0;band<3;++band) {
                const int x=48+band*56,i=band*3;
                control(i,x,19,56,38,T::dial,legends[i]);
                control(i+1,x,58,56,38,T::dial,legends[i+1]);
                control(i+2,x,96,56,38,T::lever,legends[i+2]);
            }
            title(134,127,77,19);control(9,163,136,44,38);control(10,161,174,47,45,T::stomp,"BOOST");
            foot(40,171,43,46,A::soft);light(40,160,11);l.art={65,154,70,61};break;
        }
        case 41:
            body(S::box,151,212);row(0,2,100,25,66,59);
            row(2,3,100,87,45,44);l.controls[3].kind=T::lever;
            title(131,117,100,19);l.art={39,153,77,59};foot(141,166,41,47);light(141,156,11);break;
        case 42:
            body(S::square,138,214);control(0,100,28,80,73);
            title(102,112,100,21);l.art={53,123,94,48};foot(100,171,42,44,A::plunger);light(137,189,12);break;
        case 43:
            body(S::treadle,174,504);control(1,66,31,59,57);control(2,132,37,50,46,T::lever);
            control(0,100,103,144,270,T::tread);title(376,140);
            l.art={64,401,72,47};foot(47,451,43,46,A::plunger);light(45,424,12);
            control(3,151,450,51,52,T::stomp,"BOOST");break;
        case 44:
            body(S::bevel,161,227);row(0,3,100,21,46,48);row(3,3,100,71,46,48);
            l.controls[3].caption="RES";l.controls[4].caption="ENV";
            title(119,134);l.art={42,142,116,43};light(145,199,13);foot(100,186,37,39,A::soft);break;
        case 45:
            body(S::wide,199,198);row(0,3,100,32,55,43);row(3,3,100,77,55,41);
            title(119,162,100,21);foot(38,159,43,45,A::soft);light(38,148,11);
            l.art={62,141,76,63};control(6,162,148,44,59,T::stomp,"GATE");break;
        case 46:
            body(S::compact,156,237);sliderBank(8,136,14,78);
            light(100,101,11);l.art={50,109,100,38};title(147,130,100,20);foot(100,167,126,61,A::pad);break;
        case 47:
            body(S::treadle,150,520);row(1,3,100,23,42,47);
            control(0,100,80,122,287,T::tread);
            title(371,126);l.art={45,397,110,49};foot(68,463,44,46,A::toe);light(67,454,11);
            control(4,132,454,50,56,T::stomp,"BOOST");break;
        case 48:
            body(S::wide,195,172);row(0,3,100,46,55,42);row(3,3,100,89,55,39);
            l.controls[3].caption="SUB";l.controls[4].caption="OCT UP";
            l.controls[5].kind=T::lever;l.controls[5].caption="SUB IN";
            title(128,150,100,19);l.art={62,147,74,47};
            foot(37,157,38,37);light(37,151,8);control(6,161,147,42,47,T::stomp,"UP");break;
        case 49:
            body(S::split,154,234);row(0,2,100,23,66,52);row(2,3,100,77,44,43);
            control(5,139,123,51,42,T::lever,"AGGR");
            l.controls[3].caption="MID";l.controls[4].caption="TREB";
            l.art={36,122,76,61};title(185,86,74,20);
            foot(141,180,38,41,A::soft);light(141,172,10);break;
        case 50:
            body(S::bevel,163,223);row(0,2,100,21,67,53);row(2,3,100,75,48,42);
            control(5,51,123,43,39,T::lever);l.art={76,118,89,61};title(180,94,123,20);
            foot(52,166,40,46,A::soft);light(148,211,11);break;
        case 51: // The pitch treadle has a separate selector panel on its left.
            body(S::treadle,196,462);
            control(1,43,65,62,73);control(2,43,145,58,55,T::lever);
            control(0,132,63,105,388,T::tread);l.art={13,219,62,93};
            light(45,350,15);foot(44,375,55,58,A::plunger);title(453,153,100,25);break;
        default: l.body={0,0,200,242};l.name={10,87,180,65};break;
    }
    return l;
}

inline Bounds shell(int position) noexcept {
    return {60+215*(position%5),64+288*(position/5),200,242};
}

// Split the physical board into runs of ordinary pedals separated by rockers.
// Each run shares its width between the two lanes, regardless of how many
// pedals are in either lane. A rocker occupies both rows but has ONE owner.
using Bays=std::array<Bounds,pedalBoardCapacity>;
inline Bays arrange(const std::array<int,pedalBoardCapacity>& models) {
    Bays result;
    if(std::none_of(models.begin(),models.end(),fullHeight)) {
        for(int i=0;i<pedalBoardCapacity;++i)result[size_t(i)]=shell(i);
        return result;
    }
    std::array<int,pedalBoardCapacity> widths{};
    for(size_t i=0;i<models.size();++i)
        widths[i]=models[i]>0?juce::jmax(150,layout(models[i]).body.getWidth()+14):130;
    struct Run {
        int rocker=-1;
        std::array<int,2> first{},end{},width{};
        int span() const {return juce::jmax(width[0],width[1]);}
    };
    std::array<Run,pedalBoardCapacity+1> runs{};
    size_t last=0;
    const auto append=[&](int i){
        auto& run=runs[last];
        const size_t row=size_t(i/pedalParallelSplit);
        if(!run.width[row])run.first[row]=i;
        run.end[row]=i+1;
        run.width[row]+=widths[size_t(i)];
    };
    for(int col=0;col<pedalParallelSplit;++col) {
        const int pair[]{col,col+pedalParallelSplit};
        // Put the unmatched short pedal towards the middle of the board.
        const bool before=col>=pedalParallelSplit/2;
        if(before)for(int i:pair)if(!fullHeight(models[size_t(i)]))append(i);
        for(int i:pair)if(fullHeight(models[size_t(i)]))runs[last++].rocker=i;
        if(!before)for(int i:pair)if(!fullHeight(models[size_t(i)]))append(i);
    }
    int total=0;
    for(const auto& run:runs)total+=run.span()+(run.rocker<0?0:widths[size_t(run.rocker)]);
    const auto edge=[total](double units){return 53+juce::roundToInt(units*1074.0/total);};
    int start=0;
    for(size_t j=0;j<=last;++j) {
        const auto& run=runs[j];
        for(size_t row=0;row<2;++row) {
            int cursor=0;
            for(int i=run.first[row];i<run.end[row];++i) {
                const auto x=[&]{return edge(start+double(run.span())*cursor/run.width[row]);};
                const int left=x()+4;
                cursor+=widths[size_t(i)];
                result[size_t(i)]={left,shell(i).getY(),x()-4-left,242};
            }
        }
        start+=run.span();
        if(run.rocker>=0) {
            const int left=edge(start)+4;
            start+=widths[size_t(run.rocker)];
            result[size_t(run.rocker)]={left,64,edge(start)-4-left,530};
        }
    }
    return result;
}

// Project shared edges, not independent sizes. Adjacent faders stay disjoint
// even at the narrowest width. A treadle always reaches the second rail.
inline Bounds project(Bounds slot,Bounds local,int model) {
    if(slot.isEmpty() || local.isEmpty())return {};
    const auto body=layout(model).body;
    const float sx=juce::jmin(1.f,float(slot.getWidth())/float(body.getWidth()));
    const float sy=fullHeight(model)?1.f:sx;
    const auto x=[&](int v){
        if(slot.getWidth()>body.getWidth())return slot.getCentreX()+v-100;
        return slot.getX()+juce::roundToInt(float(v-body.getX())*sx);
    };
    const int cy=fullHeight(model)?265:121;
    const auto y=[&](int v){return slot.getCentreY()+juce::roundToInt((v-cy)*sy);};
    return Bounds::leftTopRightBottom(x(local.getX()),y(local.getY()),x(local.getRight()),y(local.getBottom()));
}
} // namespace spectralforge::pedalStudio
