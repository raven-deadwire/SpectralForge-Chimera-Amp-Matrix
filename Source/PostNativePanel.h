#pragma once
#include "AccessibleViewport.h"
#include "PluginProcessor.h"
#include "PostNativeCatalog.h"
#include "NativeControlView.h"
#include "AmpSelector.h"
#include "HardwareArtwork.h"
#include "UIRefresh.h"
#include "DynamicsSpectrumPanel.h"
#include "PostRackSurface.h"
#include "PostRackHeader.h"
#include "PostOutboardSurface.h"

class PostNativePanel final : public juce::Component {
public:
    // `slotIndex` 1: the section's second POST slot (docs/POST_SECOND_SLOTS.md),
    // the same panel on its "slot2_" parameters.
    PostNativePanel(ChimeraProcessor& owner,int sectionIndex,bool expanded=false,int slotIndex=0):processor(owner),section(sectionIndex),slot(slotIndex),detailed(expanded) {
        setComponentID("postNativePanel"+juce::String(section)+spectralforge::postSlotSuffix(slot));
        for(auto* label:{&title,&reference,&meterLabel,&sourceStatus}) {addAndMakeVisible(*label);label->setColour(juce::Label::textColourId,juce::Colour(0xffe1dbce));}
        sourceStatus.setComponentID("postCompressorStatus");sourceStatus.setFont(juce::FontOptions(10.5f));sourceStatus.setVisible(detailed && section==0 && slot==0);
        title.setFont(juce::FontOptions(detailed?11.f:15.f,juce::Font::bold));
        reference.setFont(juce::FontOptions(detailed?10.5f:11.5f));
        meterLabel.setFont(detailed?juce::FontOptions(11.f):juce::FontOptions(11.5f,juce::Font::bold));
        reference.setComponentID("postNativeReference"+juce::String(section)+suffix());reference.setMinimumHorizontalScale(1.f);
        title.setText(juce::String(section==0?"BUS COMPRESSOR":section==1?"PREAMPLIFIER":"EQUALIZER")+spectralforge::postSlotNumber(slot),juce::dontSendNotification);
        addAndMakeVisible(model);addAndMakeVisible(bypass);addAndMakeVisible(viewport);addAndMakeVisible(expand);
        expand.setButtonText("ALL");expand.setComponentID("postExpand"+juce::String(section)+suffix());expand.setTooltip(section==0?"Open all compressor controls with its live input/output spectrum":"Open all processor controls");expand.setVisible(!detailed);
        expand.onClick=[this]{openDetails();};
        model.setComponentID(pid(spectralforge::postNativeModelID(section)));model.setName(title.getText()+" model");
        for(int m=0;m<spectralforge::postNativeModelsPerSection;++m)model.addItem(juce::String::fromUTF8(spectralforge::postNativeModel(section,m).name),m+1);
        bypass.setClickingTogglesState(true);
        if(!detailed){bypass.getProperties().set("pedalPower",true);bypass.setColour(juce::TextButton::buttonColourId,juce::Colour(0xff41654c));bypass.setColour(juce::TextButton::buttonOnColourId,juce::Colour(0xff353a39));bypass.setColour(juce::TextButton::textColourOffId,juce::Colour(0xffe1dbce));bypass.setColour(juce::TextButton::textColourOnId,juce::Colour(0xffb1b5b3));}
        // Models 0-2 use the released selector (extension 0); 3-5 set the
        // appended extension and leave the released selector untouched.
        model.onChange=[this]{model.acceptSelection();processor.activateNativePost(section,slot);const int chosen=model.getSelectedId()-1;
            const auto write=[this](const juce::String& id,float value){if(auto* parameter=processor.parameters().getParameter(id)){parameter->beginChangeGesture();parameter->setValueNotifyingHost(parameter->convertTo0to1(value));parameter->endChangeGesture();}};
            if(chosen<spectralforge::postNativeReleasedModelsPerSection){write(pid(spectralforge::postNativeModelID(section)),(float)chosen);write(pid(spectralforge::postNativeModelExtensionID(section)),0.f);}
            else write(pid(spectralforge::postNativeModelExtensionID(section)),(float)(chosen-spectralforge::postNativeReleasedModelsPerSection+1));
            refresh();};
        bypass.onClick=[this]{processor.activateNativePost(section,slot);if(bypassAttachment)bypassAttachment->setValueAsCompleteGesture(bypass.getToggleState()?1.f:0.f);updateBypass();};
        viewport.setComponentID("postNativeViewport"+juce::String(section)+suffix());content.setComponentID("postNativeControls"+juce::String(section)+suffix());
        viewport.setViewedComponent(&content,false);viewport.setScrollBarsShown(true,false);viewport.setScrollBarThickness(9);
        meterLabel.setJustificationType(juce::Justification::centred);
        meterLabel.setBorderSize(juce::BorderSize<int>(0));
        if(!detailed) {
            meterLabel.toFront(false);
            meterLabel.setInterceptsMouseClicks(false,false);
        }
        if(detailed) {
            content.addAndMakeVisible(meterLabel);
            meterLabel.setColour(juce::Label::textColourId,juce::Colour(0xffffdea6));
            meterLabel.setColour(juce::Label::backgroundColourId,juce::Colour(0xff141617));
        }
        if(detailed && section==0 && slot==0) {   // the spectrum analyses slot 1 only
            spectrum=std::make_unique<spectralforge::DynamicsSpectrumPanel>(processor.dynamicsAnalysis(),processor.eqCaptureBoundary());
            spectrum->setComponentID("postCompressorSpectrum");spectrum->setStage(spectralforge::DynamicsStage::postCompressor);
            spectrum->setPostNativeSource(1);
            addAndMakeVisible(*spectrum);
        }
    }
    ~PostNativePanel() override {if(dialog)delete dialog.getComponent();setLookAndFeel(nullptr);}
    int selectedModel() const noexcept {return currentModel<0?0:currentModel;}
    int selectedFromParameters() const {
        const auto raw=[this](const juce::String& id){const auto* value=processor.parameters().getRawParameterValue(id);return value?value->load():0.f;};
        return spectralforge::postNativeSelectedModel(raw(pid(spectralforge::postNativeModelID(section))),raw(pid(spectralforge::postNativeModelExtensionID(section))));
    }
    void openDetails() {
        if(detailed){toFront(true);return;}
        if(dialog){dialog->toFront(true);return;}
        // Navigation only. Attachments initialise without enabling native POST
        // or sending parameter gestures; actual control edits retain activation.
        refresh();auto* full=new PostNativePanel(processor,section,true,slot);
        full->setLookAndFeel(&getLookAndFeel());full->setSize(1000,section==0 && slot==0?762:500);full->refresh();
        juce::DialogWindow::LaunchOptions options;options.content.setOwned(full);
        options.dialogTitle=title.getText()+" / "+juce::String::fromUTF8(spectralforge::postNativeModel(section,selectedModel()).name);
        options.dialogBackgroundColour=juce::Colour(0xff171b1b);options.useNativeTitleBar=true;
        options.escapeKeyTriggersCloseButton=true;options.resizable=false;options.componentToCentreAround=this;
        dialog=options.launchAsync();spectralforge::ui::fitScrollableDialog(dialog);
    }
    void refreshIfNeeded() {
        if(dialog)if(auto* full=dynamic_cast<PostNativePanel*>(spectralforge::ui::dialogContent(*dialog)))full->refreshIfNeeded();
        if(!spectralforge::ui::visible(*this)){refreshKey.dirty=true;return;}
        if(refreshKey.update(selectedFromParameters()))refresh();
        else refreshMeter();
    }
    uint64_t stateRefreshCount() const noexcept {return refreshCount;}
    uint64_t meterRefreshCount() const noexcept {return meterCount;}
    void refresh() {
        ++refreshCount;
        const int nextModel=selectedFromParameters();
        if(currentModel!=nextModel) {
            currentModel=nextModel;const auto& spec=spectralforge::postNativeModel(section,currentModel);model.resetSyncExplicit(currentModel+1);
            // Provenance stays in the catalog; the public caption explains the processor.
            reference.setText(spectralforge::postNativeDescription(section,currentModel),juce::dontSendNotification);reference.setTooltip(reference.getText());
            bypassAttachment.reset();bypass.setComponentID(pid(spectralforge::postNativeBypassID(section,currentModel)));
            if(auto* parameter=processor.parameters().getParameter(pid(spectralforge::postNativeBypassID(section,currentModel)))) {
                bypassAttachment=std::make_unique<juce::ParameterAttachment>(*parameter,[this](float v){bypass.setToggleState(v>.5f,juce::dontSendNotification);updateBypass();});bypassAttachment->sendInitialUpdate();
            }
            controls.clear();
            for(int i=0;i<spec.controlCount;++i) {
                const auto& c=spec.controls[(size_t)i];auto control=std::make_unique<NativeControlView>();
                control->bind(processor.parameters(),pid(spectralforge::postNativeControlID(section,currentModel,i)),juce::String::fromUTF8(c.label),c.connected?"PANEL":"HARDWARE ONLY",
                    c.kind==spectralforge::PostNativeControlKind::knob?0:c.kind==spectralforge::PostNativeControlKind::choice?1:2,
                    juce::StringArray::fromTokens(juce::String::fromUTF8(c.options),"|",{}),c.minimum,c.maximum,c.interval,spectralforge::art::rackStyle(section+7,currentModel).knobStyle);
                if(c.kind==spectralforge::PostNativeControlKind::knob) {
                    const juce::String key(c.id);
                    if(section==0&&currentModel==1&&(key=="attack"||key=="release"))control->showHardwarePosition(1,7);
                    else if(section==2&&currentModel==2)control->showHardwarePosition();
                    else if(key.contains("frequency"))control->slider.setTextValueSuffix(" Hz");
                    else if(key.contains("gain")||key=="input"||key=="output"||key=="makeup"||key=="trim")control->slider.setTextValueSuffix(" dB");
                }
                control->setEnabled(c.connected);const auto note=juce::String::fromUTF8(c.note).replace("Digital implementation range; hardware taper uncalibrated.","").trim();const auto tooltip=juce::String::fromUTF8(c.label)+(note.isEmpty()?"":"\n"+note);control->label.setTooltip(tooltip);control->slider.setTooltip(tooltip);control->choice.setTooltip(tooltip);control->toggle.setTooltip(tooltip);
                control->activate=[this]{processor.activateNativePost(section,slot);};content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            for(int i=0;i<2;++i) {
                auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),i?pid(spectralforge::postNativeLevelID(section,currentModel)):pid(spectralforge::postNativeTrimID(section,currentModel)),i?"OUTPUT LEVEL":"INPUT TRIM","CHIMERA",0,{},-24,24,.01,3);
                control->slider.setTextValueSuffix(" dB");control->activate=[this]{processor.activateNativePost(section,slot);};content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            const auto front=frontControls();
            const auto face=spectralforge::outboard::layout(section,currentModel);
            if(detailed)content.select(section,currentModel);
            for(size_t i=0;i<controls.size();++i) {
                auto& control=*controls[i];
                const bool trim=int(i)>=spec.controlCount;
                control.setCompact(!detailed || trim);
                control.setHardware(detailed && trim?juce::Colour(0xfff2ebdc):face.ink,trim?3:face.styles[i]);
                control.setVisible(detailed || (std::find(front.begin(),front.end(),(int)i)!=front.end()));
                if(!detailed) {
                    if(section==1 && currentModel==2 && (i==1 || i==9))
                        control.label.setText(i==1?"MIC GAIN":"INST GAIN",juce::dontSendNotification);
                    if(section==2 && currentModel==2 && !trim) {
                        const auto label=juce::String::fromUTF8(spec.controls[i].label);
                        if(label=="BOOST" || label=="ATTEN") {
                            const bool low=juce::String(spec.controls[i].id).startsWith("lf_");
                            control.label.setText((low?"LOW ":"HIGH ")+label,juce::dontSendNotification);
                        }
                    }
                }
            }
            if(spectrum)spectrum->sourceChanged();
            viewport.setViewPosition(0,0);resized();repaint();
        }
        model.syncSelectedId(nextModel+1);
        refreshMeter();
    }
    void refreshMeter() {
        ++meterCount;
        const bool nativeActive=processor.parameters().getRawParameterValue(pid(spectralforge::postNativeModeID(section)))->load()>.5f;
        if(spectrum) {
            if(sourceNativeKey.update(nativeActive?1:0)) {
                spectrum->sourceChanged();sourceStatus.setText(nativeActive?"NATIVE COMPRESSOR SOURCE ACTIVE":"NATIVE COMPRESSOR INACTIVE / stored controls",juce::dontSendNotification);
            }
        }
        if(section==0 && !nativeActive) {
            updateNeedle(-1.f);
            const juce::String inactive=detailed?"SOURCE INACTIVE":"INACTIVE";
            if(meterText.update(inactive))meterLabel.setText(inactive,juce::dontSendNotification);
            if(meterUnit.update("inactive"))meterLabel.setTooltip("Stored native compressor controls; the native source is inactive.");
            return;
        }
        juce::String label="OUT ",unit=" dBFS";bool meterOff=false;
        const auto meterChoice=[this](int control){if(const auto* p=processor.parameters().getRawParameterValue(pid(spectralforge::postNativeControlID(section,currentModel,control))))return(int)p->load();return 0;};
        if(section==0){label="GR ";unit=" dB";
            if(currentModel==1){const int mode=meterChoice(6);meterOff=mode==3;if(mode==1 || mode==2){label=mode==1?"+4 ":"+8 ";unit=" VU";}}
            if(currentModel==2){const int mode=meterChoice(3);if(mode!=1){label=mode==0?"+4 ":"+10 ";unit=" VU";}}
            if(currentModel==3 && meterChoice(9)!=1){label=meterChoice(9)==0?"IN ":"OUT ";unit=" dBFS";}
        }else if(section==1 && currentModel==2)label=meterChoice(11)?"POST ":"INPUT ";
        // -120 is the empty reading. No compressor reduces that far, so it means 0 dB here.
        float reading=processor.postNativeMeter(section,slot);if(unit==" dB" && reading<=-120.f)reading=0;
        const auto caption=meterOff?juce::String("METER OFF"):label+juce::String(reading,1)+unit;
        // The arc is a relative indicator. The adjacent readout carries units.
        const float needle=unit==" VU"?(reading+20.f)/23.f:unit==" dB"?(reading+20.f)/20.f:(reading+60.f)/60.f;
        updateScale(unit==" VU"?"VU":unit==" dB"?"GR":"dBFS");
        updateNeedle(meterOff || !std::isfinite(reading)?-1.f:juce::jlimit(0.f,1.f,needle));
        if(meterText.update(caption))meterLabel.setText(caption,juce::dontSendNotification);
        if(meterUnit.update(unit))meterLabel.setTooltip(unit==" VU"?"Digital VU reference: +4 dBu = -18 dBFS. Hardware meter calibration is not reproduced.":"Live processor meter");
    }
    void paint(juce::Graphics& g) override {
        if(!detailed) {
            g.setColour(juce::Colour(0xff171b1b).withAlpha(.9f));g.fillRoundedRectangle(getLocalBounds().toFloat(),4);
            constexpr int x=spectralforge::postHardware::faceX;
            spectralforge::postHardware::rack(g,{x,0,float(getWidth()-x),spectralforge::postHardware::stripHeight},section+7,selectedModel(),compactNeedle,compactScale);
            spectralforge::postHardware::paintRackStatus(g,juce::Colour(0xffc4a678),
                bypass.getToggleState()?juce::Colour(0xff3a3a34):juce::Colour(0xffa5c1a0));
            return;
        }
        g.setColour(juce::Colour(0xff171b1b));g.fillRoundedRectangle(getLocalBounds().toFloat(),5);
        g.setGradientFill({juce::Colour(0xff292c2e),0,0,juce::Colour(0xff151719),0,80,false});
        g.fillRect(0,0,getWidth(),80);
        g.setColour(juce::Colour(0xffc5a576));g.fillRect(8,11,2,54);
        g.setColour(juce::Colour(0xff3a3a34));g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(.5f),5,1);
    }
    void resized() override {
        if(!detailed) {
            spectralforge::postHardware::layoutRackHeader(title,model,reference,bypass,expand);
            constexpr int x=spectralforge::postHardware::faceX;
            const auto strip=spectralforge::postHardware::stripFor(section+7,selectedModel());
            meterLabel.setBounds(strip.readout().translated(x,0));
            meterLabel.setColour(juce::Label::textColourId,spectralforge::postHardware::stripMeter::phosphor(strip.instrument));
            viewport.setBounds(x,0,getWidth()-x,spectralforge::postHardware::stripHeight);viewport.setScrollBarsShown(false,false);
            auto front=frontControls();
            const auto face=spectralforge::outboard::layout(section,selectedModel());
            const int n=spectralforge::postNativeModel(section,selectedModel()).controlCount;
            const auto key=[&](int i){return i<n?face.controls[size_t(i)].getCentreX():960+i;};
            std::stable_sort(front.begin(),front.end(),[&](int a,int b){return key(a)<key(b);});
            jassert(int(front.size())==strip.count);
            for(size_t i=0;i<front.size() && i<strip.cells.size();++i)
                if(juce::isPositiveAndBelow(front[i],(int)controls.size()))
                    controls[size_t(front[i])]->setBounds(strip.cells[i]);
            content.setSize(viewport.getWidth(),viewport.getHeight());return;
        }
        title.setBounds(18,8,220,16);model.setBounds(18,26,juce::jmin(310,getWidth()-210),26);
        sourceStatus.setBounds(350,28,juce::jmax(0,getWidth()-465),16);
        reference.setBounds(18,54,getWidth()-36,18);bypass.setBounds(getWidth()-105,22,87,28);
        // Native windows can be constrained by the display at 125/150% UI
        // scale. Reserve a complete control row before sizing the spectrum.
        // Keep at least 120 px of plot area (91 px are analyzer chrome).
        int row=100;
        if(spectrum && !controls.empty()) {
            using Surface=spectralforge::outboard::Surface;
            const double scale=juce::jmin(1.,double(getWidth()-26)/Surface::width);
            int tallest=60;
            for(int i=0;i<int(controls.size())-2;++i)tallest=juce::jmax(tallest,content.face.controls[size_t(i)].getHeight());
            row=int(std::ceil(tallest*scale))+2;   // edges round outwards
        }
        // The smallest windows give up spare margins before a control row.
        const bool tight=getHeight()<84+211+10+row+8;
        const int top=tight?74:84,gap=tight?4:10,bottom=tight?2:8;
        const int spectrumHeight=juce::jlimit(211,252,getHeight()-top-gap-row-bottom);
        const int controlsTop=spectrum?top+spectrumHeight+gap:84;
        if(spectrum)spectrum->setBounds(8,top,getWidth()-16,spectrumHeight);
        viewport.setBounds(8,controlsTop,getWidth()-16,getHeight()-controlsTop-(spectrum?bottom:8));
        if(!controls.empty()) {
            using Surface=spectralforge::outboard::Surface;
            const int limit=juce::jmin(Surface::width,juce::jmax(200,viewport.getWidth()-10));
            const int available=viewport.getHeight()>=Surface::height?viewport.getWidth():limit;
            const int h=juce::roundToInt(std::ceil(double(Surface::height)*juce::jmin(1.,double(available)/Surface::width)));
            content.setSize(available,h);
            const int n=int(controls.size())-2;
            for(int i=0;i<n+2;++i)controls[size_t(i)]->setBounds(content.control(i,n));
            meterLabel.setBounds(content.box(content.face.meter));
        }
    }
private:
    float compactNeedle=-1.f;const char* compactScale=nullptr;
    void updateScale(const char* next) {
        if(detailed || (compactScale!=nullptr && juce::StringRef(compactScale)==juce::StringRef(next)))return;
        compactScale=next;
        repaint(spectralforge::postHardware::meter(spectralforge::postHardware::faceX,0,section+7,selectedModel()));
    }
    void updateNeedle(float value) {
        if(detailed){content.updateNeedle(value);return;}
        if(juce::approximatelyEqual(compactNeedle,value))return;
        compactNeedle=value;
        repaint(spectralforge::postHardware::meter(spectralforge::postHardware::faceX,0,section+7,selectedModel()));
    }
    spectralforge::ui::Changed<int> refreshKey;
    spectralforge::ui::Changed<int> sourceNativeKey;
    spectralforge::ui::Changed<juce::String> meterText,meterUnit;
    uint64_t refreshCount{},meterCount{};
    ChimeraProcessor& processor;int section{},slot{},currentModel{-1};bool detailed{};
    juce::String pid(const juce::String& id) const {return spectralforge::postSlotID(slot,id);}
    juce::String suffix() const {return spectralforge::postSlotSuffix(slot);}StableAmpComboBox model;juce::TextButton bypass,expand;
    juce::Component::SafePointer<juce::DialogWindow> dialog;
    std::unique_ptr<spectralforge::DynamicsSpectrumPanel> spectrum;
    juce::Label title,reference,meterLabel,sourceStatus;juce::Viewport viewport;spectralforge::outboard::Surface content;
    std::unique_ptr<juce::ParameterAttachment> bypassAttachment;std::vector<std::unique_ptr<NativeControlView>> controls;
    std::vector<int> frontControls() const {
        // 1.7 expansion models (3-5): the controls each panel leads with.
        static const std::array<std::array<std::vector<int>,3>,3> expansion{{
            {{{1,2,3,4,8},{0,2,1,3,9},{0,1,4,6}}},
            {{{0,1,2,3},{0,1,2,3},{0,1,2,3}}},
            {{{1,4,6,3,8},{1,2,3,4,5},{7,5,3,0,10}}}}};
        if(selectedModel()>=spectralforge::postNativeReleasedModelsPerSection)
            return expansion[size_t(juce::jlimit(0,2,section))][size_t(selectedModel()-spectralforge::postNativeReleasedModelsPerSection)];
        if(section==0){if(selectedModel()==0)return {0,2,3,4,1};if(selectedModel()==1)return {0,1,2,3,5};return {1,0,2,3};}
        if(section==1){if(selectedModel()==0)return {0,1,2,3};if(selectedModel()==1)return {0,1,2,3,8};return {0,1,3,9,13};}
        if(selectedModel()==0)return {9,6,3,0,15};
        if(selectedModel()==1)return {3,1,0,5,8};
        return {0,1,2,4,6};
    }
    void updateBypass(){bypass.setButtonText(detailed?(bypass.getToggleState()?"BYPASSED":"ACTIVE"):(bypass.getToggleState()?"OFF":"ON"));repaint();}
};
