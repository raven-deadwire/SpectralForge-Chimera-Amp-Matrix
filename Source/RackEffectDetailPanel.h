#pragma once
#include "PluginProcessor.h"
#include "NativeControlView.h"
#include "EffectSelectionCatalog.h"
#include "HardwareArtwork.h"
#include "EffectModelSync.h"

#include "PostReverbControls.h"
#include "PostMotionFaces.h"

// The reverb's tempo shape, drawn (docs/POST_REVERB_DECAY.md): the level the reverb follows through one pass of
// the shape at the set depth, a line for every quarter note, the tempo, and where the pass is now.
class ReverbShapeDisplay final : public juce::Component,private juce::Timer {
public:
    ReverbShapeDisplay(ChimeraProcessor& owner,int slotIndex):processor(owner),slot(slotIndex) {
        setComponentID(spectralforge::postSlotID(slot,"reverbShapeDisplay"));setInterceptsMouseClicks(false,false);
        setTitle("Reverb shape");setDescription("The level the reverb follows through one pass of the shape");
        for(int i=0;i<spectralforge::postReverbShapePerSlot;++i)values[(size_t)i]=processor.parameters().getRawParameterValue(spectralforge::reverbShapeID(slot,i));
        for(int i=0;i<spectralforge::postReverbShapeMorePerSlot;++i)more[(size_t)i]=processor.parameters().getRawParameterValue(spectralforge::reverbShapeMoreID(slot,i));
        for(int i=0;i<spectralforge::postReverbDrawPerSlot;++i)draw[(size_t)i]=processor.parameters().getRawParameterValue(spectralforge::reverbDrawID(slot,i));
        // DRAW (docs/POST_REVERB_DRAW.md): the switch for the drawn shape, in the display's top line. While it is on the display takes the mouse.
        addAndMakeVisible(drawButton);drawButton.setButtonText("DRAW");drawButton.setClickingTogglesState(true);drawButton.setComponentID(spectralforge::reverbDrawID(slot,0));
        drawButton.setTitle("Draw the reverb shape");drawButton.setTooltip("SHAPE / DRAW");
        drawAttachment=std::make_unique<juce::ParameterAttachment>(*processor.parameters().getParameter(spectralforge::reverbDrawID(slot,0)),[this](float value){drawButton.setToggleState(value>.5f,juce::dontSendNotification);});drawAttachment->sendInitialUpdate();
        drawButton.onClick=[this]{drawAttachment->setValueAsCompleteGesture(drawButton.getToggleState()?1.f:0.f);};
        read();setInterceptsMouseClicks(drawn,true);startTimerHz(30);
    }
    ~ReverbShapeDisplay() override {stopTimer();endDraw();}
    void resized() override {drawButton.setBounds(getWidth()/2-28,3,56,17);}
    // Drawing: the step under the point takes the level at its height. A gesture is opened for each step the first time it is touched and closed by endDraw.
    void drawAt(juce::Point<float> at) {
        if(!drawn)return;const auto area=plot();if(area.isEmpty())return;
        const int step=juce::jlimit(0,spectralforge::reverbShapeStepCount-1,int((at.x-area.getX())/area.getWidth()*float(spectralforge::reverbShapeStepCount)));
        const float level=juce::jlimit(0.f,1.f,(area.getBottom()-at.y)/area.getHeight());
        if(auto* parameter=processor.parameters().getParameter(spectralforge::reverbDrawID(slot,step+1))){if(!touched[(size_t)step]){touched[(size_t)step]=true;parameter->beginChangeGesture();}parameter->setValueNotifyingHost(level);}
        if(read())repaint();
    }
    void endDraw() {for(int step=0;step<spectralforge::reverbShapeStepCount;++step)if(touched[(size_t)step]){touched[(size_t)step]=false;if(auto* parameter=processor.parameters().getParameter(spectralforge::reverbDrawID(slot,step+1)))parameter->endChangeGesture();}}
    void mouseDown(const juce::MouseEvent& e) override {drawAt(e.position);}
    void mouseDrag(const juce::MouseEvent& e) override {drawAt(e.position);}
    void mouseUp(const juce::MouseEvent&) override {endDraw();}
    bool shownDrawn() const noexcept {return drawn;}
    float shownStep(int step) const noexcept {return steps[(size_t)juce::jlimit(0,spectralforge::reverbShapeStepCount-1,step)];}
    // What is drawn, for the tests.
    int shownShape() const noexcept {return shape;}
    float shownDepth() const noexcept {return depth;}
    int shownLength() const noexcept {return length;}
    float shownPosition() const noexcept {return position;}
    float shownLevel(double phase) const noexcept {return !drawn && shape==spectralforge::reverbShapeOff?1.f:1.f-depth*(1.f-spectralforge::reverbShapeCurved(drawn?spectralforge::reverbShapeDrawnLevel(steps,phase):spectralforge::reverbShapeLevel(shape,phase),curve));}
    bool shownInSeconds() const noexcept {return inSeconds;}
    float shownSeconds() const noexcept {return seconds;}
    float shownCurve() const noexcept {return curve;}
    // The lines drawn across the pass: one for every quarter note in bars, four parts in seconds.
    int shownDivisions() const noexcept {return inSeconds?4:juce::roundToInt(spectralforge::reverbShapeBeats[length]);}
    juce::Rectangle<float> plot() const noexcept {return getLocalBounds().toFloat().reduced(10.f,6.f).withTrimmedTop(18.f).withTrimmedBottom(4.f);}
    void refresh() {timerCallback();}
    void paint(juce::Graphics& g) override {
        const auto all=getLocalBounds().toFloat();
        g.setColour(juce::Colour(0xff0d1010));g.fillRoundedRectangle(all,4.f);g.setColour(juce::Colour(0xff2b302e));g.drawRoundedRectangle(all.reduced(.5f),4.f,1.f);
        const auto area=plot();const bool off=!drawn && shape==spectralforge::reverbShapeOff;
        const juce::Colour ink=off?juce::Colour(0xff6c706a):juce::Colour(0xffd0b386);
        g.setFont(juce::FontOptions(10.5f));g.setColour(juce::Colour(0xffa4a79f));
        g.drawText(inSeconds?juce::String("FREE"):juce::String(juce::roundToInt(tempo))+" BPM",juce::Rectangle<float>(area.getX(),4.f,60.f,16.f),juce::Justification::centredLeft);
        // The top line holds the tempo, the DRAW switch and the length; the shape's name is in the TYPE menu beside the display.
        g.drawText(off?juce::String("OFF"):inSeconds?juce::String(seconds,2)+" s":spectralforge::reverbShapeLengthChoices()[length],juce::Rectangle<float>(area.getRight()-64.f,4.f,64.f,16.f),juce::Justification::centredRight);
        const int beats=shownDivisions();
        g.setColour(juce::Colour(0xff2b302e));for(int beat=0;beat<=beats;++beat){const float x=area.getX()+area.getWidth()*float(beat)/float(beats);g.drawVerticalLine(juce::roundToInt(x),area.getY(),area.getBottom());}
        g.drawHorizontalLine(juce::roundToInt(area.getBottom()),area.getX(),area.getRight());
        // The drawn steps as they are set, behind the level they give once DEPTH and CURVE have acted.
        if(drawn){const float width=area.getWidth()/float(spectralforge::reverbShapeStepCount);g.setColour(ink.withAlpha(.22f));
            for(int step=0;step<spectralforge::reverbShapeStepCount;++step){const float height=area.getHeight()*juce::jlimit(0.f,1.f,steps[(size_t)step]);g.fillRect(area.getX()+width*float(step)+1.f,area.getBottom()-height,width-2.f,height);}}
        juce::Path line;const int points=juce::jmax(2,juce::roundToInt(area.getWidth()));
        for(int i=0;i<=points;++i){const double phase=juce::jmin(.999999,double(i)/double(points));const float x=area.getX()+area.getWidth()*float(i)/float(points),y=area.getBottom()-area.getHeight()*shownLevel(phase);if(i==0)line.startNewSubPath(x,y);else line.lineTo(x,y);}
        juce::Path fill=line;fill.lineTo(area.getRight(),area.getBottom());fill.lineTo(area.getX(),area.getBottom());fill.closeSubPath();
        g.setColour(ink.withAlpha(off?.08f:drawn?.06f:.18f));g.fillPath(fill);g.setColour(ink);g.strokePath(line,juce::PathStrokeType(1.6f));
        if(!off && position>=0.f){const float x=area.getX()+area.getWidth()*juce::jlimit(0.f,1.f,position);g.setColour(juce::Colour(0xffe1dbce));g.drawVerticalLine(juce::roundToInt(x),area.getY(),area.getBottom());
            g.fillEllipse(x-3.f,area.getBottom()-area.getHeight()*shownLevel(juce::jmin(.999999,double(position)))-3.f,6.f,6.f);}
    }
private:
    ChimeraProcessor& processor;int slot{};std::array<std::atomic<float>*,spectralforge::postReverbShapePerSlot> values{};std::array<std::atomic<float>*,spectralforge::postReverbShapeMorePerSlot> more{};
    int shape{},length{};float depth{1.f},position{-1.f},tempo{120.f},seconds{1.f},curve{0.f};bool inSeconds{};
    std::array<std::atomic<float>*,spectralforge::postReverbDrawPerSlot> draw{};std::array<float,16> steps{};bool drawn{};std::array<bool,16> touched{};
    juce::TextButton drawButton;std::unique_ptr<juce::ParameterAttachment> drawAttachment;
    bool read() {
        const int s=juce::jlimit(0,spectralforge::reverbShapeCount-1,juce::roundToInt(values[0]->load())),l=juce::jlimit(0,spectralforge::reverbShapeLengthCount-1,juce::roundToInt(values[2]->load()));
        const float d=juce::jlimit(0.f,1.f,values[1]->load()),where=processor.reverbShapePosition(slot),bpm=processor.currentTempo();
        const bool unit=more[0]->load()>.5f;const float time=more[1]->load(),bend=juce::jlimit(-1.f,1.f,more[2]->load());
        const bool changed=s!=shape || l!=length || d!=depth || where!=position || juce::roundToInt(bpm)!=juce::roundToInt(tempo) || unit!=inSeconds || time!=seconds || bend!=curve;
        shape=s;length=l;depth=d;position=where;tempo=bpm;inSeconds=unit;seconds=time;curve=bend;
        const bool on=draw[0]->load()>.5f;bool moved=on!=drawn;for(int step=0;step<spectralforge::reverbShapeStepCount;++step){const float v=draw[(size_t)step+1]->load();moved=moved || v!=steps[(size_t)step];steps[(size_t)step]=v;}
        if(on!=drawn){drawn=on;setInterceptsMouseClicks(drawn,true);if(!drawn)endDraw();}
        return changed || moved;
    }
    void timerCallback() override {if(read())repaint();}
};

// The three time/modulation processors retain their released parameter IDs.
// A second set of attachments lets the rack overview and ALL panel stay in sync.
class RackEffectDetailPanel final : public juce::Component,private juce::Timer {
public:
    // `slotIndex` 1: the POST second slot (docs/POST_SECOND_SLOTS.md).
    RackEffectDetailPanel(ChimeraProcessor& owner,int familyIndex,int slotIndex=0):processor(owner),family(familyIndex),slot(slotIndex) {
        setComponentID("postEffectDetail"+juce::String(family)+spectralforge::postSlotSuffix(slot));
        for(auto* label:{&title,&reference}){addAndMakeVisible(*label);label->setColour(juce::Label::textColourId,juce::Colour(0xffe1dbce));}
        title.setFont(juce::FontOptions(13.f,juce::Font::bold));reference.setFont(juce::FontOptions(11.f));
        title.setText(juce::String(spectralforge::modelFamilies[(size_t)family].category)+spectralforge::postSlotNumber(slot),juce::dontSendNotification);
        addAndMakeVisible(model);model.setComponentID(id(spectralforge::modelFamilies[(size_t)family].parameter));
        spectralforge::buildExtendedEffectMenu(*model.getRootMenu(),family);
        modelSync=std::make_unique<spectralforge::ExtendedEffectModelSync>(processor.parameters(),family,model,slot);
        model.onChange=[this]{refreshModel();};
        addAndMakeVisible(enabled);enabled.setClickingTogglesState(true);enabled.setComponentID(id(family==10?"choruson":family==1?"delayon":"reverbon"));
        addAndMakeVisible(physicalPower);
        physicalPower.onClick=[this]{enabled.triggerClick();};
        enabledAttachment=std::make_unique<juce::ParameterAttachment>(*processor.parameters().getParameter(enabled.getComponentID()),[this](float value){enabled.setToggleState(value>.5f,juce::dontSendNotification);enabled.setButtonText(value>.5f?"ON":"OFF");physicalPower.setToggleState(value>.5f,juce::dontSendNotification);repaint();});enabledAttachment->sendInitialUpdate();
        enabled.onClick=[this]{enabledAttachment->setValueAsCompleteGesture(enabled.getToggleState()?1.f:0.f);};
        const std::array<const char*,3> ids=family==10?std::array<const char*,3>{"chorusrate","chorusdepth","chorusmix"}:family==1?std::array<const char*,3>{"delaytime","delayfeedback","delaymix"}:std::array<const char*,3>{"reverbsize","reverbdamping","reverbmix"};
        const std::array<const char*,3> labels=family==10?std::array<const char*,3>{"RATE","DEPTH","MIX"}:family==1?std::array<const char*,3>{"TIME","FEEDBACK","MIX"}:std::array<const char*,3>{"SIZE","DAMPING","MIX"};
        for(int i=0;i<3;++i){auto control=std::make_unique<NativeControlView>();const auto& range=processor.parameters().getParameter(id(ids[(size_t)i]))->getNormalisableRange();control->bind(processor.parameters(),id(ids[(size_t)i]),labels[(size_t)i],title.getText(),0,{},range.start,range.end,range.interval,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
        if(family==1){auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),id("delaysync"),"TEMPO SYNC","DELAY",2,{"OFF","ON"},0,1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));controls.front()->slider.textFromValueFunction=[this](double value){const bool sync=processor.parameters().getRawParameterValue(id("delaysync"))->load()>.5f;return juce::String(sync?60000.0/processor.currentTempo():value,1)+" ms";};}
        if(family==10)controls.front()->slider.setTextValueSuffix(" Hz");
        if(family==2) {
            // DECAY, first in the first row (docs/POST_REVERB_DECAY.md): at its lowest SIZE sets the decay, as it always did.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbDecayID(slot),"DECAY",title.getText(),0,{},0,spectralforge::reverbDecayMaxSeconds,0,3);
             control->slider.setSkewFactorFromMidPoint(2.0);control->slider.textFromValueFunction=[](double value){return spectralforge::reverbDecayText(float(value));};
             control->slider.valueFromTextFunction=[](const juce::String& text){return text.trim().equalsIgnoreCase("SIZE")?0.0:text.getDoubleValue();};control->slider.updateText();
             control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.insert(controls.begin(),std::move(control));}
            // Shimmer, the rest of the first row (docs/POST_REVERB_SHIMMER.md): how much of it, and the interval it moves the note by.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShimmerID(slot,0),"AMOUNT","SHIMMER",0,{},0,1,0,3);control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShimmerID(slot,1),"INTERVAL","SHIMMER",1,spectralforge::reverbShimmerIntervalChoices(),0,spectralforge::reverbShimmerIntervalCount-1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            shapeDisplay=std::make_unique<ReverbShapeDisplay>(processor,slot);addAndMakeVisible(*shapeDisplay);
            // The reverb's second row (docs/POST_REVERB_CONTROLS.md): four knobs and the freeze switch.
            for(int i=0;i<spectralforge::postReverbControlsPerSlot;++i) {
                static constexpr std::array<const char*,spectralforge::postReverbControlsPerSlot> names{"PRE-DELAY","LOW CUT","TONE","WIDTH","FREEZE"};
                static constexpr std::array<const char*,spectralforge::postReverbControlsPerSlot> units{" ms"," Hz","","",""};
                static constexpr std::array<int,spectralforge::postReverbControlsPerSlot> decimals{0,0,2,2,0};
                const auto& spec=spectralforge::reverbControlSpecs[(size_t)i];const auto parameter=spectralforge::reverbControlID(slot,i);
                auto control=std::make_unique<NativeControlView>();
                control->bind(processor.parameters(),parameter,names[(size_t)i],title.getText(),spec.toggle?2:0,spec.toggle?juce::StringArray{"OFF","ON"}:juce::StringArray{},spec.minimum,spec.maximum,spec.toggle?1:0,3);
                if(!spec.toggle){control->slider.setTextValueSuffix(units[(size_t)i]);control->slider.setNumDecimalPlacesToDisplay(decimals[(size_t)i]);control->slider.setDoubleClickReturnValue(true,spec.initial);}
                addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            // The small line over each control names its group: SHAPE for the tempo shape's seven, CHARACTER for the converter, dirt and drift.
            // The third row: the shape, bars or seconds and its length in each (docs/POST_REVERB_SHAPE.md, docs/POST_REVERB_SHAPE_MORE.md),
            // with the converter of docs/POST_REVERB_CHARACTER.md at its end, over the character's two knobs in the fourth row.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeID(slot,0),"TYPE","SHAPE",1,spectralforge::reverbShapeChoices(),0,spectralforge::reverbShapeCount-1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeMoreID(slot,0),"UNIT","SHAPE",1,spectralforge::reverbShapeUnitChoices(),0,1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeID(slot,2),"LENGTH","SHAPE",1,spectralforge::reverbShapeLengthChoices(),0,spectralforge::reverbShapeLengthCount-1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeMoreID(slot,1),"SECONDS","SHAPE",0,{},spectralforge::reverbShapeMinSeconds,spectralforge::reverbShapeMaxSeconds,0,3);control->slider.setSkewFactorFromMidPoint(1.0);control->slider.setTextValueSuffix(" s");control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,1.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbCharacterID(slot,0),"CONVERTER","CHARACTER",1,spectralforge::reverbConverterChoices(),0,spectralforge::reverbConverterCount-1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            // The fourth row: how deep the shape goes, how its level is bent, how far the tone follows it; then the character's dirt and drift.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeID(slot,1),"DEPTH","SHAPE",0,{},0,1,0,3);control->slider.setDoubleClickReturnValue(true,1.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeMoreID(slot,2),"CURVE","SHAPE",0,{},-1,1,0,3);control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbShapeMoreID(slot,3),"MORPH","SHAPE",0,{},-1,1,0,3);control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            for(int i=1;i<spectralforge::postReverbCharacterPerSlot;++i){auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbCharacterID(slot,i),i==1?"DIRT":"DRIFT","CHARACTER",0,{},0,1,0,3);
                control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            // The fifth row (docs/POST_REVERB_KEY.md): how much the reverb rings in the key, the key, its tuning and how narrowly it rings.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyID(slot,0),"AMOUNT","KEY",0,{},0,1,0,3);control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyID(slot,1),"ROOT","KEY",1,spectralforge::reverbKeyRootChoices(),0,11,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyID(slot,2),"SCALE","KEY",1,spectralforge::reverbKeyScaleChoices(),0,spectralforge::reverbKeyScaleCount-1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyID(slot,3),"TUNE","KEY",0,{},-50,50,0,3);control->slider.setTextValueSuffix(" ct");control->slider.setNumDecimalPlacesToDisplay(0);control->slider.setDoubleClickReturnValue(true,0.0);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyID(slot,4),"RING","KEY",0,{},0,1,0,3);control->slider.setNumDecimalPlacesToDisplay(2);control->slider.setDoubleClickReturnValue(true,0.5);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            // The key from MIDI (docs/POST_REVERB_KEY_MIDI.md): the notes played give the key in place of ROOT and SCALE.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyMidiID(slot),"FROM MIDI","KEY",2,{"OFF","ON"},0,1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
            // The key found from the playing (docs/POST_REVERB_KEY_AUTO.md): the key heard stands in for ROOT and SCALE once one is found.
            {auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::reverbKeyAutoID(slot),"AUTO","KEY",2,{"OFF","ON"},0,1,1,3);addAndMakeVisible(*control);controls.push_back(std::move(control));}
        }
        if(family==2) {
            // Which row or tab each control belongs to, by its parameter.
            const auto view=[this](const juce::String& parameter)->NativeControlView*{for(auto& control:controls)if(control->getComponentID()==parameter+"_control")return control.get();jassertfalse;return nullptr;};
            mainViews[0]={view(spectralforge::reverbDecayID(slot)),view(id("reverbsize")),view(id("reverbdamping")),view(id("reverbmix"))};
            for(int i=0;i<spectralforge::postReverbControlsPerSlot;++i)mainViews[1].push_back(view(spectralforge::reverbControlID(slot,i)));
            typeView=view(spectralforge::reverbShapeID(slot,0));lengthView=view(spectralforge::reverbShapeID(slot,2));secondsView=view(spectralforge::reverbShapeMoreID(slot,1));
            tabViews[shapeTab]={typeView,view(spectralforge::reverbShapeMoreID(slot,0)),lengthView,secondsView,view(spectralforge::reverbShapeID(slot,1)),view(spectralforge::reverbShapeMoreID(slot,2)),view(spectralforge::reverbShapeMoreID(slot,3))};
            for(int i=0;i<spectralforge::postReverbCharacterPerSlot;++i)tabViews[characterTab].push_back(view(spectralforge::reverbCharacterID(slot,i)));
            for(int i=0;i<spectralforge::postReverbShimmerPerSlot;++i)tabViews[characterTab].push_back(view(spectralforge::reverbShimmerID(slot,i)));
            for(int i=0;i<spectralforge::postReverbKeyPerSlot;++i)tabViews[keyTab].push_back(view(spectralforge::reverbKeyID(slot,i)));
            tabViews[keyTab].push_back(view(spectralforge::reverbKeyMidiID(slot)));tabViews[keyTab].push_back(view(spectralforge::reverbKeyAutoID(slot)));
            addChildComponent(keyFound);keyFound.setComponentID(id("reverbKeyFound"));keyFound.setJustificationType(juce::Justification::centredLeft);keyFound.setColour(juce::Label::textColourId,reference.findColour(juce::Label::textColourId));keyFound.setFont(reference.getFont());
            rootView=view(spectralforge::reverbKeyID(slot,1));scaleView=view(spectralforge::reverbKeyID(slot,2));
            static constexpr std::array<const char*,reverbTabCount> names{"SHAPE","CHARACTER","KEY"};
            for(int t=0;t<reverbTabCount;++t){auto& button=tabButtons[(size_t)t];addAndMakeVisible(button);button.setComponentID(id("reverbTab"+juce::String(t)));button.setName(names[(size_t)t]);button.setButtonText(names[(size_t)t]);
                button.setClickingTogglesState(false);button.setTooltip(juce::String("REVERB / ")+names[(size_t)t]);button.onClick=[this,t]{showTab(t);};}
            showTab(lastTab()[(size_t)juce::jlimit(0,spectralforge::postSlotCount-1,slot)]);
        }
        refreshModel();setSize(740,stage().getBottom()+(family==2?364:0));timerCallback();startTimerHz(15);
    }
    ~RackEffectDetailPanel() override {stopTimer();setLookAndFeel(nullptr);}
    void paint(juce::Graphics& g) override {
        g.fillAll(juce::Colour(0xff171b1b));
        g.setGradientFill({juce::Colour(0xff292c2e),0,0,juce::Colour(0xff151719),0,78,false});
        g.fillRect(0,0,getWidth(),78);
        g.setColour(juce::Colour(0xffc5a576));g.fillRect(8,11,2,54);
        const auto area=stage().toFloat();
        g.setGradientFill({juce::Colour(0xff313032),area.getCentre(),juce::Colour(0xff100f11),area.getTopLeft(),true});
        g.fillRect(area);
        g.setOrigin(origin());
        g.setColour(juce::Colour(0x77000000));
        g.fillRoundedRectangle(face.body.toFloat().translated(2,5).expanded(2),6);
        spectralforge::postMotion::plate(g,face);
        spectralforge::postMotion::readouts(g,face,peakDb,displayText);
        spectralforge::pedalStudio::pilot(g,face.lamp.toFloat(),enabled.getToggleState());
    }
    // The reverb's tabs (docs/POST_REVERB_TABS.md).
    enum ReverbTab {shapeTab=0,characterTab,keyTab,reverbTabCount};
    int shownTab() const noexcept {return tab;}
    void showTab(int which) {
        tab=juce::jlimit(0,reverbTabCount-1,which);if(family==2)lastTab()[(size_t)juce::jlimit(0,spectralforge::postSlotCount-1,slot)]=tab;
        for(int t=0;t<reverbTabCount;++t){tabButtons[(size_t)t].setToggleState(t==tab,juce::dontSendNotification);for(auto* view:tabViews[(size_t)t])view->setVisible(t==tab);}
        if(shapeDisplay)shapeDisplay->setVisible(tab==shapeTab);keyFound.setVisible(family==2 && tab==keyTab);
    }
    // Whether a tab's controls are doing something to the sound, for the mark beside its name.
    bool tabActive(int which) const {
        const auto value=[this](const juce::String& parameter){return processor.parameters().getRawParameterValue(parameter)->load();};
        if(which==shapeTab)return value(spectralforge::reverbShapeID(slot,0))>.5f || value(spectralforge::reverbDrawID(slot,0))>.5f;
        if(which==characterTab)return value(spectralforge::reverbCharacterID(slot,0))>.5f || value(spectralforge::reverbCharacterID(slot,1))>0.f || value(spectralforge::reverbCharacterID(slot,2))>0.f || value(spectralforge::reverbShimmerID(slot,0))>0.f;
        return value(spectralforge::reverbKeyID(slot,0))>0.f;
    }
    void resized() override {
        title.setBounds(18,8,260,18);model.setBounds(18,29,330,25);reference.setBounds(18,54,getWidth()-36,18);enabled.setBounds(getWidth()-104,24,85,28);
        const auto row=[this](const std::vector<NativeControlView*>& views,int y){if(views.empty())return;const int cell=(getWidth()-32)/int(views.size());for(size_t i=0;i<views.size();++i)views[i]->setBounds(16+int(i)*cell,y,cell-8,154);};
        if(face.body.isEmpty())return;
        physicalPower.setBounds(face.power+origin());
        int cell=0;
        auto place=[&](NativeControlView& control) {
            control.setBounds(face.cells[size_t(cell)]+origin());
            ++cell;
        };
        if(family!=2){for(auto& c:controls)place(*c);return;}
        for(auto& views:mainViews)for(auto* c:views)place(*c);
        const auto base=stage().getBottom();
        for(int t=0;t<reverbTabCount;++t)tabButtons[(size_t)t].setBounds(16+t*150,base+8,142,26);
        if(shapeDisplay)shapeDisplay->setBounds(16,base+44,getWidth()-32,150);
        row(tabViews[shapeTab],base+202);row(tabViews[characterTab],base+44);row(tabViews[keyTab],base+44);
        keyFound.setBounds(20,base+204,getWidth()-40,20);
    }
private:
    ChimeraProcessor& processor;int family{},slot{};
    spectralforge::postMotion::Plan face;
    spectralforge::postMotion::PowerButton physicalPower;
    juce::Rectangle<int> stage() const {return {0,78,getWidth(),face.body.getHeight()+28};}
    juce::Point<int> origin() const {return stage().getCentre()-face.body.getCentre();}
    juce::String id(const juce::String& x) const {return spectralforge::postSlotID(slot,x);}juce::Label title,reference,keyFound;juce::ComboBox model;juce::TextButton enabled;
    std::unique_ptr<spectralforge::ExtendedEffectModelSync> modelSync;
    std::unique_ptr<juce::ParameterAttachment> enabledAttachment;std::vector<std::unique_ptr<NativeControlView>> controls;std::unique_ptr<ReverbShapeDisplay> shapeDisplay;
    std::array<std::vector<NativeControlView*>,2> mainViews;std::array<std::vector<NativeControlView*>,reverbTabCount> tabViews;std::array<juce::TextButton,reverbTabCount> tabButtons;
    NativeControlView* typeView{};NativeControlView* lengthView{};NativeControlView* secondsView{};NativeControlView* rootView{};NativeControlView* scaleView{};int tab{};
    // The tab last chosen for each slot's reverb, kept while the plugin is loaded: a view of the window, not part of the project.
    static std::array<int,spectralforge::postSlotCount>& lastTab() {static std::array<int,spectralforge::postSlotCount> chosen{};return chosen;}
    float peakDb=-60.f;
    juce::String displayText;
    void refreshReadouts() {
        const float level=processor.postModuleLevel(family==10?3:family==1?4:5,slot);
        const float db=std::round(10.f*juce::Decibels::gainToDecibels(level,-60.f))*.1f;
        if(!juce::approximatelyEqual(db,peakDb)){peakDb=db;repaint((face.meter+origin()).expanded(2));}
        if(!face.display.isEmpty() && !controls.empty()) {
            auto& slider=controls.front()->slider;
            const auto text=slider.getTextFromValue(slider.getValue());
            if(text!=displayText){displayText=text;repaint((face.display+origin()).expanded(2));}
        }
    }
    void timerCallback() override {
        if(model.getSelectedId()!=face.model+1)refreshModel();
        refreshReadouts();
        // The reverb shape's length is set in bars or in seconds: the one not in use is greyed. TYPE is not read while the shape is drawn.
        // A tab whose controls are acting on the sound carries a mark, so that it is not missed while another tab is shown.
        if(family==2 && typeView && lengthView && secondsView){const bool seconds=processor.parameters().getRawParameterValue(spectralforge::reverbShapeMoreID(slot,0))->load()>.5f;lengthView->choice.setEnabled(!seconds);secondsView->slider.setEnabled(seconds);
            typeView->choice.setEnabled(processor.parameters().getRawParameterValue(spectralforge::reverbDrawID(slot,0))->load()<.5f);
            // ROOT and SCALE are not read once the key comes from MIDI and a note has been played: they are greyed then, and tell which notes were.
            // ROOT and SCALE are not read once the key comes from MIDI and a note has been played, or once AUTO has found a key: they are
            // greyed then, and tell which notes or which key. The notes played come before the key found, as in the reverb.
            if(rootView && scaleView){const int notes=processor.reverbKeyNotesPlayed();const bool fromMidi=processor.parameters().getRawParameterValue(spectralforge::reverbKeyMidiID(slot))->load()>.5f && notes!=0;
                const bool autoOn=processor.parameters().getRawParameterValue(spectralforge::reverbKeyAutoID(slot))->load()>.5f;const int found=autoOn?processor.reverbKeyFound(slot):-1;const bool fromFound=!fromMidi && found>=0;
                rootView->choice.setEnabled(!fromMidi && !fromFound);scaleView->choice.setEnabled(!fromMidi && !fromFound);
                juce::String played;if(fromMidi)for(int note=0;note<12;++note)if((notes>>note)&1)played+=(played.isEmpty()?"":" ")+spectralforge::reverbKeyRootChoices()[note];
                const auto tip=fromMidi?"KEY / from MIDI: "+played:fromFound?"KEY / found: "+spectralforge::reverbKeyFoundName(found):juce::String("KEY / ROOT");
                if(rootView->choice.getTooltip()!=tip){rootView->choice.setTooltip(tip);scaleView->choice.setTooltip(fromMidi||fromFound?tip:juce::String("KEY / SCALE"));}
                const auto line=!autoOn?juce::String():found<0?juce::String("AUTO: listening for the key"):"AUTO: "+spectralforge::reverbKeyFoundName(found)+(fromMidi?" (the notes from MIDI are in use)":"");
                if(keyFound.getText()!=line)keyFound.setText(line,juce::dontSendNotification);}
            for(int t=0;t<reverbTabCount;++t){const auto text=tabButtons[(size_t)t].getName()+(tabActive(t)?juce::String::fromUTF8(" \xe2\x97\x8f"):juce::String());if(tabButtons[(size_t)t].getButtonText()!=text)tabButtons[(size_t)t].setButtonText(text);}}
        if(family==1 && !controls.empty()){controls.front()->slider.setEnabled(processor.parameters().getRawParameterValue(id("delaysync"))->load()<.5f);controls.front()->slider.updateText();}}
    void refreshModel(){
        const int selected=juce::jmax(0,model.getSelectedId()-1);
        reference.setText(juce::String::fromUTF8(spectralforge::modelInfo(family,selected).character),juce::dontSendNotification);
        reference.setTooltip(reference.getText());
        face=spectralforge::postMotion::plan(family,selected);
        int cell=0;
        auto prepare=[&](NativeControlView& c){
            c.setHardware(juce::Colour(face.lettering(cell)),spectralforge::postMotion::style(face),face.fader(cell));
            ++cell;
        };
        if(family==2) {for(auto& views:mainViews)for(auto* c:views)prepare(*c);}
        else for(auto& c:controls)prepare(*c);
        if(getWidth()>0)resized();
        refreshReadouts();
        repaint();
    }
};
