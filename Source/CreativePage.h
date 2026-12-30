#pragma once
#include "PluginProcessor.h"
#include "CreativeFX.h"
#include "SynthPage.h"
#include "RasterArtwork.h"

// The CREATIVE page (docs/CREATIVE_PAGE.md): both CREATIVE slots on one page
// of their own. Each slot has its model tiles, the model's three controls
// under their real names, the slicer's step grid, the Laser's sweep graph,
// and the placement of the slot in the signal path. Every control is attached
// to its host parameter; opening the page or switching the shown slot changes
// nothing.
namespace spectralforge::creativeUI {
using synthUI::panelColour;using synthUI::edgeColour;using synthUI::inkColour;using synthUI::mutedColour;using synthUI::accentColour;using synthUI::traceColour;

// Separate the real controls from the model-specific finish. Metalwork is
// presentation only; no button/slider ID, attachment or bound depends on it.
inline juce::Colour creativeFinish(int model) noexcept {
    static constexpr juce::uint32 finishes[]{0xffa65360,0xff6d81c7,0xffbb9457,0xff5aab9a,0xff9b71c7,
                                             0xff719db8,0xffbd7952,0xff95ad68,0xffb4759f};
    static_assert(std::size(finishes)==creativeModelCount);
    return juce::Colour(finishes[juce::jlimit(0,creativeModelCount-1,model)]);
}
inline void creativePlate(juce::Graphics& g,juce::Rectangle<float> box,juce::Colour finish,float dark) {
    if(box.getWidth()<12 || box.getHeight()<12)return;
    const auto shadow=juce::Colour(0xff0d1116);
    g.setGradientFill(juce::ColourGradient(shadow.interpolatedWith(finish,.25f).withAlpha(dark),
                                          box.getX(),box.getY(),shadow.withAlpha(dark),box.getX(),box.getBottom(),false));
    g.fillRoundedRectangle(box,5.f);
    g.setColour(finish.withAlpha(.57f));
    g.drawRoundedRectangle(box.reduced(.5f),5.f,1.f);
    g.setColour(juce::Colours::white.withAlpha(.20f));
    g.drawLine(box.getX()+7.f,box.getY()+2.f,box.getRight()-7.f,box.getY()+2.f,1.f);
}
class CreativeLook final : public synthUI::SynthLook {
public:
    void setFinish(juce::Colour value) noexcept { finish=value; }
    void drawButtonBackground(juce::Graphics& g,juce::Button& button,const juce::Colour& base,bool over,bool down) override {
        if(studioSurface::enabled(button)){studioSurface::button(g,button,over,down);return;}
        const auto id=button.getComponentID();
        const bool model=id.startsWith("creativeTile") || (id.startsWith("slot") && id.contains("creativeTile"));
        const bool slot=id.startsWith("creativePage.slot");
        if(!model && !slot){synthUI::SynthLook::drawButtonBackground(g,button,base,over,down);return;}
        const auto b=button.getLocalBounds().toFloat().reduced(1.f);
        const auto on=button.getToggleState();
        const auto hue=model?base:finish;
        const auto steel=juce::Colour(0xff1a222a);
        const auto top=steel.interpolatedWith(hue,on?.62f:.32f).brighter(down?.02f:over?.23f:.12f);
        const auto bottom=steel.interpolatedWith(hue,on?.47f:.18f).darker(.24f);
        g.setGradientFill(juce::ColourGradient(top,b.getX(),b.getY(),bottom,b.getX(),b.getBottom(),false));
        g.fillRoundedRectangle(b,4.f);
        g.setColour(hue.withAlpha(on?.92f:.48f));g.drawRoundedRectangle(b.reduced(.5f),4.f,1.f);
        g.setColour(juce::Colours::white.withAlpha(on?.32f:.16f));
        g.drawLine(b.getX()+5.f,b.getY()+2.f,b.getRight()-5.f,b.getY()+2.f,1.f);
        if(model){
            g.setColour(hue.withAlpha(on?1.f:.78f));
            g.fillRoundedRectangle(b.getX()+5.f,b.getY()+5.f,3.f,juce::jmax(1.f,b.getHeight()-10.f),1.4f);
        }
    }
    void drawRotarySlider(juce::Graphics& g,int x,int y,int w,int h,float position,float start,float end,juce::Slider& slider) override {
        if(studioSurface::enabled(slider)){synthUI::SynthLook::drawRotarySlider(g,x,y,w,h,position,start,end,slider);return;}
        const auto r=juce::Rectangle<int>(x,y,w,h).toFloat().reduced(2.f);
        const float radius=juce::jmin(r.getWidth(),r.getHeight())*.5f-1.5f;
        if(radius<5.f){synthUI::SynthLook::drawRotarySlider(g,x,y,w,h,position,start,end,slider);return;}
        const auto center=r.getCentre();const float cap=radius*.73f;
        const auto face=juce::Rectangle<float>(2.f*cap,2.f*cap).withCentre(center);
        const auto hue=slider.isEnabled()?finish:mutedColour;
        g.setColour(juce::Colour(0xff070a0f));g.fillEllipse(face.expanded(3.f).translated(0.f,1.6f));
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xffa0a8ae).interpolatedWith(hue,.22f),face.getX(),face.getY(),
                                             juce::Colour(0xff18212a),face.getRight(),face.getBottom(),false));
        g.fillEllipse(face);
        g.setColour(juce::Colour(0xffa9b1b6).withAlpha(.72f));g.drawEllipse(face.reduced(.5f),1.f);
        const auto ring=radius*.91f;
        const float angle=start+position*(end-start);
        juce::Path base,active;base.addCentredArc(center.x,center.y,ring,ring,0.f,start,end,true);
        active.addCentredArc(center.x,center.y,ring,ring,0.f,start,angle,true);
        const juce::PathStrokeType stroke(juce::jlimit(1.5f,3.f,radius*.13f),juce::PathStrokeType::curved,juce::PathStrokeType::rounded);
        g.setColour(juce::Colour(0xff10171e));g.strokePath(base,stroke);
        g.setColour(hue.brighter(.24f));g.strokePath(active,stroke);
        const auto pin=center.getPointOnCircumference(cap*.82f,angle);
        g.setColour(juce::Colour(0xfff1e9d9));g.drawLine({center.getPointOnCircumference(cap*.48f,angle),pin},1.8f);
    }
private:
    juce::Colour finish=creativeFinish(0);
};

// The slicer's sixteen steps as bars. A built-in pattern shows its levels;
// the first drag copies it into the Custom steps and switches to Custom, so
// any pattern is a starting point. Steps past the length are dimmed.
class StepGrid final : public juce::Component,public juce::SettableTooltipClient {
public:
    StepGrid(juce::AudioProcessorValueTreeState& s,int slotIndex):state(s),slot(slotIndex),pattern(s,postSlotID(slotIndex,"creativePattern")),length(s,postSlotID(slotIndex,"creativeLength")) {
        setComponentID(postSlotID(slot,"creativeStepGrid"));
        for(int i=0;i<creativeSlicerSteps;++i)steps.push_back(std::make_unique<synthUI::GraphParameter>(s,postSlotID(slot,creativeStepKey(i))));
        setTooltip("Slicer steps: drag a bar to set how far that step opens. Editing a built-in pattern copies it to Custom.");
    }
    bool custom() const {return juce::roundToInt(pattern.value())>=creativeCustomPattern;}
    int shownLength() const {return custom()?juce::jlimit(2,creativeSlicerSteps,juce::roundToInt(length.value())):creativeSlicerSteps;}
    float level(int step) const {
        if(custom())return steps[size_t(step)]->value()*.01f;
        return creativePatterns[size_t(juce::jlimit(0,creativeCustomPattern-1,juce::roundToInt(pattern.value())))].levels[size_t(step)];
    }
    juce::Rectangle<float> cell(int step) const {
        const auto r=getLocalBounds().toFloat().reduced(6,6);const float w=r.getWidth()/float(creativeSlicerSteps);
        return {r.getX()+w*float(step)+2,r.getY(),w-4,r.getHeight()};
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff0e1414));g.fillRoundedRectangle(getLocalBounds().toFloat(),4);
        g.setColour(edgeColour);g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),4,1);
        const int count=shownLength();
        for(int i=0;i<creativeSlicerSteps;++i){
            const auto c=cell(i);const bool used=i<count;const float v=level(i);
            g.setColour(juce::Colour(0xff182022));g.fillRoundedRectangle(c,2);
            if(i%4==0){g.setColour(edgeColour);g.fillRect(c.getX()-2.5f,c.getY(),1.f,c.getHeight());}
            g.setColour((custom()?accentColour:traceColour).withAlpha(used?.9f:.25f));
            g.fillRoundedRectangle(c.withTop(c.getBottom()-juce::jmax(2.f,c.getHeight()*v)),2);
            g.setColour(mutedColour.withAlpha(used?1.f:.4f));g.setFont(juce::FontOptions(8.5f));
            g.drawText(juce::String(i+1),c.withHeight(11).toNearestInt(),juce::Justification::centred);
        }
    }
    void mouseDown(const juce::MouseEvent& e) override {
        if(!custom()){   // start from the pattern that is showing
            const int from=juce::jlimit(0,creativeCustomPattern-1,juce::roundToInt(pattern.value()));
            for(int i=0;i<creativeSlicerSteps;++i){auto& p=*steps[size_t(i)];p.begin();p.set(creativePatterns[size_t(from)].levels[size_t(i)]*100.f);p.end();}
            length.begin();length.set(float(creativeSlicerSteps));length.end();
            pattern.begin();pattern.set(float(creativeCustomPattern));pattern.end();
        }
        touched=-1;mouseDrag(e);
    }
    void mouseDrag(const juce::MouseEvent& e) override {
        const auto r=getLocalBounds().toFloat().reduced(6,6);
        const int step=juce::jlimit(0,creativeSlicerSteps-1,int((float(e.x)-r.getX())/(r.getWidth()/float(creativeSlicerSteps))));
        if(step!=touched){if(touched>=0)steps[size_t(touched)]->end();touched=step;steps[size_t(step)]->begin();}
        float v=juce::jlimit(0.f,1.f,(r.getBottom()-float(e.y))/r.getHeight());
        if(v<.04f)v=0;if(v>.96f)v=1;
        steps[size_t(step)]->set(v*100.f);repaint();
    }
    void mouseUp(const juce::MouseEvent&) override {if(touched>=0)steps[size_t(touched)]->end();touched=-1;}
private:
    juce::AudioProcessorValueTreeState& state;int slot{};synthUI::GraphParameter pattern,length;
    std::vector<std::unique_ptr<synthUI::GraphParameter>> steps;int touched{-1};
};

// The Laser's sweep over time: semitones from the note's own pitch in the two
// pitch modes, the band-pass centre in the filter mode.
class LaserGraph final : public juce::Component {
public:
    LaserGraph(juce::AudioProcessorValueTreeState& s,int slot):mode(s,postSlotID(slot,"creativeLaserMode")),a(s,postSlotID(slot,"creativeA")),c(s,postSlotID(slot,"creativeC")) {setComponentID(postSlotID(slot,"creativeLaserGraph"));}
    void paint(juce::Graphics& g) override {
        const auto r=getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0e1414));g.fillRoundedRectangle(r,4);g.setColour(edgeColour);g.drawRoundedRectangle(r.reduced(.5f),4,1);
        const auto plot=r.reduced(34,18);const int m=juce::roundToInt(mode.value());
        const float time=.02f+.58f*a.value()*.01f,range=m==laserFilterSweep?1.f:c.value()*.01f;
        // x: 0..0.7 s. y: +24..-24 st (pitch) or 8 kHz..150 Hz, log (filter).
        const auto x=[&](float seconds){return plot.getX()+plot.getWidth()*seconds/.7f;};
        const float middle=plot.getCentreY();
        g.setColour(edgeColour);g.drawHorizontalLine(int(m==laserFilterSweep?plot.getBottom():middle),plot.getX(),plot.getRight());
        g.drawVerticalLine(int(x(time)),plot.getY(),plot.getBottom());
        juce::Path path;
        for(int i=0;i<=140;++i){
            const float seconds=.7f*float(i)/140.f,left=seconds<time?1.f-seconds/time:0.f;float y;
            if(m==laserFilterSweep)y=plot.getY()+plot.getHeight()*(seconds<time?seconds/time:1.f);
            else y=middle-(m==laserPitchRise?-1.f:1.f)*range*left*left*plot.getHeight()*.5f;
            if(i==0)path.startNewSubPath(x(seconds),y);else path.lineTo(x(seconds),y);
        }
        g.setColour(traceColour);g.strokePath(path,juce::PathStrokeType(2.f));
        g.setColour(mutedColour);g.setFont(juce::FontOptions(9.f));
        const auto note=[&](const juce::String& text,float y){g.drawText(text,juce::Rectangle<float>(r.getX()+2,y-6,30,12),juce::Justification::centredRight);};
        if(m==laserFilterSweep){note("8 kHz",plot.getY());note("150 Hz",plot.getBottom());}
        else {note("+24",plot.getY());note("0 st",middle);note("-24",plot.getBottom());}
        g.drawText(juce::String(juce::roundToInt(time*1000.f))+" ms",juce::Rectangle<float>(x(time)-30,plot.getBottom()+2,60,12),juce::Justification::centred);
        g.drawText(m==laserFilterSweep?"Each picked note restarts the band-pass sweep":m==laserPitchRise?"Each picked note starts below its pitch and rises onto it":"Each picked note starts above its pitch and dives onto it",
                   juce::Rectangle<float>(plot.getX(),r.getY()+3,plot.getWidth(),12),juce::Justification::centredRight);
    }
private:
    synthUI::GraphParameter mode,a,c;
};

// Parameter-driven explanatory display, never an audio analyzer or a new control.
// The diagram is drawn under the existing slot title and follows real A/B/C values.
// No parameter gesture, signal tap, random DSP state or audio-thread work is involved.
class CreativeModelDiagram final : public juce::Component {
public:
    CreativeModelDiagram(juce::AudioProcessorValueTreeState& state,int slot):
        a(state,postSlotID(slot,"creativeA")),b(state,postSlotID(slot,"creativeB")),
        c(state,postSlotID(slot,"creativeC")),sync(state,postSlotID(slot,"creativeSync")) {
        setComponentID(postSlotID(slot,"creativeModelDiagram"));
        setInterceptsMouseClicks(false,false);
    }
    void setModel(int next) {model=next; refresh(true);}
    void refresh(bool force=false) {
        const std::array<float,4> now{a.value(),b.value(),c.value(),sync.value()};
        if(force || now!=shownValues){shownValues=now;repaint();}
    }
    void paint(juce::Graphics& g) override {
        auto frame=getLocalBounds().toFloat();
        if(frame.getWidth()<240 || frame.getHeight()<120)return;
        const auto hue=creativeFinish(model),light=hue.interpolatedWith(juce::Colours::white,.42f);
        const auto norm=[](float v){return std::isfinite(v)?juce::jlimit(0.f,1.f,v*.01f):0.f;};
        const float A=norm(a.value()),B=norm(b.value()),C=norm(c.value());
        const auto fmt=[](double n,int digits=1){return juce::String(n,digits);};
        const auto pct=[&](float v){return fmt(v*100,0)+"%";};
        const auto rate=[&](double lo,double hi){
            const int selected=juce::jlimit(0,6,juce::roundToInt(sync.value()));
            return selected==0?fmt(creative_detail::expMap(lo,hi,A))+" Hz":creativeSyncNames()[selected]+" sync";
        };
        // Recessed instrument window, metal fasteners and clear etched labels.
        creativePlate(g,frame,hue,.95f);
        auto inner=frame.reduced(10.f,8.f);
        auto head=inner.removeFromTop(20);
        auto info=inner.removeFromBottom(43);
        inner.removeFromBottom(6);
        auto plot=inner.reduced(6.f,3.f);
        g.setColour(juce::Colour(0xff090e12));g.fillRoundedRectangle(plot,4.f);
        g.setColour(hue.withAlpha(.55f));g.drawRoundedRectangle(plot.reduced(.5f),4.f,1.f);
        plot=plot.reduced(12.f,12.f);
        const auto x=[&](float t){return plot.getX()+plot.getWidth()*t;};
        const auto y=[&](float t){return plot.getBottom()-plot.getHeight()*t;};
        const auto line=[&](float x1,float y1,float x2,float y2,juce::Colour colour,float width=1.f){
            g.setColour(colour);g.drawLine(x(x1),y(y1),x(x2),y(y2),width);
        };
        const auto label=[&](juce::String text,float u,float v,juce::Colour colour=inkColour){
            g.setColour(colour);g.setFont(juce::FontOptions(10.f,juce::Font::bold));
            const auto rect=juce::Rectangle<float>(100.f,14.f).withCentre({x(u),y(v)});
            g.drawFittedText(text,rect.getIntersection(plot).toNearestInt(),juce::Justification::centred,1);
        };
        for(int i=0;i<=8;++i)line(i/8.f,0,i/8.f,1,hue.withAlpha(i%2==0?.24f:.11f));
        for(int i=0;i<=4;++i)line(0,i/4.f,1,i/4.f,hue.withAlpha(i==2?.32f:.15f));
        const auto curve=[&](auto value,juce::Colour colour,float width=2.f){
            juce::Path p;for(int i=0;i<=160;++i){const float t=i/160.f,v=juce::jlimit(0.f,1.f,float(value(t)));
                if(i==0)p.startNewSubPath(x(t),y(v));else p.lineTo(x(t),y(v));}
            g.setColour(colour);g.strokePath(p,juce::PathStrokeType(width));
        };
        std::array<juce::String,3> values{};
        juce::String heading;
        switch(model) {
        case 1: { // Same four discrete interval patterns as the DSP.
            heading="PITCH SEQUENCE  /  4 STEPS";
            static constexpr int patterns[4][4]={{0,12,0,12},{0,4,7,12},{0,3,7,12},{0,7,12,19}};
            static constexpr const char* names[]{"Octaves","Major","Minor","Fifths"};
            const int index=juce::jlimit(0,3,int(B*4.f));
            const auto& steps=patterns[index];
            for(int i=0;i<4;++i){
                const float from=i*.25f+.015f,to=(i+1)*.25f-.015f,v=.16f+.7f*steps[i]/19.f;
                g.setColour(hue.withAlpha(.32f));g.fillRoundedRectangle({x(from),y(v),x(to)-x(from),y(.06f)-y(v)},3.f);
                line(from,v,to,v,light,3.f);
                if(i>0)line(from-.03f,.16f+.7f*steps[i-1]/19.f,from,v,traceColour,1.4f);
                label("+"+juce::String(steps[i])+" st",(from+to)*.5f,juce::jlimit(.12f,.95f,v+.105f));
            }
            values={rate(.5,16),names[index],fmt(1+100*C,0)+" ms"};break;
        }
        case 2: {
            heading="VARISPEED  /  ONE CYCLE";
            curve([&](float t){return .5f+.43f*B*((1-C)*std::sin(juce::MathConstants<float>::twoPi*t)-C*t);},light,3.f);
            line(0,.5f,1,.5f,traceColour.withAlpha(.6f));label("0 st",.10f,.56f);
            label("+12 st",.10f,.93f);label("-12 st",.10f,.07f);
            values={fmt(creative_detail::expMap(.05,4,A),2)+" Hz",fmt(12*B)+" st",pct(C)+" ramp"};break;
        }
        case 4: {
            heading="SIDEBAND SHIFT  /  STEREO";
            const float centred=2*A-1,shift=1000.f*centred*centred*centred,right=shift*(1-2*C);
            const auto rail=[&](float v,float row,juce::String tag){
                line(.08f,row,.92f,row,hue.withAlpha(.42f),2.f);
                const float target=.5f+.40f*v/1000.f;
                line(.5f,row,target,row,light,4.f);
                g.setColour(light);g.fillEllipse(x(target)-4,y(row)-4,8,8);
                label(tag+"  "+fmt(v,0)+" Hz",.5f,row+.15f);
            };
            rail(shift,.68f,"L");rail(right,.32f,"R");
            label("-1k",.09f,.05f);label("0",.50f,.05f);label("+1k",.91f,.05f);
            values={fmt(shift,0)+" Hz",pct(B),pct(C)};break;
        }
        case 5: {
            heading="CAPTURE  /  LOOP  /  DECAY";
            const float cap=.1f+.25f*C;
            g.setColour(hue.withAlpha(.24f));g.fillRoundedRectangle({x(0),y(.92f),x(cap)-x(0),y(.08f)-y(.92f)},3.f);
            curve([&](float t){return .5f+.4f*std::sin(t*juce::MathConstants<float>::twoPi*15.f)*std::exp(-2.f*t);},traceColour.withAlpha(.65f));
            curve([&](float t){return .5f+.43f*std::pow(10.f,-3.f*t);},light,2.5f);
            line(cap,.05f,cap,.95f,light,2.f);label("CAPTURE",cap*.5f,.94f);label("DECAY",.77f,.94f);
            values={fmt(creative_detail::expMap(.5,30,A))+" s",fmt(-60+48*B,0)+" dB",fmt(60+340*C,0)+" ms"};break;
        }
        case 6: {
            // This is a probability diagram, not an invented random event sequence.
            heading="SLICE ENGINE  /  REPEAT AND REVERSE";
            const auto lane=[&](float bottom,float amount,juce::String tag){
                label(tag,.20f,bottom+.22f);
                for(int i=0;i<16;++i){const float u=.075f+i*.053f;
                    const float fill=juce::jlimit(0.f,1.f,amount*16.f-i);
                    const auto box=juce::Rectangle<float>(x(u),y(bottom+.12f),plot.getWidth()*.044f,plot.getHeight()*.12f);
                    g.setColour(hue.withAlpha(.22f));g.fillRoundedRectangle(box,2.f);
                    if(fill>0){g.setColour(light.withAlpha(.88f));g.fillRoundedRectangle(box.withWidth(box.getWidth()*fill),2.f);}
                }
                label(pct(amount),.89f,bottom+.22f);
            };
            lane(.57f,B,"REPEAT CHANCE");lane(.17f,C,"REVERSE IF REPEATED");
            values={rate(1,16),pct(B),pct(C)};break;
        }
        case 7: {
            heading="QUANTIZATION  /  SAMPLE AND HOLD";
            // A deliberately idealized sine illustrates quantization/hold, not recorded output.
            const int samples=juce::jmax(5,int(48.f-42.f*B));
            const float levels=std::pow(2.f,15.f-14.f*A);
            curve([](float t){return .5f+.40f*std::sin(juce::MathConstants<float>::twoPi*t*2.f);},traceColour.withAlpha(.45f),1.f);
            juce::Path stepped;
            for(int i=0;i<samples;++i){const float t=float(i)/samples;
                const float v=.5f+.40f*std::round(std::sin(juce::MathConstants<float>::twoPi*t*2.f)*levels)/levels;
                if(i==0)stepped.startNewSubPath(x(t),y(v));else stepped.lineTo(x(t),y(v));
                stepped.lineTo(x(float(i+1)/samples),y(v));
            }
            g.setColour(light);g.strokePath(stepped,juce::PathStrokeType(2.7f));
            values={fmt(16-14*A)+" bit",pct(B)+" hold",C<=0?"Bypass":fmt(creative_detail::expMap(20000,1000,C)/1000,2)+" kHz"};break;
        }
        case 8: {
            heading="GRAIN CLOUD  /  WINDOW OVERLAP";
            const float width=.10f+.25f*C;
            const int count=4+int(12.f*A);
            for(int i=0;i<count;++i){
                const float begin=.025f+(.93f-width)*i/float(count-1);
                const float row=.50f+.19f*B*std::sin(float(i)*2.399963f);
                juce::Path shape;shape.startNewSubPath(x(begin),y(row));
                for(int j=1;j<=32;++j){const float p=j/32.f;shape.lineTo(x(begin+width*p),y(row+.21f*std::sin(juce::MathConstants<float>::pi*p)));}
                shape.closeSubPath();g.setColour(hue.withAlpha(.38f));g.fillPath(shape);
                g.setColour(light.withAlpha(.82f));g.strokePath(shape,juce::PathStrokeType(1.5f));
            }
            label("PITCH SPREAD",.15f,.92f);label("GRAIN WINDOWS",.78f,.12f);
            values={fmt(creative_detail::expMap(2,60,A),1)+"/s",fmt(12*B,1)+" st",fmt(creative_detail::expMap(.02,.2,C)*1000,0)+" ms"};break;
        }
        default:return;
        }
        g.setColour(light);g.setFont(juce::FontOptions(10.f,juce::Font::bold));
        g.drawFittedText(heading,head.removeFromLeft(head.getWidth()*.65f).toNearestInt(),juce::Justification::centredLeft,1);
        g.setColour(mutedColour);g.setFont(juce::FontOptions(9.f));
        g.drawFittedText("DIAGRAM / NOT LIVE",head.toNearestInt(),juce::Justification::centredRight,1);
        const auto names=creativeModels[size_t(model)].controls;
        const float width=info.getWidth()/3.f;
        for(int i=0;i<3;++i){
            auto card=info.removeFromLeft(width).reduced(3.f,0.f);
            creativePlate(g,card,hue,.94f);
            g.setColour(mutedColour);g.setFont(juce::FontOptions(9.f,juce::Font::bold));
            g.drawFittedText(names[size_t(i)],card.removeFromTop(18.f).toNearestInt(),juce::Justification::centred,1);
            g.setColour(inkColour);g.setFont(juce::FontOptions(14.f,juce::Font::bold));
            g.drawFittedText(values[size_t(i)],card.toNearestInt(),juce::Justification::centred,1);
        }
    }
private:
    synthUI::GraphParameter a,b,c,sync;std::array<float,4> shownValues{};int model{1};
};

// One slot's controls. The page holds four and shows one.
class CreativeSlotView final : public juce::Component,private juce::Timer {
public:
    CreativeSlotView(ChimeraProcessor& owner,int slotIndex):processor(owner),slot(slotIndex),state(owner.parameters()),
        on(state,id("creativeOn"),"ON"),insert(state,id("creativeInsert"),{"AMP INPUT","BEFORE TONE","POST RACK","AFTER POST"},"Where this slot runs"),
        sync(state,id("creativeSync"),creativeSyncNames(),"Sync: Free, or a note value at the tempo"),
        a(state,id("creativeA"),"A"),b(state,id("creativeB"),"B"),c(state,id("creativeC"),"C"),mix(state,id("creativeMix"),"MIX"),output(state,id("creativeOutput"),"OUTPUT"),
        pattern(state,id("creativePattern"),creativePatternNames(),"Slicer pattern"),length(state,id("creativeLength"),"STEPS"),attack(state,id("creativeAttack"),"ATTACK"),
        stereo(state,id("creativeStereo"),{"MONO","ALTERNATE L / R"},"Slicer stereo: both channels together, or steps alternating left and right"),
        laserMode(state,id("creativeLaserMode"),{"PITCH DIVE","PITCH RISE","FILTER SWEEP"},"Laser mode"),grid(state,slot),laser(state,slot),diagram(state,slot) {
        setComponentID("creativeSlot"+postSlotSuffix(slot));
        for(int i=0;i<creativeModelCount;++i){
            auto tile=std::make_unique<juce::TextButton>(juce::String(creativeModels[size_t(i)].name).toUpperCase());
            tile->setComponentID(id("creativeTile")+juce::String(i));tile->setTooltip(juce::String(creativeModels[size_t(i)].name)+": "+creativeModels[size_t(i)].character);
            tile->setColour(juce::TextButton::buttonColourId,creativeFinish(i).darker(.13f));
            tile->setColour(juce::TextButton::buttonOnColourId,creativeFinish(i));
            tile->setColour(juce::TextButton::textColourOffId,inkColour);tile->setColour(juce::TextButton::textColourOnId,juce::Colours::white);
            tile->onClick=[this,i]{if(auto* p=state.getParameter(id("creativeModel"))){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(float(i)));p->endChangeGesture();}refresh();};
            addAndMakeVisible(*tile);tiles.push_back(std::move(tile));
        }
        for(auto* k:{&a,&b,&c}){k->setCompact();addAndMakeVisible(*k);}
        for(auto* l:{&aName,&bName,&cName}){l->setFont(juce::FontOptions(11.f,juce::Font::bold));l->setJustificationType(juce::Justification::centred);l->setColour(juce::Label::textColourId,inkColour);addAndMakeVisible(*l);}
        for(auto* l:{&name,&character,&placementNote,&syncName,&patternName}){l->setColour(juce::Label::textColourId,mutedColour);l->setFont(juce::FontOptions(10.f));addAndMakeVisible(*l);}
        name.setFont(juce::FontOptions(17.f,juce::Font::bold));name.setColour(juce::Label::textColourId,inkColour);
        syncName.setText("SYNC",juce::dontSendNotification);patternName.setText("PATTERN",juce::dontSendNotification);
        length.setIncDec();
        for(juce::Component* x:std::initializer_list<juce::Component*>{&on,&insert,&sync,&mix,&output,&pattern,&length,&attack,&stereo,&laserMode,&grid,&laser,&diagram})addAndMakeVisible(*x);
        refresh();startTimerHz(15);
    }
    ~CreativeSlotView() override {stopTimer();}
    int model() const {return juce::jlimit(0,creativeModelCount-1,juce::roundToInt(state.getRawParameterValue(id("creativeModel"))->load()));}
    // The name the page shows for control 0-2 of the selected model.
    juce::String controlName(int index) const {
        const int m=model();
        if(m==3 && index==2 && juce::roundToInt(state.getRawParameterValue(id("creativeLaserMode"))->load())==laserFilterSweep)return "RESONANCE";
        return creativeModels[size_t(m)].controls[size_t(index)];
    }
    void refresh() {
        const int m=model();const bool changed=shown!=m;shown=m;
        for(int i=0;i<creativeModelCount;++i)tiles[size_t(i)]->setToggleState(i==m,juce::dontSendNotification);
        name.setText(juce::String(creativeModels[size_t(m)].name).toUpperCase(),juce::dontSendNotification);
        character.setText(creativeModels[size_t(m)].character,juce::dontSendNotification);
        aName.setText(controlName(0),juce::dontSendNotification);bName.setText(controlName(1),juce::dontSendNotification);cName.setText(controlName(2),juce::dontSendNotification);
        shownLaser=juce::roundToInt(state.getRawParameterValue(id("creativeLaserMode"))->load());
        const bool slicer=m==0,zap=m==3;
        for(juce::Component* x:std::initializer_list<juce::Component*>{&pattern,&patternName,&length,&attack,&stereo,&grid})x->setVisible(slicer);
        laserMode.setVisible(zap);laser.setVisible(zap);diagram.setModel(m);diagram.setVisible(!slicer&&!zap);
        shownCustom=grid.custom();length.setEnabled(shownCustom);length.setAlpha(shownCustom?1.f:.45f);
        const int place=juce::jlimit(0,int(creativeInsertCount)-1,juce::roundToInt(state.getRawParameterValue(id("creativeInsert"))->load()));shownPlace=place;
        static const std::array<const char*,creativeInsertCount> notes{"Before the amps, like a pedal: the amp distorts the effect.","After the amps and cabinets, before TONE EQ and dynamics.","In the POST rack, at the CREATIVE block's position (drag it on the POST page).","After the whole POST rack."};
        placementNote.setText(notes[size_t(place)],juce::dontSendNotification);
        resized();repaint();
        if(changed && appearanceChanged)appearanceChanged();
    }
    std::function<void()> appearanceChanged;
    void paint(juce::Graphics& g) override {
        const auto stage=display.toFloat();
        const int m=model();
        const auto finish=creativeFinish(m);
        const bool studio=studioSurface::enabled(*this);
        const auto rail=[&](juce::Rectangle<float> box,float opacity) {
            if(studio) {
                studioSurface::plate(g,box);
                // Keep the selected model's finish visible beneath the controls.
                g.setColour(finish.withAlpha(.18f));
                g.fillRoundedRectangle(box.reduced(2.f),3.f);
            } else creativePlate(g,box,finish,opacity);
        };
        rail(browserRail.toFloat().expanded(3.f,3.f),.86f);
        rail(controlRail.toFloat().expanded(4.f,3.f),.79f);
        rail(placementRail.toFloat().expanded(1.f,0.f),.88f);
        rail(stage,.87f);
        // Gate Slicer/Laser retain their existing displays; the other seven
        // models have parameter-driven educational windows, not decorative blanks.
        g.setColour((studio?studioSurface::gold:finish).withAlpha(.71f));g.fillRoundedRectangle(stage.getX()+12.f,stage.getY()+28.f,juce::jmax(1.f,stage.getWidth()-24.f),2.f,1.f);
        g.setColour(inkColour);g.setFont(juce::FontOptions(9.f,juce::Font::bold));
        g.drawText("PLACEMENT",placementLabel,juce::Justification::centredLeft);
    }
    void resized() override {
        auto r=getLocalBounds();
        // Left: the nine models.
        auto left=r.removeFromLeft(236);browserRail=left;r.removeFromLeft(10);
        const int tileH=(left.getHeight()-8*5)/creativeModelCount;
        for(auto& t:tiles){t->setBounds(left.removeFromTop(tileH));left.removeFromTop(5);}
        // Bottom: placement.
        auto bottom=r.removeFromBottom(46);placementRail=bottom;r.removeFromBottom(8);
        placementLabel=bottom.removeFromLeft(74);insert.setBounds(bottom.removeFromLeft(430).reduced(0,9));bottom.removeFromLeft(12);placementNote.setBounds(bottom);
        // Right: the model's three controls, then sync, mix and output.
        auto right=r.removeFromRight(300);controlRail=right;r.removeFromRight(10);
        auto head=right.removeFromTop(34);on.setBounds(head.removeFromRight(70).reduced(0,3));
        syncName.setBounds(head.removeFromLeft(40));sync.setBounds(head.removeFromLeft(110).reduced(0,4));
        right.removeFromTop(8);
        auto big=right.removeFromTop(150);const int cell=big.getWidth()/3;
        const auto place=[&](synthUI::Knob& k,juce::Label& l){auto c=big.removeFromLeft(cell);l.setBounds(c.removeFromTop(16));k.setBounds(c.reduced(6,2));};
        place(a,aName);place(b,bName);place(c,cName);
        right.removeFromTop(10);
        auto small=right.removeFromTop(96);mix.setBounds(small.removeFromLeft(small.getWidth()/2).reduced(34,0));output.setBounds(small.reduced(34,0));
        // Centre: the model's display.
        display=r;
        auto inner=r.reduced(12,8);
        auto title=inner.removeFromTop(24);name.setBounds(title.removeFromLeft(220));character.setBounds(title);
        inner.removeFromTop(6);
        if(shown==0){
            auto row=inner.removeFromTop(28);
            patternName.setBounds(row.removeFromLeft(58));pattern.setBounds(row.removeFromLeft(170).reduced(0,2));row.removeFromLeft(10);
            length.setBounds(row.removeFromLeft(104));row.removeFromLeft(10);stereo.setBounds(row.removeFromLeft(210).reduced(0,2));
            inner.removeFromTop(8);
            attack.setBounds(inner.removeFromRight(70).withSizeKeepingCentre(64,96));inner.removeFromRight(6);
            grid.setBounds(inner);
        } else if(shown==3){
            laserMode.setBounds(inner.removeFromTop(28).removeFromLeft(360).reduced(0,2));inner.removeFromTop(8);
            laser.setBounds(inner);
        } else {
            diagram.setBounds(inner);
        }
    }
    juce::Component* control(const juce::String& componentID) {return findChildWithID(componentID);}
    StepGrid& stepGrid() noexcept {return grid;}
private:
    juce::String id(const juce::String& x) const {return postSlotID(slot,x);}
    void timerCallback() override {
        if(!isShowing())return;
        on.setButtonText(on.getToggleState()?"ON":"OFF");
        const int place=juce::roundToInt(state.getRawParameterValue(id("creativeInsert"))->load());
        if(model()!=shown || grid.custom()!=shownCustom || place!=shownPlace || juce::roundToInt(state.getRawParameterValue(id("creativeLaserMode"))->load())!=shownLaser)refresh();
        if(grid.isVisible())grid.repaint();
        if(laser.isVisible())laser.repaint();
        if(diagram.isVisible())diagram.refresh();
    }
    ChimeraProcessor& processor;int slot{};juce::AudioProcessorValueTreeState& state;
    synthUI::Toggle on;synthUI::Segmented insert;synthUI::Choice sync;synthUI::Knob a,b,c,mix,output;
    synthUI::Choice pattern;synthUI::Knob length,attack;synthUI::Segmented stereo,laserMode;StepGrid grid;LaserGraph laser;CreativeModelDiagram diagram;
    std::vector<std::unique_ptr<juce::TextButton>> tiles;
    juce::Label name,character,aName,bName,cName,placementNote,syncName,patternName;
    juce::Rectangle<int> display,placementLabel,browserRail,controlRail,placementRail;int shown{-1},shownPlace{-1},shownLaser{-1};bool shownCustom{};
};

class CreativePage final : public juce::Component {
public:
    explicit CreativePage(ChimeraProcessor& owner) {
        setComponentID("creativePage");setTitle("Creative");setLookAndFeel(&look);
        title.setText("CREATIVE",juce::dontSendNotification);title.setFont(juce::FontOptions(15.f,juce::Font::bold));title.setColour(juce::Label::textColourId,inkColour);addAndMakeVisible(title);
        hint.setText("Four slots. Each one picks a model and where it runs: before the amps, after them, in the POST rack or after it.",juce::dontSendNotification);
        hint.setFont(juce::FontOptions(10.f));hint.setColour(juce::Label::textColourId,mutedColour);addAndMakeVisible(hint);
        for(int i=0;i<postSlotCount;++i){
            views[size_t(i)]=std::make_unique<CreativeSlotView>(owner,i);addChildComponent(*views[size_t(i)]);
            views[size_t(i)]->appearanceChanged=[this,i]{if(i==shown) refreshFinish();};
            auto& tab=tabs[size_t(i)];tab.setButtonText("SLOT "+juce::String(i+1));tab.setComponentID("creativePage.slot"+juce::String(i+1));
            tab.setTooltip("Show CREATIVE slot "+juce::String(i+1));tab.setClickingTogglesState(false);
            tab.setColour(juce::TextButton::buttonOnColourId,accentColour);tab.setColour(juce::TextButton::textColourOnId,inkColour);
            tab.setConnectedEdges((i>0?juce::Button::ConnectedOnLeft:0)|(i<postSlotCount-1?juce::Button::ConnectedOnRight:0));
            tab.onClick=[this,i]{showSlot(i);};addAndMakeVisible(tab);
        }
        showSlot(0);
    }
    ~CreativePage() override {setLookAndFeel(nullptr);}
    // Display only: which slot's controls are on screen.
    void showSlot(int slot) {
        shown=juce::jlimit(0,postSlotCount-1,slot);
        for(int i=0;i<postSlotCount;++i){views[size_t(i)]->setVisible(i==shown);tabs[size_t(i)].setToggleState(i==shown,juce::dontSendNotification);}
        if(views[size_t(shown)])views[size_t(shown)]->refresh();
        refreshFinish();
    }
    int shownSlot() const noexcept {return shown;}
    CreativeSlotView& view(int slot) {return *views[size_t(slot)];}
    juce::Component* control(const juce::String& componentID) {
        for(auto& v:views)if(auto* c=v->control(componentID))return c;
        return findChildWithID(componentID);
    }
    void paint(juce::Graphics& g) override {
        const auto body=getLocalBounds().toFloat();
        if(studioSurface::enabled(*this)) {
            studioSurface::plate(g,body,true);
            studioSurface::plate(g,body.reduced(8.f).withHeight(29.f));
            return;
        }
        const auto active=views[size_t(shown)]->model();
        const auto finish=creativeFinish(active);
        g.setColour(juce::Colour(0xff12181d));g.fillRoundedRectangle(body,6.f);
        art::creativePanelMaterial(g,body.reduced(2.f),active,false);
        g.setColour(juce::Colour(0xff080d12).withAlpha(.24f));g.fillRoundedRectangle(body.reduced(2.f),5.f);
        creativePlate(g,body.reduced(8.f).withHeight(29.f),finish,.86f);
        g.setColour(finish.withAlpha(.78f));g.drawRoundedRectangle(body.reduced(.5f),6.f,1.f);
    }
    void resized() override {
        auto r=getLocalBounds().reduced(12,8);
        auto top=r.removeFromTop(28);title.setBounds(top.removeFromLeft(110));
        for(auto& tab:tabs)tab.setBounds(top.removeFromLeft(68).reduced(0,2));top.removeFromLeft(14);hint.setBounds(top);
        r.removeFromTop(8);
        for(auto& v:views)v->setBounds(r);
    }
private:
    void refreshFinish() {
        const auto finish=creativeFinish(views[size_t(shown)]->model());
        look.setFinish(finish);
        for(auto& tab:tabs)tab.repaint();
        repaint();
    }
    CreativeLook look;   // declared first: destroyed after every child that uses it
    juce::Label title,hint;std::array<juce::TextButton,postSlotCount> tabs;std::array<std::unique_ptr<CreativeSlotView>,postSlotCount> views;int shown{};
};
} // namespace spectralforge::creativeUI
