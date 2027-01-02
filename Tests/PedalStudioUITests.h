#pragma once
#include "PedalMenuTests.h"
#include "EffectLettering.h"
#include "SmallScreenUITests.h"
#include <algorithm>
#include <bitset>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace pedalStudioTests {
using namespace nativeUITests;

constexpr std::array<int,4> rockers{30,43,47,51};
inline bool treadle(int model) {
    // Manual, Power, Q and pitch. Dynamic Wah has no expression rocker.
    return std::find(rockers.begin(),rockers.end(),model)!=rockers.end();
}

inline int frontCount(int model) {
    const int count=spectralforge::pedalModel(model).controlCount;
    if(model==4 || model==31 || model==40 || model==46)return count;
    if(model==45 || model==48)return 7;
    return std::min(6,count);
}
inline std::vector<int> frontParameters(int model) {
    // Front-panel order differs from the stable host parameter order on
    // these models. Other parameters remain available in Detail.
    if(model==4)return {6,0,1,2,3,4,5,7,8};
    if(model==10)return {0,2,3,4,5,6};
    if(model==29)return {0,2,3,5,6,7};
    if(model==45)return {0,1,2,3,4,5,9};
    std::vector<int> result;
    for(int k=0;k<frontCount(model);++k)result.push_back(k);
    return result;
}
inline int secondarySwitch(int model) {
    switch(model) {
        case 40:return 10;
        case 43:return 3;
        case 45:return 9;
        case 47:return 4;
        case 48:return 6;
        default:return -1;
    }
}

using Models=std::array<int,spectralforge::pedalBoardCapacity>;
inline int opposite(int i) {
    return (i+spectralforge::pedalParallelSplit)%spectralforge::pedalBoardCapacity;
}
inline juce::Rectangle<int> expectedRows(int i,int model,int across) {
    using spectralforge::pedalStudio::shell;
    if(!model && treadle(across))return {};
    return treadle(model) && !across?shell(i).getUnion(shell(opposite(i))):shell(i);
}
inline bool naturalAspect(int model,juce::Rectangle<int> body) {
    // Length / width, with a little room for bezels and the fitted scale.
    if(body.isEmpty())return false;
    const auto ratio=double(body.getHeight())/body.getWidth();
    if(model==43 || model==51)return ratio>=1.50 && ratio<=1.70;
    // The two slim wah castings are about 2.5 times as long as wide.
    return ratio>=2.35 && ratio<=2.65;
}
// Test the physical rows and horizontal fit independently of the width
// allocator. A second Power Wah must share the rail, not create a sixth bay.
inline void checkGrid(const Models& models,const spectralforge::pedalStudio::Bays& slots,int mask) {
    using namespace spectralforge;
    using namespace spectralforge::pedalStudio;
    const auto wide=[&](int i){return (models[size_t(i)]==43 || models[size_t(i)]==51) && models[size_t(opposite(i))]==0;};
    int powers=0;
    for(int i=0;i<pedalBoardCapacity;++i)if(wide(i))++powers;
    int used=0,left=1130;
    for(int i=0;i<pedalBoardCapacity;++i) {
        const auto slot=slots[size_t(i)];
        const auto expected=expectedRows(i,models[size_t(i)],models[size_t(opposite(i))]);
        if((expected.isEmpty() || !powers) ? slot!=expected :
           slot.isEmpty() || slot.getY()!=expected.getY() || slot.getHeight()!=expected.getHeight())
            throw std::runtime_error("PRE grid mask "+std::to_string(mask)+", wrong footprint in slot "+std::to_string(i+1));
        if(!slot.isEmpty())used+=slot.getHeight()>shell(i).getHeight()?2:1;
        if(i>=pedalParallelSplit)continue;
        const auto lower=slots[size_t(opposite(i))];
        const auto col=slot.isEmpty()?lower:slot;
        require(col.getRight()<=left-10 && col.getX()>=60 && !col.isEmpty(),
                "PRE column order, gap or rail bounds changed");
        left=col.getX();
        if(!slot.isEmpty() && !lower.isEmpty())require(slot.getX()==lower.getX() && slot.getWidth()==lower.getWidth(),
                "PRE rows do not share a column");
        if(wide(i) || wide(opposite(i))) {
            const auto id=models[size_t(wide(i)?i:opposite(i))];
            const auto body=project(col,layout(id).body,id);
            require(col.contains(body) && naturalAspect(id,body),"Wide rocker stretched or overran its bay");
            require(body==project(col,layout(43).body,43),"Power Wah and Red Arc must occupy equal bodies");
            if(powers==1)require(body.getWidth()>=290 && body.getHeight()>=460,
                                 "Wide rocker lost its large two-row chassis");
            if(powers==2)require(body.getWidth()>200,"Wide pedal pair no longer has wider columns");
        }
    }
    require(used==pedalBoardCapacity,"A rocker created or removed a physical cell");
}
inline void checkArrangements() {
    using namespace spectralforge;
    using namespace spectralforge::pedalStudio;
    static_assert(pedalBoardCapacity==10 && pedalParallelSplit==5);
    const Bounds workspace(0,0,1180,662);
    constexpr Models ordinary{19,31,40,24,15,45,46,49,20,48};
    for(int i=0;i<pedalBoardCapacity;++i) {
        const auto cell=shell(i);
        require(workspace.contains(cell) && !cell.isEmpty(),"Empty cell outside the board");
        require(cell.getX()==shell(opposite(i)).getX() && cell.getWidth()==shell(opposite(i)).getWidth(),
                "Top and bottom slots do not share their column");
        if(i%pedalParallelSplit)require(cell.getRight()<=shell(i-1).getX(),"Columns do not run from right to left");
    }
    // Exhaust every occupancy pattern, including previously saved dense boards
    // and a free slot away from the rocker. Never stretch a row to six cells.
    int patterns=1;
    for(int i=0;i<pedalBoardCapacity;++i)patterns*=3;
    for(int mask=0;mask<patterns;++mask) {
        Models models{};
        int bits=mask;
        for(size_t i=0;i<models.size();++i,bits/=3)
            models[i]=bits%3==0?0:bits%3==1?ordinary[i]:rockers[i%rockers.size()];
        checkGrid(models,arrange(models),mask);
    }
    Models copies{};
    for(int id:{43,51})for(int i:{0,9,2,6,8}) {
        copies[size_t(i)]=id;
        checkGrid(copies,arrange(copies),patterns+i);
    }
    // Check the neighbouring controls under compression as well as at their
    // nominal widths, including a compact restored pair next to a large wah.
    for(int model=0;model<pedalModelCount;++model)for(int i:{0,9})for(int across:{0,19})for(int powers:{0,1,2}) {
        Models models{};
        if(powers>0)models[1]=43;
        if(powers>1)models[7]=43;
        models[size_t(i)]=model;models[size_t(opposite(i))]=across;
        const auto slot=arrange(models)[size_t(i)];
        const auto drawing=layout(model,treadle(model) && across!=0);
        const auto map=[&](Bounds part){return project(slot,part,model);};
        const auto body=map(drawing.body);
        require(!body.isEmpty() && slot.contains(body),"PRE casting outside projected slot");
        for(int row=0;row<2;++row) {
            const int y=shell(row*pedalParallelSplit).getCentreY();
            const bool onRow=row==i/pedalParallelSplit || (treadle(model) && !across);
            require(body.contains(body.getCentreX(),y)==onRow,"Wrong number of occupied PRE rows");
        }
        std::vector<Bounds> occupied;
        const auto place=[&](Bounds part) {
            const auto r=map(part);
            require(!r.isEmpty() && body.contains(r),"Part vanished or escaped its body");
            for(const auto other:occupied)require(!other.intersects(r),"Projected parts overlap");
            occupied.push_back(r);
        };
        place(drawing.name);
        if(model==0)continue;
        place(drawing.foot);place(drawing.led);place(drawing.art);
        for(int k=0;k<frontCount(model);++k)place(drawing.controls[size_t(k)].area);
        if(model==51)for(int k=0;k<21;++k) {
            for(const auto c:{redArc::key(k).getCentre(),redArc::lens(k).getCentre()}) {
                const auto point=body.getPosition()+juce::Point<int>(
                    juce::roundToInt(c.x*body.getWidth()/310.f),juce::roundToInt(c.y*body.getHeight()/496.f));
                require(redArc::settingAt(body,point)==k,"Red Arc interval moved away from its key or light");
                for(const auto part:occupied)require(!part.contains(point),"Red Arc interval obscured by another part");
            }
        }
    }
}

inline void checkMultiComp() {
    using namespace spectralforge::pedalStudio;
    const auto& spec=spectralforge::pedalModel(41);
    const auto face=layout(41);
    constexpr std::array<const char*,5> ids{"comp","gain","sens","mode","balance"};
    constexpr std::array<const char*,5> legends{"COMP","GAIN","SENS","MODE","BAL"};
    require(spec.controlCount==int(ids.size()) && frontControls(41)==spec.controlCount,
            "Multi Comp needs all five controls on its face");
    for(size_t i=0;i<ids.size();++i) {
        const auto& part=face.controls[i];
        require(std::string(spec.controls[i].id)==ids[i] && part.kind==(i==3?ControlType::lever:ControlType::dial),
                "Multi Comp lost its parameter order or MODE lever");
        const auto* caption=part.caption?part.caption:spec.controls[i].label;
        require(std::string(caption)==legends[i] && part.area.getWidth()>=32 && part.area.getHeight()>=36,
                "Multi Comp needs readable short legends and room for each control");
    }
    const auto comp=face.controls[0].area,gain=face.controls[1].area;
    const auto sens=face.controls[2].area,mode=face.controls[3].area,bal=face.controls[4].area;
    require(comp.getBottom()==gain.getBottom() && comp.getRight()<=face.led.getX() && face.led.getRight()<=gain.getX()
            && std::min(comp.getWidth(),gain.getWidth())>std::max(sens.getWidth(),bal.getWidth())
            && std::min(comp.getHeight(),gain.getHeight())>std::max(sens.getHeight(),bal.getHeight())
            && comp.getBottom()<std::min({sens.getY(),mode.getY(),bal.getY()}),
            "Multi Comp needs a larger COMP / GAIN row above the trim controls");
    require(sens.getBottom()==mode.getBottom() && mode.getBottom()==bal.getBottom()
            && sens.getRight()<=mode.getX() && mode.getRight()<=bal.getX()
            && std::abs(sens.getCentreX()+bal.getCentreX()-2*mode.getCentreX())<=2,
            "Multi Comp SENS / MODE / BAL legends must share a row with MODE in the middle");
    require(face.name.getY()>mode.getBottom() && face.name.getBottom()<=face.art.getY()
            && face.name.getWidth()*5>=face.body.getWidth()*4 && face.name.getHeight()>=24
            && std::abs(face.name.getCentreX()-face.body.getCentreX())<=1,
            "Multi Comp needs a full-width, centred logo between its controls and artwork");
}

inline void checkEffectLettering() {
    using namespace spectralforge;
    std::set<const juce::Path*> printsSeen;
    const auto check=[&](const char* name) {
        const auto* path=effectLettering::lookup(juce::String::fromUTF8(name));
        if(!path || path->getBounds().isEmpty())
            throw std::runtime_error(std::string("Missing effect lettering for ")+name);
        printsSeen.insert(path);
    };
    for(int model=1;model<=51;++model)
        if(model!=42 && model!=43)check(pedalMenuName(model)); // brush ideograms and Power Wah
    for(const auto& spec:postNativeModels)check(spec.name);
    for(int family:{10,1,2})for(int model=0;model<effectSelectableCount(family);++model)
        if(family!=2 || (model!=1 && model!=3))check(effectFamilyMenuName(family,model));
    require(printsSeen.size()==std::size(effectLettering::prints),"Unused or duplicate nameplate artwork");
}

inline void checkMotifs() {
    checkEffectLettering();
    using namespace spectralforge::pedalStudio;
    checkArrangements();
    checkMultiComp();
    const auto* empty=design(0).motif;
    require(!empty || !*empty,"Empty PRE slot acquired a pedal illustration");
    Artwork artwork;
    require(artwork.deck.isValid(),"Missing PRE board artwork");
    using Mask=std::bitset<32*32>;
    std::set<std::string> motifs;
    std::set<std::pair<int,int>> sizes;
    std::set<juce::String> switches;
    std::set<juce::String> physicalLayouts;
    std::set<Shape> shapes;
    std::set<Actuator> actuators;
    std::vector<Mask> masks;
    for(int model=1;model<spectralforge::pedalModelCount;++model) {
        const auto& d=design(model);
        if(!d.motif || !*d.motif || !motifs.emplace(d.motif).second)
            throw std::runtime_error("Missing or reused PRE motif for model "+std::to_string(model));
        if(model==19)require(d.sheet==Sheet::mammoth && std::string(d.motif)=="woolly mammoth","Mammoth Wool lost the mammoth print");
        if(model==46)require(juce::String(spectralforge::pedalMenuName(model))=="7th One","Unexpected front-panel EQ name");
        if(model==42)require(std::string(d.motif)=="tiger","XXXIII lost the tiger print");
        if(model==43)require(std::string(d.motif)=="cthulhu","Power Wah lost its Cthulhu print");
        const auto physical=layout(model);
        const juce::Rectangle<int> cell(0,0,(model==43 || model==51)?310:200,treadle(model)?530:242);
        require(cell.contains(physical.body),"PRE casting has the wrong footprint");
        if(treadle(model))require(naturalAspect(model,physical.body),"Unnatural treadle proportions");
        std::vector<Bounds> parts;
        const auto place=[&](Bounds r){
            if(r.isEmpty() || !physical.body.contains(r))
                throw std::runtime_error("Part outside PRE casting "+std::to_string(model));
            for(const auto other:parts)if(other.intersects(r))
                throw std::runtime_error("Overlapping parts in PRE casting "+std::to_string(model));
            parts.push_back(r);
        };
        for(const auto part:{physical.art,physical.name,physical.foot,physical.led})place(part);
        if(model==51)for(bool compact:{false,true}) {
            const auto plate=layout(51,compact);
            const auto shoe=plate.controls[0].area,encoder=plate.controls[1].area,mode=plate.controls[2].area;
            require(plate.body==layout(43,compact).body && shoe.getHeight()*10>plate.body.getHeight()*9
                    && shoe.getWidth()*2>=plate.body.getWidth() && shoe.getRight()<encoder.getX(),
                    "Red Arc must have a full-length left treadle");
            require(mode.getBottom()<=encoder.getY() && mode.getCentreX()==encoder.getCentreX()
                    && plate.foot.getCentreX()>encoder.getCentreX() && plate.led.getBottom()<=plate.foot.getY(),
                    "Red Arc selector, toggle or footswitch misplaced");
        }
        if(model==15) {
            // The envelope model has a compact 73 by 129 mm case. Its
            // hinged pad toggles bypass rather than sweeping a filter.
            const auto body=physical.body,pad=physical.foot;
            require(physical.actuator==Actuator::pad && body.getHeight()>=220
                    && std::abs(double(body.getHeight())/body.getWidth()-129./73.)<.08
                    && pad.getWidth()*5>=4*body.getWidth() && pad.getHeight()*4>=body.getHeight()
                    && pad.getY()>body.getCentreY(),"Dynamic Wah lost its compact hinged pad");
            int left=body.getX();
            for(int k=0;k<4;++k) {
                const auto& knob=physical.controls[size_t(k)];
                require(knob.kind==ControlType::dial && knob.area.getX()>=left
                        && knob.area.getBottom()<=body.getCentreY(),"Dynamic Wah lost its four top dials");
                left=knob.area.getRight();
            }
            require(physical.controls[3].area.getY()<physical.controls[2].area.getY(),
                    "Dynamic Wah MODE should sit higher than SENS");
        }
        if(model==30 || model==47)for(bool compact:{false,true}) {
            const auto wah=layout(model,compact);
            const auto& controls=wah.controls;
            const auto pad=controls[0].area,range=controls[1].area,q=controls[2].area;
            require(controls[0].kind==ControlType::tread
                    && std::abs(pad.getCentreX()-wah.body.getCentreX())<=2
                    && pad.getWidth()>=(compact?76:135) && pad.getHeight()>=(compact?170:410),
                    "Manual Wah and Q 535 need a centred, full-length rocker");
            require(wah.actuator==Actuator::toe && wah.foot.getBottom()<=pad.getY()
                    && wah.foot.contains(wah.body.getCentreX(),wah.foot.getCentreY()),
                    "Wah bypass should remain accessible at the toe");
            require(controls[1].kind==ControlType::dial && controls[2].kind==ControlType::dial
                    && range.getX()>=pad.getRight() && q.getRight()<=pad.getX(),
                    "Wah needs RANGE on the right and Q on the left");
            if(model==47) {
                const auto volume=controls[3].area,boost=controls[4].area;
                require(controls[3].kind==ControlType::dial && controls[4].kind==ControlType::stomp
                        && volume.getRight()<=pad.getX() && volume.getBottom()<=q.getY()
                        && boost.getX()>=pad.getRight() && range.getCentreY()<pad.getCentreY()
                        && boost.getCentreY()>pad.getCentreY(),"Q 535 side controls lost their positions");
            }
        }
        if(model==43) {
            const auto rocker=physical.controls[0].area;
            const auto wah=physical.controls[2].area,boost=physical.controls[3].area;
            require(std::abs(rocker.getCentreX()-physical.body.getCentreX())<=2
                    && rocker.getWidth()*100>=65*physical.body.getWidth()
                    && rocker.getHeight()*100>=78*physical.body.getHeight(),
                    "Power Wah should have a broad, centred, full-length treadle");
            require(boost.getCentreX()<rocker.getX() && wah.getCentreX()>rocker.getRight()
                    && std::min(boost.getCentreY(),wah.getCentreY())>physical.body.getBottom()-physical.body.getHeight()/4,
                    "Power Wah needs BOOST on the left and WAH on the right of the heel");
            for(bool compact:{false,true}) {
                const auto controls=layout(43,compact).controls;
                require(controls[2].kind==ControlType::stomp && controls[3].kind==ControlType::stomp,
                        "Power Wah needs two independent footswitches in both sizes");
            }
        }
        // Distinguish physical designs without relying on names, paint or art.
        auto key=physical.body.toString()+"|"+physical.foot.toString();
        for(int i=0;i<frontCount(model);++i) {
            const auto& control=physical.controls[size_t(i)];
            place(control.area);
            key+="|"+control.area.toString();
            if(model==31 || model==46)require(control.kind==ControlType::slide,"Graphic EQ lost a band fader");
            if(i==0 && treadle(model))require(control.kind==ControlType::tread,"Foot position is not the active treadle");
            if(i==(model==45?6:secondarySwitch(model)))
                require(control.kind==ControlType::stomp,"Secondary footswitch was replaced with a knob");
        }
        if(!physicalLayouts.insert(key).second)
            throw std::runtime_error("Reused PRE casting and control layout for model "+std::to_string(model));
        sizes.emplace(physical.body.getWidth(),physical.body.getHeight());
        switches.emplace(physical.foot.toString());
        shapes.insert(physical.shape);
        actuators.insert(physical.actuator);
        const auto stamp=artwork.engraving(model);
        if(!stamp.isValid() || stamp.getWidth()!=d.right-d.left || stamp.getHeight()!=d.bottom-d.top)
            throw std::runtime_error("Missing or clipped PRE artwork for model "+std::to_string(model));
        if(model==17) {
            // Check the finished plate. The selector thumbnail alone cannot
            // tell us if the serpent still surrounds all of the hardware.
            const auto& plate=artwork.face(model).plate;
            const Artwork::Pixels face(plate,Artwork::Pixels::readOnly);
            const float scale=float(face.width)/200.f;
            const auto centre=physical.body.toFloat().withTrimmedBottom(4.f).getCentre();
            std::array<int,8> rim{};
            int inner=0;
            for(int y=0;y<face.height;++y)for(int x=0;x<face.width;++x) {
                const auto ink=face.getPixelColour(x,y);
                if(ink.getGreen()<135 || ink.getRed()<185)continue;
                const float dx=(float(x)+.5f)/scale-centre.x,dy=(float(y)+.5f)/scale-centre.y;
                const float radius=std::sqrt(dx*dx+dy*dy);
                if(radius<48.f)++inner;
                if(radius>=65.f && radius<=90.f) {
                    const float turn=std::atan2(dy,dx)/juce::MathConstants<float>::pi;
                    ++rim[size_t(juce::jlimit(0,7,int((turn+1.f)*4.f)))];
                }
            }
            require(*std::min_element(rim.begin(),rim.end())>100 && inner<100,
                    "Full Circle must keep the gold print on the rim and the control field clear");
        }
        // Ignore pigment, case colour and source resolution. A recoloured
        // illustration still has the same ink silhouette.
        const juce::Image::BitmapData pixels(stamp,juce::Image::BitmapData::readOnly);
        Mask mask;
        for(int y=0;y<32;++y)for(int x=0;x<32;++x)
            mask[size_t(y*32+x)]=pixels.getPixelColour((2*x+1)*pixels.width/64,(2*y+1)*pixels.height/64).getAlpha()>64;
        // Allow one grid row's worth of edge and antialiasing differences.
        if(mask.count()<32 || mask.size()-mask.count()<32)
            throw std::runtime_error("Blank PRE illustration for model "+std::to_string(model));
        for(size_t i=0;i<masks.size();++i)if((mask^masks[i]).count()<32)
            throw std::runtime_error("PRE models "+std::to_string(i+1)+" and "+std::to_string(model)+" repeat a silhouette");
        masks.push_back(mask);
    }
    require(shapes.size()>5 && sizes.size()>5 && switches.size()>5 && actuators.size()>1,
            "PRE no longer has distinct case shapes, sizes and switches");
}

// Compare the component that carries the print, without child labels or
// selectors. Always use the same software renderer, with no golden image.
using FacePixels=std::vector<juce::Colour>;
inline FacePixels facePixels(juce::Component& surface,juce::Rectangle<int> area) {
    require(surface.isShowing() && !area.isEmpty() && surface.getLocalBounds().contains(area),
            "PRE artwork is outside the current workspace");
    juce::Image image(juce::Image::RGB,area.getWidth(),area.getHeight(),true,juce::SoftwareImageType{});
    {juce::Graphics g(image);g.setOrigin(-area.getX(),-area.getY());surface.paint(g);}
    const juce::Image::BitmapData pixels(image,juce::Image::BitmapData::readOnly);
    FacePixels result;
    int lo=255,hi=0;
    // Use equal sample counts across different sizes and aspect ratios.
    for(int y=0;y<32;++y)for(int x=0;x<32;++x) {
        const auto colour=pixels.getPixelColour((2*x+1)*pixels.width/64,(2*y+1)*pixels.height/64);
        result.push_back(colour);
        const int luma=(colour.getRed()+2*colour.getGreen()+colour.getBlue())/4;
        lo=std::min(lo,luma);hi=std::max(hi,luma);
    }
    require(hi-lo>=20,"PRE illustration has no visible detail");
    return result;
}
inline bool sameFace(const FacePixels& a,const FacePixels& b) {
    if(a.size()!=b.size())return false;
    // Ignore isolated edge noise when the same illustration moves columns.
    size_t changed=0;
    for(size_t i=0;i<a.size();++i) {
        const int delta=std::abs(a[i].getRed()-b[i].getRed())+std::abs(a[i].getGreen()-b[i].getGreen())
                       +std::abs(a[i].getBlue()-b[i].getBlue());
        if(delta>12 && ++changed>a.size()/100)return false;
    }
    return true;
}
inline juce::Rectangle<int> secondArtworkArea(PedalBoardPanel& board) {
    const auto grip=board.dragHandleBounds(1);
    if(!board.isStudio())return {grip.getX()+10,54,56,42};
    return grip;
}
inline void checkBareSwitch(juce::Button& button) {
    // Bare metal hardware must not paint a rectangular patch over the finish.
    juce::Image layer(juce::Image::ARGB,button.getWidth(),button.getHeight(),true,juce::SoftwareImageType{});
    {juce::Graphics g(layer);button.paintEntireComponent(g,true);}
    for(int y:{0,button.getHeight()-1})for(int x:{0,button.getWidth()-1})
        require(layer.getPixelAt(x,y).getAlpha()==0,"PRE footswitch paints a mismatched background");
    require(layer.getPixelAt(button.getWidth()/2,button.getHeight()/2).getAlpha()>0,
            "PRE footswitch hardware missing");
}

inline std::vector<juce::Slider*> checkPhysicalCard(PedalBoardPanel& board,int position,int owner,int model) {
    const auto check=[&](bool ok,const char* message){
        if(!ok)throw std::runtime_error("PRE model "+std::to_string(model)+" in slot "+std::to_string(position+1)+": "+message);
    };
    const auto cell=board.studioSlotBounds(position),face=board.studioFaceBounds(position);
    const auto grip=board.dragHandleBounds(position);
    const bool compact=treadle(model) && cell.getHeight()==spectralforge::pedalStudio::shell(position).getHeight();
    const auto physical=spectralforge::pedalStudio::layout(model,compact);
    const auto projected=[&](juce::Rectangle<int> part){return spectralforge::pedalStudio::project(cell,part,model);};
    check(board.isStudio() && board.getLocalBounds().contains(cell) && cell.contains(face),"case outside its slot");
    check(face==projected(physical.body) && grip==projected(physical.art),"case or illustration does not match the model");
    if(treadle(model) && !compact)check(naturalAspect(model,face),"rocker is stretched or squashed");
    check(face.contains(grip) && board.getComponentAt(grip.getCentre())==&board,"drag grip missing or blocked");
    const auto suffix=juce::String(position);
    auto* selector=dynamic_cast<PedalSelector*>(board.findChildWithID("boardModelAt"+suffix));
    auto* power=dynamic_cast<juce::Button*>(board.findChildWithID("boardBypassAt"+suffix));
    check(selector && selector->getSelectedId()==model+1 && power,"model or switch missing");
    auto* replace=dynamic_cast<juce::Button*>(board.findChildWithID("boardReplaceAt"+suffix));
    check(replace && replace->isShowing() && replace->isEnabled() && replace->getButtonText()=="REPLACE",
          "model replacement unavailable");
    const auto action=replace->getBounds();
    check(action.getWidth()>=60 && action.getHeight()>=22 && action.getY()>=cell.getBottom()
          && board.getLocalBounds().contains(action) && board.getComponentAt(action.getCentre())==replace,
          "replace action covers a pedal or cannot be clicked");
    for(auto* child:board.getChildren())if(child!=replace && child->isVisible())
        check(!child->getBounds().intersects(action),"replace action overlaps another control");
    std::vector<juce::Rectangle<int>> occupied{grip};
    const auto checkControl=[&](juce::Component& control){
        const auto r=control.getBounds();
        check(control.isVisible() && !r.isEmpty() && face.contains(r),"control outside case");
        for(const auto other:occupied)check(!r.intersects(other),"control overlaps another control or drag grip");
        occupied.push_back(r);
        auto* hit=board.getComponentAt(r.getCentre());
        check(!control.isEnabled() || hit==&control || control.isParentOf(hit),"blocked control");
    };
    checkControl(*selector);checkControl(*power);
    check(selector->getBounds()==projected(physical.name) && power->getBounds()==projected(physical.foot),
          "selector or switch is detached from the casting");
    if(model==2 || model==3)checkBareSwitch(*power);
    const auto& spec=spectralforge::pedalModel(model);
    const auto indices=frontParameters(model);
    std::vector<juce::Slider*> controls;
    for(int k=0;k<spec.controlCount;++k) {
        const auto id=spectralforge::pedalControlID(owner,model,k);
        juce::Slider* slider=nullptr;
        for(auto* child:board.getChildren())if(child->isVisible() && child->getComponentID()==id) {
            check(!slider,"duplicate parameter");
            slider=dynamic_cast<juce::Slider*>(child);
        }
        const auto match=std::find(indices.begin(),indices.end(),k);
        check((slider!=nullptr)==(match!=indices.end()),"wrong parameter on the front panel");
        if(!slider)continue;
        checkControl(*slider);
        const auto place=size_t(match-indices.begin());
        check(slider->getBounds()==projected(physical.controls[place].area),"live control lost its physical placement");
        for(auto* child:board.getChildren())if(auto* caption=dynamic_cast<juce::Label*>(child);
            caption && caption->isVisible() && caption->getBounds().intersects(slider->getBounds()))
            check(!caption->hitTest(1,1),"caption intercepts the editable readout");
        check(slider->isEnabled()==spec.controls[size_t(k)].connected,"parameter availability changed");
        if(k==0 && treadle(model))check(slider->getHeight()>=(compact?110:180),"treadle cannot be swept along the rocker");
        controls.push_back(slider);
    }
    check(int(controls.size())==frontCount(model),"wrong number of live controls");
    return controls;
}

inline void exerciseHardware(ChimeraProcessor& p,PedalBoardPanel& board,int owner,int model,int index,bool dial=false) {
    // The supplemental foot is a switch on its own parameter bank, separate
    // from the bypass. The rocker uses the original continuous position ID.
    const bool sweep=index==0 && !dial;
    const auto id=spectralforge::pedalControlID(owner,model,index);
    auto* parameter=p.parameters().getParameter(id);
    auto* slider=find<juce::Slider>(board,id);
    require(parameter && slider && slider->isShowing() && slider->isEnabled(),"Missing Studio control");
    auto& control=static_cast<juce::Component&>(*slider);
    const auto start=control.getLocalBounds().toFloat().getCentre();
    require(board.getComponentAt(control.getPosition()+start.roundToInt())==slider,"Studio control cannot receive a click");
    // Turn one fifth of the full travel so the six-position range moves one step.
    const auto end=dial?start.translated(0.f,-.2f*float(slider->getMouseDragSensitivity()))
                        :sweep?start.translated(0.f,-std::min(60.f,.35f*float(control.getHeight()))):start;
    const auto now=juce::Time::getCurrentTime();
    const auto event=[&](juce::Point<float> point,bool down){
        return juce::MouseEvent(juce::Desktop::getInstance().getMainMouseSource(),point,
            juce::ModifierKeys(down?juce::ModifierKeys::leftButtonModifier:0),1,0,0,0,0,
            &control,&control,now,start,now,1,point!=start);
    };
    struct Gesture final:juce::AudioProcessorParameter::Listener {
        int begins{},ends{};
        void parameterValueChanged(int,float) override {}
        void parameterGestureChanged(int,bool begin) override {if(begin)++begins;else ++ends;}
    } gesture;
    auto expected=signalPathTests::values(p);
    const auto parameterIndex=size_t(parameter->getParameterIndex());
    const float initial=expected[parameterIndex];
    parameter->addListener(&gesture);
    control.mouseDown(event(start,true));
    if(sweep || dial)control.mouseDrag(event(end,true));
    control.mouseUp(event(end,false));
    parameter->removeListener(&gesture);
    require(gesture.begins==1 && gesture.ends==1,"One action must emit one balanced host gesture");
    const auto edited=parameter->getValue();
    require((sweep || dial)?edited>initial:edited==1.f-initial,"Rocker, dial or secondary footswitch failed");
    if(dial && model==47 && index==1)
        require(std::abs(edited-initial-.2f)<.001f,"Q 535 range skipped a detent");
    expected[parameterIndex]=edited;
    require(signalPathTests::values(p)==expected,"Studio control edited the bypass or another bank");
    parameter->setValueNotifyingHost(initial);
}
inline void exerciseWahControls(ChimeraProcessor& p,PedalBoardPanel& board,int position,int owner,int model) {
    if(model!=15 && model!=30 && model!=47)return;
    const int first=model==15?0:1,last=model==47?3:2;
    for(int k=first;k<=last;++k)exerciseHardware(p,board,owner,model,k,true);
    auto* button=find<juce::Button>(board,"boardBypassAt"+juce::String(position));
    auto* bypass=p.parameters().getParameter(spectralforge::pedalBypassID(owner,model));
    require(button && bypass,"Wah bypass missing");
    auto expected=signalPathTests::values(p);
    auto& state=expected[size_t(bypass->getParameterIndex())];
    for(int click=0;click<2;++click) {
        signalPathTests::click(*button);
        state=1.f-state;
        require(signalPathTests::values(p)==expected,"Wah bypass did not toggle its own parameter exclusively");
    }
}
inline void checkAllFaces(ChimeraProcessor& p,PedalBoardPanel& board) {
    // Replace the model in a single slot. Different positions, page numbers
    // or background texture must never make two identical designs pass.
    auto* box=find<PedalSelector>(board,"boardModelAt1");
    require(box && box->isShowing(),"Cannot exercise the PRE model chooser");
    const std::string view=board.isStudio()?"Studio":"Mixer";
    const int owner=p.pedalBoardState().order[1];
    std::set<juce::String> layouts;
    std::vector<FacePixels> faces;
    for(int model=1;model<spectralforge::pedalModelCount;++model) {
        require(box->selectMenuResult(model+1) && box->getSelectedId()==model+1,"PRE model selection failed");
        const auto area=secondArtworkArea(board);
        FacePixels pixels;
        if(board.isStudio()) {
            const auto controls=checkPhysicalCard(board,1,owner,model);
            exerciseWahControls(p,board,1,owner,model);
            if(model==15)require(controls.size()==4 && !controls[3]->isEnabled(),"Dynamic Wah MODE changed");
            if(treadle(model))exerciseHardware(p,board,owner,model,0);
            if(model==43)exerciseHardware(p,board,owner,model,2);
            if(model==51) {
                exerciseHardware(p,board,owner,model,1,true);
                exerciseHardware(p,board,owner,model,2);
            }
            if(treadle(model)) {
                // The print is on the moving rubber, not the metal drag tab.
                // Sample the centre to exclude chrome edges and the readout.
                const auto pad=controls[0]->getLocalBounds();
                pixels=facePixels(*controls[0],pad.reduced(pad.getWidth()/4,pad.getHeight()/6));
                if(model==43) {
                    const auto bright=std::count_if(pixels.begin(),pixels.end(),[](juce::Colour c){
                        return c.getGreen()>125;
                    });
                    require(bright>=32 && bright<950,"Power Wah treadle has no contrasting Cthulhu print");
                }
            }
            if(const int k=secondarySwitch(model);k>=0)exerciseHardware(p,board,owner,model,k);
            if(controls.size()==3 && !treadle(model)) {
                juce::String key;
                for(auto* c:controls)key+=c->getBounds().toString()+"|";
                layouts.insert(key);
            }
        }
        for(auto* child:board.getChildren())if(child->isVisible())
            require(!child->getBounds().intersects(area),"A control covers the PRE illustration");
        if(pixels.empty())pixels=facePixels(board,area.reduced(2));
        for(size_t i=0;i<faces.size();++i)if(sameFace(faces[i],pixels))
            throw std::runtime_error(view+" PRE models "+std::to_string(i+1)+" and "+std::to_string(model)+" share a face");
        faces.push_back(pixels);
    }
    if(board.isStudio())require(layouts.size()>1,"Every three-knob pedal still uses the same physical layout");
    std::cout<<"PASS PRE "<<view<<" artwork: "<<faces.size()<<" distinct illustrated faces in the same slot\n";
}
inline void checkTreadleRoute(ChimeraProcessor& p) {
    const auto state=p.pedalBoardState();
    const auto graph=spectralforge::signalPath::read(p);
    const auto id=[&](int position){return "pre.owner"+juce::String(state.order[size_t(position)]);};
    using signalPathTests::edge;
    require(std::count_if(graph.nodes.begin(),graph.nodes.end(),[](const auto& n){return n.id.startsWith("pre.owner");})
            ==spectralforge::pedalBoardCapacity,"One physical pedal no longer maps to one signal position");
    for(int i=0;i<spectralforge::pedalBoardCapacity;++i) {
        const auto* node=graph.find(id(i));
        const auto& instance=state.instances[size_t(state.order[size_t(i)])];
        require(node && node->section==i && node->active==(instance.model!=0 && !instance.bypass),
                "Treadle layout displaced or disabled another signal owner");
        const bool input=i==0 || (i==spectralforge::pedalParallelSplit && state.parallel);
        require(edge(graph,input?juce::String("transpose"):id(i-1),id(i)),"Treadle layout changed the signal order");
    }
    if(state.parallel)
        require(edge(graph,id(4),"pre.merge") && edge(graph,id(9),"pre.merge") && !edge(graph,id(4),id(5)),
                "Two-row treadle bridged the parallel paths");
    else require(edge(graph,id(9),"split"),"Serial treadle layout disconnected the last pedal");
}
inline void captureGallery(ChimeraProcessor& p,ChimeraEditor& editor,PedalBoardPanel& board,const juce::File& directory) {
    require(board.isStudio() && board.isShowing(),"PRE gallery requires the full Studio board");
    const auto order=p.pedalBoardState().order;
    constexpr int slots=spectralforge::pedalBoardCapacity;
    for(int first=1;first<spectralforge::pedalModelCount;first+=slots) {
        const auto modelAt=[&](int i){return first+i<spectralforge::pedalModelCount?first+i:0;};
        for(int i=0;i<slots;++i)p.setPedalModel(order[size_t(i)],modelAt(i));
        for(int i=0;i<slots;++i) {
            const auto model=modelAt(i);
            auto* box=find<PedalSelector>(board,"boardModelAt"+juce::String(i));
            const bool covered=!model && treadle(modelAt(opposite(i)));
            require(box && dispatchUntilNative([&]{
                return box->isShowing()!=covered && (covered || box->getSelectedId()==model+1);
            }),"PRE gallery still shows the previous model");
            if(!covered)require(box->getText()==spectralforge::pedalMenuName(model),"Visible pedal selector uses original hardware names");
        }
        signalPathTests::capture(editor,directory,"PRE-models-"+juce::String(first).paddedLeft('0',2));
    }
}
// Reduction lamps and VU windows must follow the signal: still at rest, moving
// under compression, and back after the pedal is switched off.
inline void checkReductionMeters(ChimeraProcessor& p,ChimeraEditor& editor,PedalBoardPanel& board,const juce::File& directory) {
    using namespace spectralforge::pedalStudio;
    require(drivePanels::reductionSteps(0)==0 && drivePanels::reductionSteps(5.1f)==5 && drivePanels::reductionSteps(30)==10
            && drivePanels::reductionAngle(0)>drivePanels::reductionAngle(1) && drivePanels::reductionAngle(1)>drivePanels::reductionAngle(20),
            "Pedal reduction scale is not monotonic");
    const auto order=p.pedalBoardState().order;constexpr std::array<int,3> models{6,9,10};
    for(int i=0;i<spectralforge::pedalBoardCapacity;++i)p.setPedalModel(order[size_t(i)],i<int(models.size())?models[size_t(i)]:0);
    for(size_t i=0;i<models.size();++i)set(p,spectralforge::pedalBypassID(order[i],models[i]),0);
    const auto key=[&](size_t i){return drivePanels::reductionKey(models[i],p.pedalCompressorReduction(order[i]));};
    const auto picture=[&](size_t i) {
        const auto area=project(board.studioSlotBounds(int(i)),drivePanels::reductionArea(models[i]),models[i]);
        juce::Image image(juce::Image::RGB,area.getWidth(),area.getHeight(),true,juce::SoftwareImageType{});
        juce::Graphics g(image);g.setOrigin(-area.getX(),-area.getY());board.paint(g);return image;
    };
    const auto differs=[](const juce::Image& a,const juce::Image& b) {
        int count=0;
        for(int y=0;y<a.getHeight();++y)for(int x=0;x<a.getWidth();++x)count+=a.getPixelAt(x,y)!=b.getPixelAt(x,y);
        return count;
    };
    juce::AudioBuffer<float> b(2,256);juce::MidiBuffer midi;long n=0;
    const auto play=[&](float amplitude,int blocks) {
        for(int k=0;k<blocks;++k) {
            for(int i=0;i<256;++i,++n){const float x=amplitude*float(std::sin(2*juce::MathConstants<double>::pi*110*double(n)/48000));b.setSample(0,i,x);b.setSample(1,i,x);}
            p.processBlock(b,midi);
        }
    };
    require(dispatchUntilNative([&]{for(int i=0;i<3;++i)if(find<PedalSelector>(board,"boardModelAt"+juce::String(i))->getSelectedId()!=models[size_t(i)]+1)return false;return true;}),
            "Reduction meter pedals did not appear");
    play(0,400);settle(150);
    std::array<juce::Image,3> rest;std::array<int,3> restKey{};
    for(size_t i=0;i<3;++i){rest[i]=picture(i);restKey[i]=key(i);require(restKey[i]==drivePanels::reductionKey(models[i],0),"Pedal reports reduction in silence");}
    play(.9f,400);settle(150);
    for(size_t i=0;i<3;++i) {
        std::cout<<"PRE reduction meter model "<<models[i]<<": "<<p.pedalCompressorReduction(order[i])<<" dB, "<<differs(rest[i],picture(i))<<" pixels moved\n";
        require(key(i)!=restKey[i] && differs(rest[i],picture(i))>3,"Pedal reduction meter does not move with the signal");
    }
    signalPathTests::capture(editor,directory,"PRE-reduction-meters");
    for(size_t i=0;i<3;++i)set(p,spectralforge::pedalBypassID(order[i],models[i]),1);
    play(.9f,400);settle(150);
    for(size_t i=0;i<3;++i)require(key(i)==restKey[i] && differs(rest[i],picture(i))==0,"Bypassed pedal still shows reduction");
    std::cout<<"PASS PRE reduction meters follow the signal\n";
}
inline void run(const juce::File& directory) {
    checkMotifs();
    signalPathTests::Writes writes;
    auto processor=std::make_unique<ChimeraProcessor>();auto& p=*processor;
    p.prepareToPlay(48000,256);set(p,"mode",2);set(p,"temposync",0);
    constexpr std::array<int,spectralforge::pedalBoardCapacity> models{6,1,27,35,46,8,4,31,20,33};
    for(int owner=0;owner<int(models.size());++owner)p.setPedalModel(owner,models[size_t(owner)]);
    auto window=std::make_unique<ChimeraEditor>(p);auto& editor=*window;
    editor.addToDesktop(juce::ComponentPeer::windowIsTemporary);
    editor.setVisible(true);editor.setTopLeftPosition(10,10);editor.toFront(true);settle(100);
    auto* canvas=editorSurface(editor);
    auto* viewport=find<spectralforge::ui::AccessibleViewport>(editor,"editorViewport");
    auto* strip=find<SignalPathView>(editor,"signalPathStrip");
    require(canvas && viewport && strip,"PRE editor surface or navigation missing");
    auto* board=dynamic_cast<PedalBoardPanel*>(canvas->findChildWithID("universalPedalBoard"));
    auto* mixer=dynamic_cast<juce::Button*>(canvas->findChildWithID("preMixer"));
    require(board && mixer && !board->isShowing() && editor.isStudio() && mixer->isShowing(),
            "Fresh CAB did not open in the studio with the mixer action");
    const auto reachable=[&](juce::Component* control){
        require(control && control->isShowing() && control->isEnabled(),"PRE studio control missing or disabled");
        smallScreenTests::reachable(editor,*viewport,*control);
    };
    const auto button=[&](const juce::String& id)->juce::Button&{
        auto* b=find<juce::Button>(*canvas,id);reachable(b);return *b;
    };
    const auto press=[&](const juce::String& id){signalPathTests::click(button(id));};
    const auto checkCards=[&](int mixerStart=0){
        const auto state=p.pedalBoardState();
        const bool studio=board->isStudio();
        Models current{};
        for(size_t i=0;i<current.size();++i)current[i]=state.instances[size_t(state.order[i])].model;
        const auto bays=spectralforge::pedalStudio::arrange(current);
        checkGrid(current,bays,-1);
        const auto mixerOnly=[&](const juce::String& id){
            if(!studio)button(id);
            else if(auto* control=board->findChildWithID(id))
                require(!control->isShowing(),"Studio still shows a five-slot page or jump button");
        };
        mixerOnly("boardPage1");mixerOnly("boardPage2");
        for(int i=0;i<spectralforge::pedalBoardCapacity;++i) {
            const int owner=state.order[size_t(i)],model=state.instances[size_t(owner)].model;
            const auto slot=bays[size_t(i)];
            const bool covered=slot.isEmpty();
            const bool visible=!covered && (studio || (i>=mixerStart && i<mixerStart+5));
            const auto suffix=juce::String(i);
            const auto cell=board->studioSlotBounds(i);
            if(studio)require(cell==slot,"Studio does not fit the fixed two-by-five grid");
            auto* selector=dynamic_cast<PedalSelector*>(board->findChildWithID("boardModelAt"+suffix));
            require(selector && selector->isShowing()==visible,"PRE does not expose the correct set of model selectors");
            auto* replace=board->findChildWithID("boardReplaceAt"+suffix);
            require(replace && replace->isShowing()==(studio && visible && model>0),
                    "Replace must be available only under occupied Studio pedals");
            if(replace->isShowing())reachable(replace);
            if(covered) {
                auto* jump=board->findChildWithID("boardJump"+suffix);
                require(!selector->isEnabled() && jump && !jump->isEnabled() && jump->isShowing()==!studio,
                        "A reserved cell can be selected or targeted from the mixer");
                for(const auto* prefix:{"boardBypassAt","boardDetailAt","boardCopyAt","boardRemoveAt"}) {
                    auto* action=board->findChildWithID(prefix+suffix);
                    require(action && !action->isShowing(),"Covered cell exposes actions behind the rocker");
                }
                if(studio)require(board->dragHandleBounds(i).isEmpty() && board->studioFaceBounds(i).isEmpty(),
                                  "Covered slot has a phantom grip or case");
                continue;
            }
            mixerOnly("boardJump"+suffix);
            if(!visible)continue;
            reachable(selector);
            require(selector->getSelectedId()==1+model,"PRE selector is bound to the wrong owner");
            if(!model)continue;
            button("boardBypassAt"+suffix);
            auto& detail=button("boardDetailAt"+suffix);
            if(!studio)continue;
            require(board->getLocalBounds().contains(detail.getBounds()),"Studio detail action outside the board");
            for(int j=0;j<spectralforge::pedalBoardCapacity;++j) {
                const auto other=board->studioSlotBounds(j);
                require(i==j || !cell.intersects(other),"Studio layout hides another pedal under a treadle");
                require(!other.intersects(detail.getBounds()),"Studio detail action covers a pedal");
                if(j<i && i/5==j/5)require(other.isEmpty() || cell.getRight()<=other.getX(),"Pedals do not run from right to left inside a path");
            }
            for(auto* control:checkPhysicalCard(*board,i,owner,model))if(control->isEnabled())reachable(control);
        }
    };
    const auto before=signalPathTests::values(p);p.addListener(&writes);
    auto* input=signalPathTests::named<juce::Slider>(*canvas,"Input gain");
    auto* output=signalPathTests::named<juce::Slider>(*canvas,"Output gain");
    auto* callback=canvas->findChildWithID("callbackLoad");
    press("preMixer");
    auto* console=nativeUITests::dialog("rigMixer");
    require(console && editor.isStudio() && !board->isShowing(),"MIXER changed layout or failed to open");
    for(const auto* key:{"input","output","rigFader1","rigFader2","rigFader3","roomSend1","mute1","solo2","polarity3"})
        require(find<juce::Component>(*console,"mixer."+juce::String(key))!=nullptr,"Mixer channel control missing");
    console->closeButtonPressed();settle(80);
    require(!nativeUITests::dialog("rigMixer") && editor.isStudio() && signalPathTests::values(p)==before,
            "Mixer dismissal changed layout or project");
    // A fresh editor can visit the compact board before any studio artwork
    // has been drawn. Its thumbnail must already match the later Mixer view.
    selectStudioView(editor,!editor.isStudio());settle(60);press("path.pre");
    require(!board->isStudio(),"First PRE visit did not respect Mixer selection");
    const auto thumbnail=facePixels(*board,secondArtworkArea(*board));
    selectStudioView(editor,!editor.isStudio());settle(60);
    // All stages use the same real navigation, gain controls and mixer switch.
    const auto stripBounds=strip->getBoundsInParent();
    for(const auto* stage:signalPathTests::compactStages) {
        const juce::String id(stage);press("path."+id);
        require(editor.isStudio() && strip->getBoundsInParent()==stripBounds,"A stage lost the shared studio strip");
        signalPathTests::compactDestination(editor,*strip,id,"studio");
        reachable(input);reachable(output);reachable(mixer);
        button("tunerOpen");button("signalPathExpand");
        for(const auto* meterID:{"studioInputMeter","studioOutputMeter"}) {
            auto* meter=canvas->findChildWithID(meterID);
            require(meter && meter->isShowing() && !meter->getWantsKeyboardFocus()
                    && !meter->hitTest(meter->getWidth()/2,meter->getHeight()/2) && editorBoundsReachable(editor,*meter),
                    "Studio meter is clipped or intercepting user input");
        }
        if(id!="pre") {
            button("header.autoSet");button("easyOpen");
            for(const auto* name:{"Routing Mode","Preset","Interface size"})
                reachable(signalPathTests::named<juce::ComboBox>(*canvas,name));
            signalPathTests::capture(editor,directory,"Studio-"+id);
            selectStudioView(editor,false);
            signalPathTests::globalUtilities(editor,*strip);
            selectStudioView(editor,true);
        }
        require(editor.isStudio() && signalPathTests::pathButton(*strip,id).getToggleState(),
                "Mixer round trip left the selected studio stage");
    }
    for(bool studio:{true,false}) {
        selectStudioView(editor,studio);
        press("path.pre");press("path.tone.eq");
        auto* tone=find<spectralforge::GraphicalEQPanel>(editor,"toneEQ_panel");
        require(tone && tone->isShowing() && tone->isNavigationSelected() && button("path.tone.eq").getToggleState()
                && !button("path.dynamics").getToggleState() && editor.isStudio()==studio,
                "Tone EQ utility failed to open its bank in the current presentation");
        press("path.dynamics");press("commonDynamics.page.gate");press("commonDynamics.gatePost");
        press("path.final.eq");press("path.dynamics");
        auto* panel=find<spectralforge::CommonDynamicsPanel>(editor,"commonDynamics.panel");
        require(panel && panel->isShowing() && panel->selectedPage()==spectralforge::CommonDynamicsPanel::Page::gate
                && panel->selectedGateSide()==1 && !button("path.tone.eq").getToggleState()
                && button("path.dynamics").getToggleState() && editor.isStudio()==studio,
                "DYNAMICS did not restore the selected Gate page and side");
    }
    selectStudioView(editor,true);
    press("path.pre");
    for(int scale:{75,125,150,100}) {
        editor.setSize(1180*scale/100,780*scale/100);settle(30);
        require(board->isStudio() && board->getBounds()==juce::Rectangle<int>(0,56,1180,662)
                && editorBoundsReachable(editor,*board),"PRE did not fill its studio workspace at this scale");
        signalPathTests::compactContract(*strip,2);
        require(signalPathTests::pathButton(*strip,"pre").getToggleState(),"Opening the studio lost PRE selection");
        for(const auto* id:signalPathTests::compactStages)button("path."+juce::String(id));
        button("signalPathExpand");button("preMixer");button("tunerOpen");button("path.tone.eq");
        reachable(input);reachable(output);reachable(signalPathTests::named<juce::Slider>(*canvas,"tempo"));
        for(const auto* text:{"MIDI","TAP"}) {
            juce::Button* control=nullptr;
            for(auto* child:canvas->getChildren())
                if(auto* b=dynamic_cast<juce::Button*>(child);b && b->getButtonText()==text)control=b;
            reachable(control);
        }
        checkCards();
        if(scale==75 || scale==100)signalPathTests::capture(editor,directory,"PRE-studio-serial-"+juce::String(scale));
    }
    const auto original=signalPathTests::values(p);
    for(int attempt=0;attempt<2;++attempt){
        press("boardReplaceAt1");
        require(juce::PopupMenu::dismissAllActiveMenus(),"Replace button failed to open or reopen the model menu");
        settle(80);
        require(signalPathTests::values(p)==original,"Cancelling replacement changed the signal");
    }
    const auto drive=facePixels(*board,board->dragHandleBounds(1));
    press("boardDetailAt7");
    auto* title=find<juce::Label>(*board,"boardDetailTitle");
    require(title && title->isShowing() && title->getText()==spectralforge::pedalMenuName(31),"Studio opened another owner's details");
    selectStudioView(editor,!editor.isStudio());settle(60);
    require(!board->isStudio() && board->getBounds()==juce::Rectangle<int>(20,330,1140,415)
            && callback && callback->isShowing() && title->isShowing(),"Mixer lost PRE details or the regular editor");
    signalPathTests::globalUtilities(editor,*strip);
    selectStudioView(editor,!editor.isStudio());settle(60);
    require(board->isStudio() && !callback->isShowing() && title->isShowing(),"Returning from the mixer lost studio details");
    press("boardDetailClose");checkCards();
    selectStudioView(editor,!editor.isStudio());settle(60);press("boardPage2");checkCards(5);press("boardJump0");checkCards();
    press("commonDynamics.open.compressor");
    auto* dynamics=find(editor,"commonDynamics.panel");
    require(dynamics && dynamics->isShowing() && !board->isShowing(),"PRE mixer could not open the compressor");
    press("path.head");
    require(mixer->isShowing() && !editor.isStudio() && !board->isShowing() && callback->isShowing(),
            "HEAD did not preserve the selected mixer layout");
    press("path.pre");checkCards();
    require(!board->isStudio() && callback->isShowing(),"Switching back to PRE closed the mixer");
    require(sameFace(thumbnail,facePixels(*board,secondArtworkArea(*board))),
            "PRE thumbnail changed after the first Studio visit");
    selectStudioView(editor,!editor.isStudio());settle(60);
    require(board->isStudio() && !callback->isShowing(),"Mixer did not return to the PRE studio");
    require(sameFace(drive,facePixels(*board,board->dragHandleBounds(1))),
            "PRE illustration changed after page, detail or mixer navigation");
    p.removeListener(&writes);
    require(before==signalPathTests::values(p) && writes.changes==0 && writes.gestures==0,
            "PRE navigation, resizing or mixer toggles wrote parameters or gestures");

    // Exercise real attached knobs and footswitches, including after a cross-path swap.
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(1,1,0));
    press("boardBypassAt1");
    require(p.pedalBoardState().instances[1].bypass && button("boardBypassAt1").getButtonText()=="OFF",
            "Studio footswitch did not bypass the drive");
    press("boardBypassAt1");press("boardParallel");set(p,"boardBlend",.4f);settle(50);
    auto* blend=find<juce::Slider>(*board,"boardBlend");reachable(blend);
    require(p.pedalBoardState().parallel && std::abs(blend->getValue()-.4)<.001,"Studio parallel blend lost automation");
    checkCards();signalPathTests::capture(editor,directory,"PRE-studio-parallel");
    const auto order=p.pedalBoardState().order;auto swapped=order;std::swap(swapped[1],swapped[9]);
    const auto target=board->dragHandleBounds(9).getCentre();
    require(pedalMenuTests::dragPedal(*board,1,target)==9 && p.pedalBoardState().order==swapped,
            "Studio drag did not swap exactly two pedals across parallel paths");
    checkCards();
    require(sameFace(drive,facePixels(*board,board->dragHandleBounds(9))),
            "PRE illustration did not follow the model across parallel paths");
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(1,1,0));
    press("boardUndo");
    require(p.pedalBoardState().order==order,"Studio undo did not restore the two paths");
    press("boardSerial");require(!p.pedalBoardState().parallel && !blend->isShowing(),"Serial studio retained the active parallel blend");
    // In series a drag from row two inserts the pedal and shifts the intervening slots.
    auto inserted=order;std::rotate(inserted.begin()+1,inserted.begin()+9,inserted.end());
    require(pedalMenuTests::dragPedal(*board,9,board->dragHandleBounds(1).getCentre())==1
            && p.pedalBoardState().order==inserted,"Serial drag did not insert across the two rows");
    checkCards();press("boardUndo");
    require(p.pedalBoardState().order==order,"Serial row insertion took more than one undo step");

    // A Studio selection cannot silently take an occupied cell from the
    // opposite row, write an uncommitted model to the host, or change lanes.
    const auto choose=[&](int position,int model) {
        const auto initial=p.pedalBoardState();
        auto* box=find<PedalSelector>(*board,"boardModelAt"+juce::String(position));
        require(box && box->isShowing() && box->selectMenuResult(model+1),"Treadle layout hid a model selector");
        const auto after=p.pedalBoardState();
        const int owner=initial.order[size_t(position)];
        require(after.order==initial.order && after.instances[size_t(owner)].model==model,"Treadle displaced its owner");
        for(int j:order)if(j!=owner) {
            const auto& a=initial.instances[size_t(j)];const auto& b=after.instances[size_t(j)];
            require(a.model==b.model && a.bypass==b.bypass && a.controls==b.controls,"Another pedal changed during reflow");
        }
    };
    const auto restore=[&](const Models& requested) {
        const auto initial=p.pedalBoardState();
        require(initial.order==order,"Restore fixture has the wrong order");
        for(size_t i=0;i<order.size();++i) {
            const int owner=order[i];
            if(initial.instances[size_t(owner)].model!=requested[i])p.setPedalModel(owner,requested[i]);
        }
        const auto bays=spectralforge::pedalStudio::arrange(requested);
        require(dispatchUntilNative([&]{
            for(int i=0;i<int(order.size());++i) {
                const int model=requested[size_t(i)];
                auto* box=find<PedalSelector>(*board,"boardModelAt"+juce::String(i));
                const auto target=bays[size_t(i)];
                if(!box || board->studioSlotBounds(i)!=target || box->isShowing()==target.isEmpty())return false;
                if(!target.isEmpty() && box->getSelectedId()!=model+1)return false;
            }
            return true;
        }),"Studio did not reflect the recalled model banks");
        checkCards();checkTreadleRoute(p);
    };
    const auto captureBoard=[&](const char* name) {
        juce::Desktop::setMousePosition({5,5});settle(40);
        signalPathTests::capture(editor,directory,name);
    };
    // < and > move a pedal the way they point: towards slot 10 and slot 1.
    for(const bool right:{false,true}) {
        auto shifted=order;std::swap(shifted[2],shifted[right?1:3]);
        const int from=board->studioSlotBounds(2).getCentreX(),to=board->studioSlotBounds(right?1:3).getCentreX();
        require(right?to>from:to<from,"Neighbouring slots are on the wrong side");
        press(right?"boardRightAt2":"boardLeftAt2");
        require(p.pedalBoardState().order==shifted,"A move button does not match its direction");
        press("boardUndo");require(p.pedalBoardState().order==order,"A move button was not a single undo step");
    }
    require(!find<juce::Button>(*board,"boardRightAt0")->isEnabled() && find<juce::Button>(*board,"boardLeftAt0")->isEnabled(),
            "Slot 1 must only move to the left");
    choose(1,15);checkCards();
    const auto untouched=signalPathTests::values(p);
    auto* occupied=find<PedalSelector>(*board,"boardModelAt1");
    require(occupied && occupied->isShowing(),"Missing occupied selector");
    occupied->selectMenuResult(30+1);
    require(occupied->getSelectedId()==15+1 && signalPathTests::values(p)==untouched,
            "Selecting a wah over an occupied column changed the preset or left a stale name");
    checkCards();
    restore({1,15,17,3,45,26,0,42,46,50});
    choose(1,30);
    smallScreenTests::exerciseControl(p,editor,*viewport,*board,spectralforge::pedalControlID(order[1],30,0));
    press("boardParallel");
    for(int scale:{75,100,125,150}) {
        editor.setSize(1180*scale/100,780*scale/100);settle(30);
        checkCards();checkTreadleRoute(p);
    }
    captureBoard("PRE-studio-single-wah");
    choose(1,43);choose(3,0);choose(8,47);
    checkCards();checkTreadleRoute(p);captureBoard("PRE-studio-dual-wah");
    const auto parallelState=signalPathTests::values(p);
    const auto disc=board->studioFaceBounds(2);
    const auto rim=disc.getCentre().translated(juce::roundToInt(.39f*float(disc.getWidth())),-2);
    auto rimSwap=order;std::swap(rimSwap[2],rimSwap[7]);
    require(pedalMenuTests::dragPedal(*board,2,board->dragHandleBounds(7).getCentre(),nullptr,rim)==7
            && p.pedalBoardState().order==rimSwap,"Full Circle could not be moved by the side of its rim");
    press("boardUndo");checkCards();
    require(signalPathTests::values(p)==parallelState,"Full Circle drag did not undo in one step");
    selectStudioView(editor,!editor.isStudio());settle(60);press("boardPage1");checkCards();
    press("boardPage2");checkCards(5);selectStudioView(editor,!editor.isStudio());settle(60);checkCards();
    require(signalPathTests::values(p)==parallelState,"Mixer changed a two-row pedal or exposed its covered cell");
    // The top lane's fourth slot is reserved by the lower rocker. Inserting
    // the pedal on its left at the right must leave that empty owner in place.
    auto skipped=order;std::swap(skipped[2],skipped[4]);
    require(pedalMenuTests::dragPedal(*board,4,board->dragHandleBounds(2).getCentre())==2
            && p.pedalBoardState().order==skipped,"Insertion displaced a covered owner");
    checkCards();checkTreadleRoute(p);
    const auto afterInsert=signalPathTests::values(p);
    pedalMenuTests::dragPedal(*board,1,board->dragHandleBounds(0).getCentre());
    require(signalPathTests::values(p)==afterInsert,"A drag forced a rocker into an occupied column");
    press("boardUndo");checkCards();
    require(signalPathTests::values(p)==parallelState,"Rejected collision polluted the undo stack");
    press("boardRemoveAt8");checkCards();
    require(!board->studioSlotBounds(3).isEmpty(),"Deleting a lower wah did not free the upper cell");
    press("boardUndo");checkCards();
    require(signalPathTests::values(p)==parallelState,"Undo did not recover the rocker and its reserved cell");
    // The first two empty logical owners are covered by the two rockers.
    // A regular copy goes into the remaining single cell, a rocker needs a pair.
    choose(9,0);
    const auto loneCell=signalPathTests::values(p);
    require(!p.duplicatePedal(order[1]) && signalPathTests::values(p)==loneCell,
            "A single empty cell accepted a second rocker");
    press("boardCopyAt0");checkCards();
    require(p.pedalBoardState().instances[size_t(order[9])].model==1,"Copy consumed a reserved cell");
    press("boardUndo");choose(4,0);press("boardCopyAt1");checkCards();checkTreadleRoute(p);
    require(p.pedalBoardState().instances[size_t(order[4])].model==43 && board->studioSlotBounds(9).isEmpty(),
            "Rocker copy did not use the first free pair");
    press("boardUndo");checkCards();
    auto moved=order;std::swap(moved[1],moved[9]);
    require(pedalMenuTests::dragPedal(*board,1,board->studioSlotBounds(9).getCentre())==9
            && p.pedalBoardState().order==moved,"Moving a full-height rocker failed to exchange its signal owner");
    checkCards();checkTreadleRoute(p);
    press("boardUndo");checkCards();
    restore({30,0,47,0,45,0,43,0,51,46});
    captureBoard("PRE-studio-treadles");
    // Old sessions can be denser than the new physical grid. All conflicting
    // pairs still have editable controls and keep their original host banks.
    restore({6,30,47,35,46,8,43,51,20,33});
    captureBoard("PRE-studio-compact");
    for(int i:{1,2,6,7}) {
        const int owner=order[size_t(i)],model=p.pedalBoardState().instances[size_t(owner)].model;
        exerciseWahControls(p,*board,i,owner,model);
        exerciseHardware(p,*board,owner,model,0);
        if(model==43)exerciseHardware(p,*board,owner,model,2);
        if(secondarySwitch(model)>=0)exerciseHardware(p,*board,owner,model,secondarySwitch(model));
    }
    editor.setSize(885,585);settle(30);checkCards();
    for(int i=0;i<int(order.size());++i)if(i!=1) {
        auto expected=order;
        if(i>=spectralforge::pedalParallelSplit)std::swap(expected[1],expected[size_t(i)]);
        else if(i==0)std::swap(expected[0],expected[1]);
        else std::rotate(expected.begin()+1,expected.begin()+2,expected.begin()+i+1);
        require(pedalMenuTests::dragPedal(*board,1,board->dragHandleBounds(i).getCentre())==i
                && p.pedalBoardState().order==expected,"Treadle drop used an obsolete column or the wrong lane");
        checkCards();checkTreadleRoute(p);
        press("boardUndo");require(p.pedalBoardState().order==order,"Treadle move was not a single undo step");
    }
    Models dense{};
    for(size_t i=0;i<order.size();++i)dense[i]=rockers[i%rockers.size()];
    restore(dense);
    press("boardSerial");checkCards();checkTreadleRoute(p);
    editor.setSize(1180,780);settle(30);
    auto catalog=models;catalog[6]=0; // Leave the cell opposite the test selector available.
    restore(catalog);checkAllFaces(p,*board);
    selectStudioView(editor,!editor.isStudio());settle(60);require(!board->isStudio(),"Mixer thumbnails were not shown");
    press("boardPage1");checkAllFaces(p,*board);
    selectStudioView(editor,!editor.isStudio());settle(60);captureGallery(p,editor,*board,directory);
    checkReductionMeters(p,editor,*board,directory);
    std::cout<<"PASS PRE studio: 59049 fixed-grid layouts, full and compact treadles, four scales, mixer paging, details, navigation isolation, pedal edits, serial insertion and parallel swap\n";
}
}
