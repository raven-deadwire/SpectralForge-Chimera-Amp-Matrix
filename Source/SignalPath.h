#pragma once
#include "AmpDisplayNames.h"
#include "PluginProcessor.h"
#include "EffectSelectionCatalog.h"
#include "PostNativeParameters.h"
#include "CabLayoutModel.h"

namespace spectralforge::signalPath {
enum class Target { input, gate, transpose, tuner, pre, rigs, amp, cab, low, toneEQ, post, utilities, finalEQ, output, dynamics, synth, creative };
// Node::section of the 1.9 CREATIVE slot (POST sections are 0-5).
inline constexpr int creativeSection = 6;
struct Node {
    juce::String id,label,status,detail;
    Target target{}; int lane{-1},section{-1}; bool active{true};
    juce::Rectangle<int> bounds;
    int slot{};   // POST: 1-3 for a block of slot 2-4 (docs/POST_FOUR_SLOTS.md)
    bool operator==(const Node&) const = default;
};
struct Edge {juce::String from,to;bool tap{};int branch{-1};bool operator==(const Edge&) const = default;};
struct Snapshot {
    int mode{};bool dualCross{};std::vector<Node> nodes;std::vector<Edge> edges;
    int postBlendIndex{-1};
    std::array<int,2> postBranchY{};
    bool operator==(const Snapshot&) const = default;
    const Node* find(const juce::String& id) const {for(const auto& n:nodes)if(n.id==id)return &n;return nullptr;}
};
// Presentation-only read of the same parameter sources used by process(),
// PreFXChain/PedalBoardDSP, Engine and PostFXChain. No state/host writes.
inline Snapshot read(ChimeraProcessor& p) {
    Snapshot s;auto& state=p.parameters();
    const auto v=[&](const juce::String& id){const auto* raw=state.getRawParameterValue(id);return raw?raw->load():0.f;};
    const auto on=[&](const juce::String& id){return v(id)>.5f;};
    s.mode=juce::jlimit(0,2,int(v("mode")));s.dualCross=s.mode==1 && on("dualtype");
    const auto add=[&](juce::String id,juce::String label,Target target,int x,int y,bool active=true,juce::String status={},int lane=-1,int section=-1,juce::String detail={}) {
        s.nodes.push_back({id,label,status.isEmpty()?(active?"ACTIVE":"BYPASSED"):status,detail,target,lane,section,active,{x,y,108,46}});return id;
    };
    const auto edge=[&](juce::String a,juce::String b,bool tap=false){s.edges.push_back({a,b,tap});};
    const bool postGate=on("gateAfterRig");
    add("input","INPUT",Target::input,16,42,true,on("inputmode")?"MONO L":"STEREO");
    add("tuner","TUNER TAP",Target::tuner,16,100,on("tuneron"),{},-1,-1,"Input-gain tap, before gate and Transpose. Tuner mute is applied at output.");edge("input","tuner",true);
    auto previous=juce::String("input");
    if(!postGate){add("gate","INPUT GATE",Target::gate,138,42,on("gateon"));edge(previous,"gate");previous="gate";}
    // Gate 2 sits on the other side of the rig from the main gate; the Expander
    // chooses its own. Shown as clean-input taps so the main chain keeps its
    // exact DSP positions.
    const auto extraGates=[&](bool after,const juce::String& id,int x,int y,const juce::String& from) {
        juce::StringArray names,active;
        if(on("expAfterRig")==after){names.add("EXPANDER");if(on("expOn"))active.add("EXPANDER");}
        if(postGate!=after){names.add(after?"POST GATE 2":"PRE GATE 2");if(on("gate2On"))active.add("GATE 2");}
        if(names.isEmpty())return;
        add(id,names.joinIntoString(" + "),Target::gate,x,y,!active.isEmpty(),active.isEmpty()?juce::String("BYPASSED"):active.joinIntoString(" + ")+" ON",-1,-1,
            after?"Clean-input detector; attenuation after the main post gate, before Tone EQ. Order: Gate > Gate 2 > Expander."
                 :"Clean-input detector; attenuation before the input gate and PRE. Order: Expander > Gate 2 > Gate.");
        edge(from,id,true);
    };
    extraGates(false,"gate.extra.pre",138,100,"input");
    add("transpose","TRANSPOSE",Target::transpose,260,42,on("transposeon") && int(v("transpose"))!=0,juce::String(int(v("transpose")))+" st"+(on("transposeon")&&int(v("transpose"))!=0?" / ACTIVE":" / BYPASSED"));edge(previous,"transpose");previous="transpose";
    const auto board=p.pedalBoardState();juce::String cleanTap=previous;
    std::array<int,5> legacy=on("preorder")?std::array<int,5>{4,3,5,6,0}:std::array<int,5>{3,4,5,6,0};
    if(on("gainorder"))std::swap(legacy[3],legacy[4]);
    const std::array<const char*,11> enable{{"preon","delayon","reverbon","precompon","filteron","fuzzon","booston","buscompon","preampon","eqon","choruson"}};
    const bool parallel=board.enabled && board.parallel;
    const auto preInput=previous;
    juce::String pathA;
    const int positions=board.enabled?pedalBoardCapacity:int(legacy.size());
    for(int position=0;position<positions;++position) {
        juce::String id,label;bool active=false;
        if(board.enabled){const int owner=board.order[size_t(position)];const auto& instance=board.instances[size_t(owner)];id="pre.owner"+juce::String(owner);label=pedalMenuName(instance.model);active=instance.model!=0&&!instance.bypass;}
        else {const int family=legacy[size_t(position)];id="pre.legacy"+juce::String(family);label=effectFamilyMenuName(family,int(v(modelFamilies[size_t(family)].parameter)));active=on(enable[size_t(family)]);}
        if(parallel && position==pedalParallelSplit){pathA=previous;previous=preInput;}
        const int column=position%pedalParallelSplit,row=position/pedalParallelSplit;
        if(parallel)label=juce::String(row==0?"A  /  ":"B  /  ")+label;
        add(id,label,Target::pre,382+column*122,42+row*58,active,{},-1,position,"PRE position "+juce::String(position+1)+". Navigation preserves the existing instance/order.");edge(previous,id);previous=id;
        if(position+1==(board.enabled?board.lowTap:2))cleanTap=id;
    }
    if(parallel) {
        const auto b=juce::roundToInt(board.blend*100.f);
        const auto mix=add("pre.merge","PRE BLEND",Target::pre,992,71,true,
            "A "+juce::String(100-b)+"% / B "+juce::String(b)+"%",-1,-1,
            "Paths A and B share the input and are time-aligned before the rig.");
        edge(pathA,mix);edge(previous,mix);previous=mix;
        if(board.lowTap==pedalBoardCapacity)cleanTap=mix;
    }
    // Engine replaces wet LOW with the clean, latency-aligned tap. Never draw
    // a wet PRE -> LOW amp connection that does not exist in the DSP.
    add("split",s.mode==0?"RIG INPUT":s.mode==1?(s.dualCross?"DUAL LR4":"PARALLEL"):"WET LR4",Target::rigs,16,300,true,s.mode==2?juce::String(v("x1"),0)+" / "+juce::String(v("x2"),0)+" Hz":s.dualCross?juce::String(v("dualcross"),0)+" Hz":"FULL RANGE");edge(previous,"split");
    if(s.mode==2) {
        add("clean","CLEAN TAP",Target::pre,138,155,true,"ALIGNED",-1,-1,cleanTap=="pre.merge"?juce::String("Aligned PRE blend"):cleanTap==preInput?juce::String("Aligned input before PRE"):"After PRE position "+juce::String(board.enabled?board.lowTap:2)+" (aligned)");edge(cleanTap,"clean",true);
        add("di.xo","DI LOW LR4",Target::rigs,260,155,true,juce::String(v("x1"),0)+" Hz");edge("clean","di.xo");
        add("low.tone","LOW TONE",Target::low,382,155,true,{},0);edge("di.xo","low.tone");
        add("low.comp","LOW COMP",Target::low,504,155,v("lowcomp")>0,juce::String(v("lowcomp"),2)+(v("lowcomp")>0?" / ACTIVE":" / BYPASSED"),0);edge("low.tone","low.comp");
    }
    bool anySolo=false;const int count=s.mode+1;for(int i=0;i<count;++i)anySolo|=on("solo"+juce::String(i+1));
    for(int i=0;i<count;++i) {
        const auto n=juce::String(i+1);const int context=ampNativeContext(s.mode,i);
        const auto amp="amp.context"+juce::String(context),cab="cab.context"+juce::String(context),level="level.context"+juce::String(context);
        const int y=s.mode==2?(i==0?218:i==1?300:382):s.mode==1?218+i*110:270;
        auto source=juce::String("split");
        if(s.mode==2 && i==0)source="low.comp";
        else if(s.mode==2 || s.dualCross){const auto tone="tone.context"+juce::String(context);add(tone,s.mode==2?(i==1?"MID TONE":"HIGH TONE"):(i==0?"LOW TONE":"HIGH TONE"),Target::amp,504,y,true,{},i);edge(source,tone);source=tone;}
        const int model=p.selectedAmpModel(i);const auto& definition=ampNativePanel(model);
        const int channel=juce::jlimit(0,int(definition.channels.size())-1,p.selectedAmpChannel(i));
        const bool low=s.mode==2&&i==0;
        add(amp,juce::String::fromUTF8(ampDisplayName(model)),Target::amp,626,y,low || on("ampon"+n),low?"LOW AMP BRANCH":on("ampon"+n)?"ACTIVE":"BYPASSED",i,-1,"Context: "+juce::String(ampNativeContextNames[context])+" / "+juce::String::fromUTF8(definition.channels[size_t(channel)])+(low?". Processed internally; AMP switch sets blend to DI when off.":""));edge(source,amp);
        const bool modeledA=on(originalCabID(i,"Aon")),modeledB=on(originalCabID(i,"Bon"));
        const bool modeled=modeledA||modeledB;
        const int layout=cabLayout::selectedLayout(int(v(cabLayoutID(i,"layout"))),on(cabLayoutID(i,"eightTen")));
        const auto cabLabel=modeled?(layout?juce::String(cabLayout::layouts[size_t(layout-1)].name):on(originalCabID(i,"design"))?juce::String("Bass 4x10"):juce::String("Guitar 4x12")):int(v("cabtype"+n))==0?juce::String("CAB FILTERS"):int(v("cabtype"+n))==3?p.userIRName(i):int(v("cabtype"+n))==1?juce::String("V30 / SM57"):juce::String("Jensen / SM57");
        add(cab,cabLabel,Target::cab,748,y,on("cab"+n),on("cab"+n)?(modeledA&&modeledB?"ORIGINAL A + B":modeled?"MODEL + IR/FILTER":"IR / FILTERS"):"BYPASSED",i,-1,"Mic A: "+juce::String(modeledA?"original model":"IR / filters")+"; Mic B: "+juce::String(modeledB?"original model":"IR / filters")+"; "+juce::String(v("cabblend"+n)*100,0)+"% B. Blended inside CAB before LOW DI/AMP blending. "+p.userIRName(i));edge(amp,cab);
        auto last=cab;
        if(low){
            add("low.di","DI ALIGN",Target::low,626,155,true,"HEAD LATENCY",0);edge("low.comp","low.di");
            const float mix=on("ampon1")?juce::jlimit(0.f,1.f,v("lowampmix")):0.f;
            add("low.blend","DI / AMP+CAB",Target::low,870,155,true,juce::String((1-mix)*100,0)+" : "+juce::String(mix*100,0),0,-1,"Both branches share LOW tone/compression. Linear blend occurs AFTER CAB, BEFORE lane level/mute/polarity and band sum.");edge("low.di","low.blend");edge(cab,"low.blend");last="low.blend";
        }
        const bool audible=!on("mute"+n)&&(!anySolo||on("solo"+n));
        juce::String levelStatus=audible?(on("polarity"+n)?"ACTIVE / INV":"ACTIVE"):"MUTED";
        if(s.mode==1&&!s.dualCross)levelStatus+=" / "+juce::String((i==0?1-v("dualblend"):v("dualblend"))*100,0)+"%";
        add(level,s.mode==2?(i==0?"LOW LEVEL":i==1?"MID LEVEL":"HIGH LEVEL"):"RIG "+n+" LEVEL",Target::amp,992,y,audible,levelStatus,i);edge(last,level);edge(level,"merge");
    }
    add("merge","RIG SUM",Target::rigs,992,440,true,s.mode==1&&!s.dualCross?juce::String((1-v("dualblend"))*100,0)+" : "+juce::String(v("dualblend")*100,0):"SUM");
    previous="merge";
    if(postGate){add("gate","POST GATE",Target::gate,16,440,on("gateon"),{},-1,-1,"Detector: clean input before PRE; attenuation after AMP/CAB merge, before POST.");edge("input","gate",true);edge(previous,"gate");previous="gate";}
    extraGates(true,"gate.extra.post",138,385,"merge");
    const auto addEQ=[&](int instance,const char* id,const char* label,Target target,int x,int y,const juce::String& detail) {
        int enabled=0;for(int b=0;b<graphicalEQBands;++b)enabled+=on(eqID(instance,b,"enabled"));
        const bool active=!on(eqID(instance,-1,"bypass"));
        add(id,label,target,x,y,active,(active?juce::String("ACTIVE"):juce::String("BYPASSED"))+" / "+juce::String(enabled)+" BANDS",-1,-1,detail);
    };
    // 1.4 signal order (docs/SIGNAL_ORDER_1_4.md): the tone / dynamics block
    // and the POST rack are drawn in their saved order. The slots run along
    // the lower rows; each module keeps its node ID wherever it is placed.
    // POST holds 28 blocks (docs/POST_FOUR_SLOTS.md). A pinned block stays
    // visible when bypassed. The serial path snakes over up to three rows: left to
    // right at y 510, right to left at 580, and left to right again at 650
    // into the fixed utilities. Up to 27 blocks use nine 108-wide columns;
    // more blocks get narrower columns so three rows always hold them.
    const auto order=p.requestedOrder();
    // The DSP resolves legacy splits and per-block assignments alike. Each
    // branch follows the saved order, skipping blocks on the other branch.
    const auto chains=p.requestedPostChains();
    const bool parallelPost=chains.parallel;
    const auto laneOf=[&](int block)->size_t{return parallelPost && chains.isB(block)?1:0;};
    std::array<bool,postBlockCount> shown{};
    std::array<int,2> counts{};
    juce::String postFirst;
    for(int slot=0;slot<postBlockCount;++slot){
        const int block=order.post.slots[size_t(slot)];
        shown[size_t(slot)]=p.postBlockShown(block);
        if(!shown[size_t(slot)])continue;
        ++counts[laneOf(block)];
        if(postFirst.isEmpty())postFirst=moduleNodeID(OrderRegion::post,block);
    }
    const int shownPost=counts[0]+counts[1];
    const int pathTotal=toneModuleCount+shownPost+4;
    const int pathRow=parallelPost?toneModuleCount+4:juce::jmax(9,(pathTotal+2)/3),pathPitch=(1108+14)/pathRow,pathWidth=juce::jmin(108,pathPitch-8);
    const auto place=[=](int index){const int row=index/pathRow,column=index%pathRow;return std::pair<int,int>{16+pathPitch*(row%2==1?pathRow-1-column:column),(parallelPost?501:510)+70*row};};
    const auto narrow=[&]{s.nodes.back().bounds.setWidth(pathWidth);};
    const juce::String toneFirst=moduleNodeID(OrderRegion::tone,order.tone.slots[0]);
    if(parallelPost)postFirst="post.split";
    else if(postFirst.isEmpty())postFirst="utilities";
    // SYNTH (docs/SYNTH_PAGE.md): tracks the clean input and joins the rig at
    // its insert point: into the amps, at the start of the tone / dynamics
    // block, before or after POST.
    {const int insert=juce::jlimit(0,synthInsertCount-1,int(v("synthInsert")));
     const std::array<juce::String,synthInsertCount> joins{"split",toneFirst,postFirst,"utilities"};
     add("synth","SYNTH",Target::synth,260,385,on("synthOn"),on("synthOn")?synthInsertNames()[insert].toUpperCase():"BYPASSED",-1,-1,
         "Synth played by the tracked clean input and/or MIDI notes. It joins the signal "+synthInsertNames()[insert].toLowerCase()+".");
     edge("input","synth",true);edge("synth",joins[size_t(insert)]);}
    const juce::String movable=" Right-click (or Alt + arrow keys) to move it within its block.";
    for(int slot=0;slot<toneModuleCount;++slot){
        const auto [x,y]=place(slot);const int module=order.tone.slots[size_t(slot)];
        const juce::String where="Position "+juce::String(slot+1)+" of the tone / dynamics block, after the rig sum and before POST.";
        switch(module){
            case toneEQModule:addEQ(0,"tone.eq","TONE EQ",Target::toneEQ,x,y,"12-band Tone EQ. "+where+movable);break;
            case compressorModule:add("common.comp","CLEAN COMP",Target::dynamics,x,y,on("cleanCompOn"),{},-1,-1,"Stereo-linked clean compression, no added lookahead latency. "+where+movable);break;
            case multibandModule:add("common.multiband","MULTIBAND",Target::dynamics,x,y,on("mbOn"),{},-1,-1,"Independent four- or six-band dynamics. Open its spectrum editor to adjust crossovers and each band's compression or expansion. "+where+movable);break;
            case saturationModule:add("common.saturation","SATURATION",Target::dynamics,x,y,on("satOn"),{},-1,-1,"Three-band saturation. "+where+movable);break;
            case filterModule:add("common.filter","FILTER",Target::dynamics,x,y,on("fltOn"),{},-1,-1,"Two-filter modulation. "+where+movable);break;
            default:add("common.deesser","DE-ESSER",Target::dynamics,x,y,on("deEsserOn"),{},-1,-1,"Split-band high-frequency attenuation. "+where+movable);break;
        }
        narrow();const auto id=moduleNodeID(OrderRegion::tone,module);edge(previous,id);previous=id;
    }
    // Parallel POST reserves the first row for tone and utilities. Each
    // branch has its own lane, wrapping independently at ten blocks per row.
    const auto rows=[](int blocks){return juce::jmax(1,(blocks+9)/10);};
    const int lanePitch=142/(rows(counts[0])+rows(counts[1])),height=juce::jmin(46,lanePitch-8);
    const int forkY=556+lanePitch*rows(counts[0])-23;
    std::array<juce::String,2> tails{"post.split","post.split"};
    std::array<int,2> inLane{};
    if(parallelPost){
        add(postFirst,"POST SPLIT",Target::post,16,forkY,true,"A / B",-1,-1,
            "A and B share the same input. Assign each effect to a chain in POST. Each chain follows rack order.");
        edge(previous,postFirst);
        s.postBranchY={556+lanePitch/2,556+lanePitch*rows(counts[0])+lanePitch/2};
    }
    int drawn=0;
    for(int slot=0;slot<postBlockCount;++slot){
        const int block=order.post.slots[size_t(slot)];
        if(!shown[size_t(slot)])continue;
        const size_t lane=laneOf(block);
        const int index=inLane[lane]++;
        const int columns=juce::jmin(10,counts[lane]),pitch=juce::jmin(120,820/columns);
        const int width=juce::jmin(108,pitch-10);
        const auto [x,y]=parallelPost?std::pair<int,int>{580-pitch*columns/2+pitch*(index%columns)+5,
            s.postBranchY[lane]+(index/columns)*lanePitch-height/2}:place(toneModuleCount+drawn);
        ++drawn;
        const int module=postBlockSection(block),rack=postBlockSlot(block);
        const auto pid=[rack](const juce::String& id){return postSlotID(rack,id);};
        const juce::String where=parallelPost
            ? juce::String(lane==0?" POST A, block ":" POST B, block ")+juce::String(index+1)+" of "+juce::String(counts[lane])+"."+movable
            : " Position "+juce::String(drawn)+" of "+juce::String(shownPost)+" in the POST rack."+movable;
        // Second slots read "DELAY 2" with the model as status, so they stand apart from slot 1.
        const auto second=[&](juce::String model,bool active){return std::pair<juce::String,juce::String>{postBlockName(block).toUpperCase(),active?model:juce::String("BYPASSED")};};
        if(module==postCreativeModule){
            const int creativeModel=juce::jlimit(0,creativeModelCount-1,int(v(pid("creativeModel"))));const bool active=on(pid("creativeOn"));
            // A slot placed outside the rack (CREATIVE page) keeps its rack block; the detail says where it runs.
            const int insert=juce::jlimit(0,int(creativeInsertCount)-1,int(v(pid("creativeInsert"))));
            const juce::String runs=insert==creativeInPostRack?where:" Placed at "+creativeInsertNames()[insert]+" on the CREATIVE page: it runs there, not at this rack position.";
            const juce::String detail=juce::String(rack?"CREATIVE slot "+juce::String(rack+1)+". ":"CREATIVE slot. ")+"Off leaves the signal untouched."+runs;
            if(rack){const auto [label,status]=second(creativeModels[size_t(creativeModel)].name,active);add(moduleNodeID(OrderRegion::post,block),label,Target::post,x,y,active,status,-1,creativeSection,detail);s.nodes.back().slot=rack;}
            else add("post.creative",creativeModels[size_t(creativeModel)].name,Target::post,x,y,active,{},-1,creativeSection,detail);
        } else {
            // POST sections 0-5: dynamics, preamp, EQ, modulation, delay, reverb.
            const int position=module<postCreativeModule?module:5;
            const std::array<int,6> families{7,8,9,10,1,2};const int family=families[size_t(position)];
            const int selected=effectFamilyExtended(family)?effectSelectedModel(family,v(pid(modelFamilies[size_t(family)].parameter)),v(pid(effectExtensionID(family)))):int(v(pid(modelFamilies[size_t(family)].parameter)));
            juce::String label=effectFamilyMenuName(family,selected);bool active=on(pid(enable[size_t(family)]));
            if(position<3&&(on(pid(postNativeModeID(position)))||v(pid(postNativeModelExtensionID(position)))>.5f)){const int model=postNativeSelectedModel(v(pid(postNativeModelID(position))),v(pid(postNativeModelExtensionID(position))));label=postNativeModel(position,model).name;active=!on(pid(postNativeBypassID(position,model)));}
            if(rack){const auto [name,status]=second(label,active);add(moduleNodeID(OrderRegion::post,block),name,Target::post,x,y,active,status,-1,position,postModuleNames()[module]+" slot "+juce::String(rack+1)+": "+label+"."+where);s.nodes.back().slot=rack;}
            else add("post.section"+juce::String(position),label,Target::post,x,y,active,{},-1,position,juce::String(where).trimStart());
        }
        const auto id=moduleNodeID(OrderRegion::post,block);
        if(parallelPost){
            s.nodes.back().bounds.setSize(width,height);
            s.edges.push_back({tails[lane],id,false,int(lane)});tails[lane]=id;
        }else{narrow();edge(previous,id);previous=id;}
    }
    if(parallelPost){
        const float blend=v("postBlend");
        const int b=std::isfinite(blend)?juce::roundToInt(juce::jlimit(0.f,1.f,blend)*100.f):50;
        s.postBlendIndex=int(s.nodes.size());
        previous=add("post.merge","POST BLEND",Target::post,1016,forkY,true,"A "+juce::String(100-b)+"% / B "+juce::String(b)+"%",-1,-1,
                     "The two POST chains blend before the doubler and click. An empty chain passes its input dry.");
        for(int lane=0;lane<2;++lane)s.edges.push_back({tails[size_t(lane)],previous,false,lane});
    }
    {const int first=toneModuleCount+(parallelPost?0:shownPost);
     const auto at=[&](int k){return place(first+k);};
    add("utilities","DOUBLER / CLICK",Target::utilities,at(0).first,at(0).second,(on("doubleron")&&p.getMainBusNumOutputChannels()==2)||on("metronome"),(on("doubleron")&&p.getMainBusNumOutputChannels()==2)?"STEREO DOUBLER":on("metronome")?"CLICK":"BYPASSED",-1,-1,"Doubler is inactive for mono processing. Metronome is added after POST.");narrow();edge(previous,"utilities");
    addEQ(1,"final.eq","FINAL EQ",Target::finalEQ,at(1).first,at(1).second,"12-band Final EQ after POST, stereo doubler and metronome, before output trim and tuner mute.");narrow();edge("utilities","final.eq");
    add("output","OUTPUT TRIM",Target::output,at(2).first,at(2).second,true,on("tuneron")&&on("tunermute")?"TUNER MUTED":"TRIM",-1,-1,"Output gain and tuner mute follow Final EQ and feed the final limiter.");narrow();edge("final.eq","output");
    add("output.limiter","LIVE LIMITER",Target::dynamics,at(3).first,at(3).second,on("liveLimiterOn"),{},-1,-1,"Last gain stage before output meters. Live: sample-peak ceiling, no lookahead or latency. Studio true peak: 1 ms lookahead, ceiling in dBTP, reported latency.");narrow();edge("output","output.limiter");
    }
    return s;
}
} // namespace spectralforge::signalPath
