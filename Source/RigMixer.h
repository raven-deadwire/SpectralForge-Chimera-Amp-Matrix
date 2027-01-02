#pragma once
#include "PluginProcessor.h"
#include "AmpDisplayNames.h"
#include "CabRoom.h"

namespace spectralforge::rigMixer {
using State=juce::AudioProcessorValueTreeState;
using SA=State::SliderAttachment;
using BA=State::ButtonAttachment;
using CA=State::ComboBoxAttachment;
using Box=juce::Rectangle<int>;
inline const juce::Colour gold{0xffe5bf84},cream{0xfff1e9d8},muted{0xffb9b5ac},teal{0xff80d3c7};
inline void label(juce::Graphics& g,juce::String s,Box r,float size,juce::Colour c,bool bold=false) {
    g.setColour(c);g.setFont(juce::FontOptions(size,bold?juce::Font::bold:juce::Font::plain));
    g.drawFittedText(s,r,juce::Justification::centred,1,.8f);
}
inline void styleBox(juce::ComboBox& box,const juce::String& id,juce::String title) {
    box.setComponentID("mixer."+id);box.setName(title);box.setTooltip(title);
    box.setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff121416));
    box.setColour(juce::ComboBox::outlineColourId,juce::Colour(0xff60594b));
    box.setColour(juce::ComboBox::arrowColourId,gold);box.setColour(juce::ComboBox::textColourId,cream);
}
inline void bindSlider(juce::Slider& control,std::unique_ptr<SA>& link,State& state,const juce::String& id) {
    auto* parameter=state.getParameter(id);
    control.setComponentID("mixer."+id);control.setName(parameter->getName(64));
    control.setTooltip(parameter->getName(64)+"  /  Double-click to reset");
    control.setTextBoxStyle(juce::Slider::NoTextBox,false,0,0);
    link=std::make_unique<SA>(state,id,control);
    control.setDoubleClickReturnValue(true,parameter->convertFrom0to1(parameter->getDefaultValue()));
}
inline void enableSlider(juce::Slider& control,bool enabled) {
    control.setEnabled(enabled);
    control.setAlpha(enabled?1.f:.48f);
}
inline void bindSwitch(juce::TextButton& b,std::unique_ptr<BA>& link,State& state,
                       juce::String key,juce::String title,juce::Colour on) {
    b.setButtonText(title);b.setComponentID("mixer."+key);
    b.setName(state.getParameter(key)->getName(60));b.setTooltip(b.getName());
    b.setClickingTogglesState(true);
    b.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff303337));b.setColour(juce::TextButton::buttonOnColourId,on);
    b.setColour(juce::TextButton::textColourOffId,cream);b.setColour(juce::TextButton::textColourOnId,juce::Colour(0xff111214));
    link=std::make_unique<BA>(state,key,b);
}
// One input stage, before both pedal paths. The controls remain in the
// same place in all three routing modes, including the six-strip Matrix.
class InputBuffer final : public juce::Component {
public:
    explicit InputBuffer(State& state) {
        styleBox(model,"inputBuffer","Input buffer before the PRE split. No pedal slot required.");
        model.addItemList({"OFF","TUBE","VARI-Z","FET"},1);
        modelLink=std::make_unique<CA>(state,"inputBuffer",model);
        addAndMakeVisible(model);
        bindSlider(trim,trimLink,state,"bufferTrim");
        bindSlider(load,loadLink,state,"bufferLoad");
        trim.setTooltip("Drive the buffer with a compensated input trim. Double-click to reset.");
        load.setTooltip("Vari-Z only. Lower values simulate a heavier pickup load. Double-click to reset.");
        for(auto* control:{&trim,&load}) {
            control->setColour(juce::Slider::trackColourId,teal);
            control->setColour(juce::Slider::thumbColourId,cream);
            control->onValueChange=[this]{repaint(0,0,getWidth(),22);};
            addAndMakeVisible(*control);
        }
        bindSwitch(studio,studioLink,state,"bufferStudio","STUDIO 4x",gold);
        studio.setTooltip("Enable 4x oversampling on the input buffer. Leave off for Live.");
        addAndMakeVisible(studio);
        model.onChange=[this]{refresh();};
        refresh();
    }
    void refresh() {
        const int index=model.getSelectedItemIndex();
        enableSlider(trim,index>0);studio.setEnabled(index>0);enableSlider(load,index==2);
        repaint();
    }
    void resized() override {
        model.setBounds(8,22,103,26);
        trim.setBounds(119,22,108,26);
        load.setBounds(235,22,104,26);
        studio.setBounds(347,22,95,26);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff1b2021));g.fillRoundedRectangle(getLocalBounds().toFloat(),5);
        g.setColour(juce::Colour(0xff394748));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),5,1);
        const auto caption=[&](const juce::Component& c,juce::String s){
            label(g,s,{c.getX(),1,c.getWidth(),21},12.f,c.isEnabled()?teal:muted,true);
        };
        caption(model,"IN BUFFER");
        caption(trim,"TRIM  "+juce::String(trim.getValue(),1)+" dB");
        caption(load,"VARI-Z  "+juce::String(juce::roundToInt(load.getValue()))+"%");
        caption(studio,"QUALITY");
    }
private:
    juce::ComboBox model;
    juce::Slider trim,load;
    juce::TextButton studio;
    std::unique_ptr<CA> modelLink;
    std::unique_ptr<SA> trimLink,loadLink;
    std::unique_ptr<BA> studioLink;
};
class Fader final : public juce::Slider {
public:
    Fader() {setSliderStyle(LinearVertical);setSliderSnapsToMousePosition(true);setMouseCursor(juce::MouseCursor::UpDownResizeCursor);}
    juce::Colour accent{gold};
    void paint(juce::Graphics& g) override {
        const auto at=[this](float v){return juce::roundToInt(getPositionOfValue(v));};
        const int top=at(float(getMaximum())),end=at(float(getMinimum())),knob=at(float(getValue()));
        g.setColour(juce::Colour(0xff090a0b));g.fillRoundedRectangle(51.f,float(top),8.f,float(end-top),4.f);
        g.setColour(accent.withAlpha(.58f));g.fillRect(54,knob,2,end-knob);
        for(int d:{24,18,12,6,3,0,-3,-6,-9,-12,-18,-24,-36,-48,-60}) {
            if(d>getMaximum()||d<getMinimum())continue;
            const int y=at(float(d));
            g.setColour(d==0?accent:juce::Colour(0xff88867f));g.fillRect(32,y,12,d==0?2:1);g.fillRect(67,y,9,d==0?2:1);
            if(d==3||d==-3||d==-9||d==-48)continue;
            label(g,(d>0?"+":"")+juce::String(d),{0,y-7,29,14},12.f,d==0?accent:muted,d==0);
        }
        const auto cap=juce::Rectangle<float>(34.f,float(knob-10),42.f,20.f);
        g.setColour(juce::Colour(0x90000000));g.fillRoundedRectangle(cap.translated(1,3),3);
        juce::ColourGradient finish(juce::Colour(0xffeeeae2),0.f,cap.getY(),juce::Colour(0xff585a59),0.f,cap.getBottom(),false);
        finish.addColour(.16,juce::Colour(0xffa4a6a5));finish.addColour(.46,juce::Colour(0xff747675));
        finish.addColour(.58,juce::Colour(0xffedeae4));finish.addColour(.83,juce::Colour(0xffb4b1aa));
        g.setGradientFill(finish);g.fillRoundedRectangle(cap,2.f);
        g.setColour(juce::Colour(0xff26211d));g.fillRect(34,knob-1,42,2);
        if(isMouseOverOrDragging()||hasKeyboardFocus(true)){g.setColour(accent);g.drawRoundedRectangle(cap,2,1.5f);}
    }
};
class Meter final : public juce::Component {
public:
    void sample(float value) {
        const int next=juce::jlimit(-600,240,juce::roundToInt(juce::Decibels::gainToDecibels(value,-60.f)*10.f));
        if(next!=db){db=next;repaint();}
    }
    void paint(juce::Graphics& g) override {
        const int h=getHeight()-27;
        g.setColour(juce::Colour(0xff0b0e0f));g.fillRoundedRectangle(5,0,24,float(h),3);
        for(int i=0;i<40;++i) {
            const int threshold=i<28?-600+i*17:-120+(i-28)*12;
            auto c=juce::Colour(threshold>=0?0xffff6851:threshold>=-60?0xffffbf55:0xff67d6a9);
            g.setColour(c.withAlpha(db>threshold?1.f:.13f));g.fillRect(9,h-8-i*(h-8)/40,16,juce::jmax(2,(h-8)/40-1));
        }
        label(g,db<=-600?juce::String("--"):juce::String(float(db)*.1f,1),{0,h+3,36,19},11.5f,db>=0?juce::Colour(0xffff7655):muted);
    }
private:
    int db{-600};
};
class Strip final : public juce::Component {
public:
    // Preserve existing component IDs, even though DI is drawn before master.
    static constexpr int master=4,direct=5;
    Strip(ChimeraProcessor& p,int channel):processor(p),index(channel),accent(channel==0?teal:channel==master?gold:channel==direct?juce::Colour(0xff8ecfef):juce::Colour(0xffb7c5d3)) {
        auto& state=p.parameters();const auto n=juce::String(channel);
        setComponentID("mixer.strip"+n);
        const juce::String id=channel==0?"input":channel==master?"output":channel==direct?"mixDIFader":mixerTrimID(channel-1);
        fader.accent=accent;bindSlider(fader,gain,state,id);
        fader.onValueChange=[this]{repaint(0,279,getWidth(),25);};
        addAndMakeVisible(fader);addAndMakeVisible(meter);
        meter.setComponentID("mixer.peak"+n);meter.setName("Peak dBFS");
        auto toggle=[&](int pos,juce::String key,juce::String title,juce::Colour on){
            const auto k=size_t(pos);auto& b=switches[k];
            bindSwitch(b,toggleLinks[k],state,key,title,on);addAndMakeVisible(b);
        };
        if(index==0) {
            toggle(0,"gateon","GATE",teal);toggle(1,"transposeon","PITCH",teal);
            styleBox(source,"inputmode","Input mode");source.addItemList({"STEREO","MONO L"},1);
            inputLink=std::make_unique<CA>(state,"inputmode",source);addAndMakeVisible(source);
        } else {
            if(index==master){toggle(0,"roomOn","ROOM",teal);toggle(1,"doubleron","DBL",gold);}
            else if(index==direct) {
                toggle(0,"mixDIMute","M",juce::Colour(0xffff8065));toggle(1,"mixDISolo","S",gold);
                toggle(2,"mixDIInvert",juce::String::fromUTF8("Ø"),teal);
                toggle(3,"mixDIOn","DI OFF",accent);
                switches[3].setTooltip("Mix the full-band PRE output directly with the rigs. Bypasses amp, cabinet and room send.");
                meter.setName("Full-band DI peak dBFS");
            }
            else {
                toggle(0,"mute"+n,"M",juce::Colour(0xffff8065));toggle(1,"solo"+n,"S",gold);
                toggle(2,"polarity"+n,juce::String::fromUTF8("Ø"),teal);
            }
            bindSlider(aux,auxLink,state,index==master?"roomReturn":index==direct?"mixDITrim":"roomSend"+n);
            aux.setColour(juce::Slider::trackColourId,teal);aux.setColour(juce::Slider::thumbColourId,cream);
            aux.onValueChange=[this]{repaint(0,336,getWidth(),28);};addAndMakeVisible(aux);
        }
    }
    void refresh(int mode,bool cross,bool lowDirect) {
        juce::String title,sub;
        if(index==0){title="INPUT";sub="INPUT TRIM";meter.sample(processor.inputMeter());}
        else if(index==master){title="MASTER";sub="MAIN OUTPUT";meter.sample(processor.outputMeter());}
        else if(index==direct){
            const bool active=processor.parameters().getRawParameterValue("mixDIOn")->load()>.5f;
            sub="FULL BAND  /  PRE OUT";
            switches[3].setButtonText(active?"DI ON":"DI OFF");
            if(fader.isEnabled()!=active){
                enableSlider(fader,active);enableSlider(aux,active);
                for(int i=0;i<3;++i)switches[size_t(i)].setEnabled(active);
                repaint();
            }
            meter.sample(active?processor.mixerDIPeak():0.f);
        }
        else {
            constexpr const char* names[]{"LOW","MID","HIGH"};
            title=mode==2?juce::String(names[index-1]):cross?(index==1?"LOW":"HIGH"):"RIG "+juce::String(index);
            const int model=juce::jlimit(0,int(ampCatalog.size())-1,processor.selectedAmpModel(index-1));
            const bool lowPath=lowDirect && index==1;
            const bool bypassed=processor.parameters().getRawParameterValue("ampon"+juce::String(index))->load()<=.5f;
            sub=lowPath?"DIRECT IN":bypassed?"AMP OFF":juce::String::fromUTF8(ampDisplayName(model)).toUpperCase();
            // The LOW send is tapped from the amp branch before the DI joins it.
            if(aux.isEnabled()==lowPath){enableSlider(aux,!lowPath);repaint();}
            meter.sample(processor.rigMeter(index-1));
        }
        if(top!=title || name!=sub){top=title;name=sub;repaint();}
    }
    void resized() override {
        const int mid=getWidth()/2;
        fader.setBounds(mid-59,54,78,224);meter.setBounds(mid+24,57,36,222);
        const int n=index==0||index==master ? 2 : 3;
        const int span=juce::jmin(146,getWidth()-12);
        const int w=(span-4*(n-1))/n;
        for(int i=0;i<n;++i)switches[size_t(i)].setBounds(mid-span/2+i*(w+4),305,w,28);
        if(index==direct)switches[3].setBounds(mid-54,5,108,25);
        source.setBounds(mid-span/2,365,span,25);aux.setBounds(mid-span/2,365,span,25);
    }
    void paint(juce::Graphics& g) override {
        const auto area=getLocalBounds().toFloat().reduced(.5f);
        juce::ColourGradient bg(juce::Colour(0xff303235),0,0,juce::Colour(0xff161719),0,area.getBottom(),false);
        bg.addColour(.28,juce::Colour(0xff202225));
        g.setGradientFill(bg);g.fillRoundedRectangle(area,5);
        g.setColour(juce::Colour(0xff4b4b49));g.drawRoundedRectangle(area,5,1);
        g.setColour(accent);g.fillRect(7,1,getWidth()-14,2);
        const auto text=[&](juce::String s,int y,int h,float size,juce::Colour c){label(g,s,{4,y,getWidth()-8,h},size,c,true);};
        if(index!=direct)text(top,9,21,18.f,accent);
        text(name,32,18,12.5f,cream);
        text(juce::String(fader.getValue(),1)+" dB",279,25,17.f,fader.isEnabled()?cream:muted);
        if(index==0)text("SOURCE",338,22,12.f,muted);
        else if(index==master)text("RETURN   "+juce::String(aux.getValue(),1)+" dB",338,22,12.f,teal);
        else if(index==direct)text("DI TRIM   "+juce::String(aux.getValue(),1)+" dB",338,22,12.f,aux.isEnabled()?accent:muted);
        else if(!aux.isEnabled())text("DI   /   NO ROOM SEND",338,22,12.f,muted);
        else text("ROOM SEND   "+juce::String(juce::roundToInt(aux.getValue()))+"%",338,22,12.f,teal);
    }
private:
    ChimeraProcessor& processor;const int index;juce::Colour accent;juce::String top,name;
    Fader fader;Meter meter;juce::Slider aux;juce::ComboBox source;
    std::array<juce::TextButton,4> switches;
    std::unique_ptr<SA> gain,auxLink;std::unique_ptr<CA> inputLink;
    std::array<std::unique_ptr<BA>,4> toggleLinks;
};
// Reuse the final bus detector and loudness history. Snapshots are quantised
// on the message thread so quiet meters do not repaint the entire mixer.
class MasterMonitor final : public juce::Component {
public:
    explicit MasterMonitor(ChimeraProcessor& p):processor(p) {
        setComponentID("mixer.masterMonitor");
        auto& state=processor.parameters();
        limiter.setComponentID("mixer.liveLimiterOn");
        limiter.setName("Output limiter");
        limiter.setTooltip("Enable the output limiter. Select Live or Studio and release time in Dynamics.");
        limiter.setClickingTogglesState(true);
        limiter.setColour(juce::TextButton::buttonOnColourId,gold);
        limiter.setColour(juce::TextButton::textColourOnId,juce::Colour(0xff111214));
        limiterLink=std::make_unique<BA>(state,"liveLimiterOn",limiter);
        addAndMakeVisible(limiter);
        bindSlider(ceiling,ceilingLink,state,"liveLimiterCeiling");
        ceiling.setColour(juce::Slider::trackColourId,gold);
        ceiling.setColour(juce::Slider::thumbColourId,cream);
        ceiling.setTooltip("Output ceiling. Live uses sample peak and Studio uses true peak. Double-click for the default.");
        ceiling.onValueChange=[this]{repaint(115,0,169,getHeight());};
        addAndMakeVisible(ceiling);
        reset.setComponentID("mixer.resetLoudness");
        reset.setName("Reset output loudness and maximum true peak");
        reset.setTooltip("Start a new loudness and peak measurement in the mixer and main editor. Audio settings are unchanged.");
        reset.onClick=[this]{processor.resetOutputLoudness();};addAndMakeVisible(reset);
    }
    void refresh() {
        const auto& meters=processor.outputLoudness();
        const auto& dynamics=processor.commonDynamics();
        const auto db=[](float value) {
            return !std::isfinite(value) || value<=LoudnessMeter::silent ? -2000 : juce::roundToInt(value*10.f);
        };
        const bool enabled=processor.parameters().getRawParameterValue("liveLimiterOn")->load()>.5f;
        const Reading next{enabled,dynamics.limiterModeInUse()==1,
            enabled?juce::jmax(0,db(dynamics.limitReduction.load())):0,
            db(meters.shortTerm()),db(meters.integrated()),db(meters.truePeak())};
        if(next==reading)return;
        reading=next;repaint();
    }
    int reductionTenths() const noexcept {return reading.gr;}
    bool truePeakMode() const noexcept {return reading.studio;}
    void resized() override {
        limiter.setBounds(12,9,96,28);
        ceiling.setBounds(116,28,168,26);
        reset.setBounds(getWidth()-85,16,73,29);
    }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff17191b));g.fillRoundedRectangle(getLocalBounds().toFloat(),5);
        g.setColour(juce::Colour(0xff494641));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),5,1);
        const auto fmt=[](int n){return n<=-2000?juce::String("--.-"):juce::String(n*.1,1);};
        const auto ink=reading.on?gold:muted;
        label(g,reading.studio?"STUDIO":"LIVE",{12,38,96,18},11.5f,ink,true);
        label(g,"CEILING   "+juce::String(ceiling.getValue(),1)+(reading.studio?" dBTP":" dBFS"),
              {115,6,169,22},13.f,ink,true);
        label(g,reading.on?"GR    "+fmt(reading.gr)+" dB":juce::String("GR    OFF"),
              {297,6,148,22},13.f,ink,true);
        for(int i=0;i<24;++i){
            const auto colour=juce::Colour(i<12?0xff80d3c7:i<20?0xffe5bf84:0xffff7961);
            g.setColour(colour.withAlpha(reading.gr>i*5?1.f:.13f));g.fillRect(300+i*6,33,4,14);
        }
        const int values[]{reading.shortTerm,reading.integrated,reading.peak};
        const char* headings[]{"SHORT  /  LUFS","INT  /  LUFS","MAX  /  dBTP"};
        for(int i=0;i<3;++i){
            const int x=465+117*i;
            g.setColour(juce::Colour(0xff454544));g.fillRect(x,11,1,38);
            label(g,headings[i],{x,6,116,19},12.f,muted,true);
            const auto colour=i<2?cream:reading.peak>=0?juce::Colour(0xffff8266):teal;
            label(g,fmt(values[i]),{x,24,116,29},21.f,colour,true);
        }
    }
private:
    struct Reading {
        bool on{},studio{};
        int gr{},shortTerm{-2000},integrated{-2000},peak{-2000};
        bool operator==(const Reading&) const = default;
    } reading;
    ChimeraProcessor& processor;
    juce::TextButton limiter{"LIMITER"},reset{"RESET"};
    juce::Slider ceiling;
    std::unique_ptr<BA> limiterLink;
    std::unique_ptr<SA> ceilingLink;
};
class Panel final : public juce::Component,private juce::Timer {
public:
    explicit Panel(ChimeraProcessor& p):processor(p),monitor(p),buffer(p.parameters()){
        addAndMakeVisible(monitor);addAndMakeVisible(buffer);
        clearSolo.setComponentID("mixer.clearSolo");clearSolo.setName("Clear active solos");
        clearSolo.setTooltip("Clear solo on the active rigs and enabled DI. Preserve mutes, levels and inactive channels.");
        clearSolo.onClick=[this]{
            const auto& params=processor.parameters();
            const int count=1+juce::jlimit(0,2,juce::roundToInt(params.getRawParameterValue("mode")->load()));
            const auto release=[&](const juce::String& key){
                auto* solo=params.getParameter(key);
                if(solo->getValue()>.5f){solo->beginChangeGesture();solo->setValueNotifyingHost(0.f);solo->endChangeGesture();}
            };
            for(int i=1;i<=count;++i)release("solo"+juce::String(i));
            if(params.getRawParameterValue("mixDIOn")->load()>.5f)release("mixDISolo");
            refresh();
        };
        addAndMakeVisible(clearSolo);
        setComponentID("rigMixer");setName("Rig mixer");
        for(size_t i=0;i<strips.size();++i){auto& strip=strips[i];strip=std::make_unique<Strip>(p,int(i));addChildComponent(*strip);}
        auto& state=p.parameters();
        styleBox(mode,"mode","Rig routing");mode.addItemList({"CLASSIC","DUAL","MATRIX"},1);
        modeLink=std::make_unique<CA>(state,"mode",mode);addAndMakeVisible(mode);
        styleBox(dual,"dualtype","Dual routing");dual.addItemList({"BLEND","CROSSOVER"},1);
        dualLink=std::make_unique<CA>(state,"dualtype",dual);addChildComponent(dual);
        const char* ids[]{"cabblend1","dualblend","dualcross","x1","x2","lowampmix","postBlend"};
        for(size_t i=0;i<sliders.size();++i) {
            auto& s=sliders[i];bindSlider(s,links[i],state,ids[i]);s.setColour(juce::Slider::trackColourId,gold);s.setColour(juce::Slider::thumbColourId,cream);
            s.onValueChange=[this]{repaint(0,470,getWidth(),68);};addChildComponent(s);
        }
        setSize(940,606);processor.observeRigLevels(true);timerCallback();startTimerHz(25);
    }
    ~Panel() override {stopTimer();processor.observeRigLevels(false);}
    void resized() override {
        if(current<0)return;
        const int count=current+4;
        const int w=(getWidth()-24-8*(count-1))/count;
        int col=0;
        for(int i:{0,1,2,3,Strip::direct,Strip::master}){
            auto& strip=*strips[size_t(i)];const bool shown=i<=current+1 || i==Strip::direct || i==Strip::master;
            strip.setVisible(shown);
            if(shown){strip.setBounds(12+col*(w+8),62,w,405);++col;}
        }
        buffer.setBounds(105,4,450,53);
        clearSolo.setBounds(563,16,106,29);
        monitor.setBounds(12,535,getWidth()-24,60);
        mode.setBounds(getWidth()-137,16,125,29);dual.setBounds(getWidth()-263,16,119,29);dual.setVisible(current==1);
        for(size_t i=0;i<sliders.size();++i) {
            auto& s=sliders[i];const bool visible=i==6 || (current==0?i==0:current==1?i==(cross?2u:1u):(i>=3 && i<=5));
            s.setVisible(visible);
            const int n=i==6?3:current==2?int(i)-3:0;
            if(visible)s.setBounds(12+n*231,497,221,27);
        }
    }
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff0f1012));
        label(g,"MIXER",{7,5,94,27},21.f,gold,true);
        label(g,"PEAK  /  dBFS",{7,31,94,20},12.f,muted,true);
        const char* captions[]{"MIC A / B","RIG 1 / 2","LOW / HIGH","LOW / MID","MID / HIGH","LOW AMP","POST B"};
        for(size_t i=0;i<sliders.size();++i)if(sliders[i].isVisible()){
            const auto& s=sliders[i];const auto val=juce::roundToInt(s.getValue()*(i>=2 && i<=4?1.:100.));
            const auto caption=i==6 && !parallel?juce::String("POST  /  SERIAL")
                :i==0 || i==5?blendCaption()
                :juce::String(captions[i])+"    "+juce::String(val)+(i>=2 && i<=4?" Hz":"%");
            label(g,caption,{s.getX(),474,s.getWidth(),24},13.f,s.isEnabled()?gold:muted,true);
        }
        if(current!=2)label(g,"M   MUTE          S   SOLO          "+juce::String::fromUTF8("Ø")+"   POLARITY",{261,481,412,36},13.f,muted,true);
    }
    juce::String blendCaption() const {
        if(current==0){
            if(!cabOn)return "CAB OFF";
            if(route.offA)return "MIC B ONLY";
            if(route.offB)return "MIC A ONLY";
            const int percent=juce::roundToInt(route.blend*100.f);
            return "MIC A  "+juce::String(100-percent)+"%     B  "+juce::String(percent)+"%";
        }
        if(!ampOn)return "LOW AMP OFF";
        return "LOW AMP    "+juce::String(juce::roundToInt(sliders[5].getValue()*100.))+"%";
    }
    int reductionTenths() const noexcept {return monitor.reductionTenths();}
    bool truePeakMode() const noexcept {return monitor.truePeakMode();}
    void refresh() {
        const auto& params=processor.parameters();
        const auto on=[&](const char* id){return params.getRawParameterValue(id)->load()>.5f;};
        const int next=juce::jlimit(0,2,juce::roundToInt(params.getRawParameterValue("mode")->load()));
        const bool split=next==1 && on("dualtype"),ab=on("postParallel");
        const auto mics=processor.micRouting(0);
        const auto low=cabRoom::lowBlendState(processor);
        if(current!=next || cross!=split || parallel!=ab || low.ampEnabled!=ampOn || low.cabEnabled!=cabOn
           || route.offA!=mics.offA || route.offB!=mics.offB || route.blend!=mics.blend){
            const bool relayout=current!=next || cross!=split;
            current=next;cross=split;parallel=ab;route=mics;ampOn=low.ampEnabled;cabOn=low.cabEnabled;
            enableSlider(sliders[0],cabOn && !route.offA && !route.offB);
            enableSlider(sliders[5],ampOn);enableSlider(sliders[6],ab);
            if(relayout)resized();
            repaint(0,467,getWidth(),68);
        }
        clearSolo.setEnabled(on("solo1") || (current>=1 && on("solo2")) || (current==2 && on("solo3"))
                             || (on("mixDIOn") && on("mixDISolo")));
        monitor.refresh();
        for(auto& strip:strips)if(strip->isVisible())strip->refresh(current,cross,current==2 && low.effective<=0.f);
    }
private:
    void timerCallback() override {refresh();}
    ChimeraProcessor& processor;
    MasterMonitor monitor;
    InputBuffer buffer;
    juce::TextButton clearSolo{"CLEAR SOLO"};
    int current{-1};bool cross{},parallel{},ampOn{},cabOn{};
    CabMicRouting route{};
    std::array<std::unique_ptr<Strip>,6> strips;
    juce::ComboBox mode,dual;
    std::array<juce::Slider,7> sliders;
    std::unique_ptr<CA> modeLink,dualLink;
    std::array<std::unique_ptr<SA>,7> links;
};
class Window final : public juce::DialogWindow {
public:
    Window(ChimeraProcessor& p,juce::Component* owner)
        :juce::DialogWindow("Chimera / Mixer",juce::Colour(0xff0f1012),true) {
        setUsingNativeTitleBar(true);setContentOwned(new Panel(p),true);setResizable(false,false);
        centreAroundComponent(owner,getWidth(),getHeight());setVisible(true);
    }
    void closeButtonPressed() override {delete this;}
};
}
