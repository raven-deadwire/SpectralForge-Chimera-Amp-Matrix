#pragma once
#include "AmpDisplayNames.h"
#include "AccessibleViewport.h"
#include "PluginProcessor.h"
#include "AmpNativeParameters.h"
#include "NativeControlView.h"
#include "HardwareArtwork.h"
#include "AmpSelector.h"
#include "UIRefresh.h"
#include "StudioSurface.h"
#include "LowCompressorPanel.h"

class AmpNativePanel final : public juce::Component {
public:
    AmpNativePanel(ChimeraProcessor& owner,int laneIndex,bool expanded=false):processor(owner),lane(laneIndex),detailed(expanded) {
        setComponentID("ampNativePanel"+juce::String(lane+1));
        addAndMakeVisible(channel);addAndMakeVisible(input);addAndMakeVisible(channelLabel);addAndMakeVisible(inputLabel);addAndMakeVisible(viewport);
        channel.setComponentID("ampChannel"+juce::String(lane+1));input.setComponentID("ampInput"+juce::String(lane+1));
        channel.setName("Amp channel");input.setName("Amp input route");
        for(auto* label:{&channelLabel,&inputLabel}) {label->setFont(juce::FontOptions(9.f));label->setColour(juce::Label::textColourId,juce::Colour(0xffa4a79f));}
        channelLabel.setText("CHANNEL",juce::dontSendNotification);inputLabel.setText("INPUT",juce::dontSendNotification);
        viewport.setViewedComponent(&content,false);viewport.setScrollBarsShown(true,false);viewport.setScrollBarThickness(9);
        addAndMakeVisible(expand);expand.setButtonText("HEAD");expand.setComponentID("ampExpand"+juce::String(lane+1));expand.setTooltip("Open the full amplifier panel");expand.setVisible(!detailed);
        expand.onClick=[this]{if(dialog){dialog->toFront(true);return;}auto* full=new AmpNativePanel(processor,lane,true);full->setLookAndFeel(&getLookAndFeel());full->setSize(920,480);full->refresh();juce::DialogWindow::LaunchOptions options;options.content.setOwned(full);options.dialogTitle="Chimera / "+juce::String::fromUTF8(spectralforge::ampDisplayName(model));options.dialogBackgroundColour=juce::Colour(0xff171b1b);options.useNativeTitleBar=true;options.escapeKeyTriggersCloseButton=true;options.resizable=false;options.componentToCentreAround=this;dialog=options.launchAsync();spectralforge::ui::fitScrollableDialog(dialog);};
        lowCompOpen.setButtonText("COMP SPECTRUM");lowCompOpen.setComponentID("matrixLowCompressor.open");
        lowCompOpen.setTooltip("Edit Matrix LOW compression while viewing its actual input/output spectrum.");
        lowCompOpen.onClick=[this]{openLowCompressor();};content.addChildComponent(lowCompOpen);
        lowCompLabel.setText("LOW DYNAMICS",juce::dontSendNotification);lowCompLabel.setFont(juce::FontOptions(11.f));
        lowCompLabel.setJustificationType(juce::Justification::centred);content.addChildComponent(lowCompLabel);
        channel.onChange=[this]{channel.acceptSelection();processor.setAmpChannel(lane,channel.getSelectedId()-1);refresh();};
        input.onChange=[this]{input.acceptSelection();processor.setAmpNativeRoute(lane,input.getSelectedId()-1);};
        addAndMakeVisible(resetChannel);resetChannel.setButtonText("RESET CHANNEL");resetChannel.setComponentID("ampResetChannel"+juce::String(lane+1));
        resetChannel.setTooltip("Restore this channel's factory voice and knobs. Other channels, PRE, cabinets and POST are kept.");
        resetChannel.onClick=[this]{
            if(model!=spectralforge::firstOriginalAmpModel && model!=spectralforge::niflheimrAmpModel)return;
            const auto set=[this](const juce::String& id,float value){if(auto* p=processor.parameters().getParameter(id)){p->beginChangeGesture();p->setValueNotifyingHost(p->convertTo0to1(value));p->endChangeGesture();}};
            if(model==spectralforge::niflheimrAmpModel) {
                const auto voice=spectralforge::niflheimr::channelState(currentChannel);
                for(size_t c=0;c<spectralforge::niflheimr::controlCount;++c)set(spectralforge::ampNativeControlID(context,model,int(c),currentChannel),voice.values[c]);
            } else {
                const auto voice=spectralforge::original::channelState(currentChannel);
                for(size_t c=0;c<spectralforge::original::controlCount;++c)set(spectralforge::ampNativeControlID(context,model,int(c),currentChannel),voice.values[c]);
                set(spectralforge::originalResponseID(context,currentChannel),1);
            }
            processor.activateNativeAmp(lane);
        };
    }
    ~AmpNativePanel() override {if(lowCompDialog)delete lowCompDialog.getComponent();if(dialog)delete dialog.getComponent();setLookAndFeel(nullptr);}
    void openLowCompressor() {
        if(lane!=0 || processor.parameters().getRawParameterValue("mode")->load()<1.5f)return;
        if(lowCompDialog){lowCompDialog->toFront(true);return;}
        auto* full=new spectralforge::LowCompressorPanel(processor);full->setLookAndFeel(&getLookAndFeel());full->setSize(940,450);
        juce::DialogWindow::LaunchOptions options;options.content.setOwned(full);options.dialogTitle="Chimera / Matrix LOW compression";
        options.dialogBackgroundColour=juce::Colour(0xff121a1d);options.useNativeTitleBar=true;options.escapeKeyTriggersCloseButton=true;
        options.resizable=false;options.componentToCentreAround=this;lowCompDialog=options.launchAsync();spectralforge::ui::fitScrollableDialog(lowCompDialog);
    }
    // The ALL window has independent visibility from its owning tab.
    void refreshIfNeeded() {
        if(dialog)if(auto* full=dynamic_cast<AmpNativePanel*>(spectralforge::ui::dialogContent(*dialog)))full->refreshIfNeeded();
        if(!spectralforge::ui::visible(*this)){refreshKey.dirty=true;return;}
        const std::array<int,5> key{{(int)processor.parameters().getRawParameterValue("mode")->load(),
            (int)processor.parameters().getRawParameterValue("dualtype")->load(),processor.selectedAmpModel(lane),
            processor.selectedAmpChannel(lane),processor.selectedAmpNativeRoute(lane)}};
        if(refreshKey.update(key))refresh();
    }
    uint64_t stateRefreshCount() const noexcept {return refreshCount;}
    void refresh() {
        ++refreshCount;
        const int mode=(int)processor.parameters().getRawParameterValue("mode")->load();
        lowCompOpen.setVisible(detailed && mode==2 && lane==0);lowCompLabel.setVisible(detailed && mode==2 && lane==0);
        const bool split=mode==2 || (mode==1 && processor.parameters().getRawParameterValue("dualtype")->load()>.5f);
        const int nextContext=spectralforge::ampNativeContext(mode,lane),nextModel=processor.selectedAmpModel(lane);
        const auto& panel=spectralforge::ampNativePanel(nextModel);
        const bool channelMemory=nextModel==spectralforge::firstOriginalAmpModel || nextModel==spectralforge::niflheimrAmpModel;
        channel.setTooltip(channelMemory ? "Each channel remembers its own knobs. First selection uses defaults; switching back restores your edits. RESET CHANNEL is explicit." : "Select the amplifier channel.");
        resetChannel.setVisible(detailed && channelMemory);
        if(nextContext!=context || nextModel!=model || split!=currentSplit || (channelMemory && currentChannel!=processor.selectedAmpChannel(lane))) {
            context=nextContext;model=nextModel;currentSplit=split;lowOverview=!detailed && mode==2 && lane==0;currentChannel=-1;controls.clear();
            channel.clear(juce::dontSendNotification);input.clear(juce::dontSendNotification);
            for(size_t i=0;i<panel.channels.size();++i)channel.addItem(juce::String::fromUTF8(panel.channels[i]),(int)i+1);
            for(size_t i=0;i<panel.routes.size();++i)input.addItem(juce::String::fromUTF8(panel.routes[i]),(int)i+1);
            channel.resetSyncExplicit(processor.selectedAmpChannel(lane)+1);input.resetSyncExplicit(processor.selectedAmpNativeRoute(lane)+1);
            channel.setVisible(panel.channels.size()>1);channelLabel.setVisible(panel.channels.size()>1);
            input.setVisible(panel.routes.size()>1);inputLabel.setVisible(panel.routes.size()>1);
            for(size_t i=0;i<panel.controls.size();++i) {
                auto control=std::make_unique<NativeControlView>();const auto& spec=panel.controls[i];juce::StringArray options;
                for(const auto* option:spec.options)options.add(juce::String::fromUTF8(option));
                control->bind(processor.parameters(),spectralforge::ampNativeControlID(context,model,(int)i,processor.selectedAmpChannel(lane)),juce::String::fromUTF8(spec.label),juce::String::fromUTF8(spec.group),
                              spec.kind==spectralforge::AmpNativeControlKind::knob?0:spec.kind==spectralforge::AmpNativeControlKind::choice?1:2,
                              options,spec.minimum,spec.maximum,spec.kind==spectralforge::AmpNativeControlKind::knob?.001:1.,spectralforge::art::headStyle(model).knobStyle);
                if(spec.kind==spectralforge::AmpNativeControlKind::knob) {
                    if(model==spectralforge::firstOriginalAmpModel && i==size_t(spectralforge::original::Control::midFrequency)){control->slider.setTextValueSuffix(" Hz");control->slider.setNumDecimalPlacesToDisplay(0);control->slider.setSkewFactorFromMidPoint(850);}
                    else if(model==spectralforge::niflheimrAmpModel && i==size_t(spectralforge::niflheimr::Control::midFrequency)){control->slider.setTextValueSuffix(" Hz");control->slider.setNumDecimalPlacesToDisplay(0);control->slider.setSkewFactorFromMidPoint(650);}
                    else if(model==spectralforge::niflheimrAmpModel && i==size_t(spectralforge::niflheimr::Control::blend)) {
                        control->slider.textFromValueFunction=[](double value){return juce::String(juce::roundToInt(value*100))+"%";};
                        control->slider.valueFromTextFunction=[](const juce::String& text){return text.getDoubleValue()/100.;};control->slider.updateText();
                    }
                    else control->showHardwarePosition();
                }
                if(model==spectralforge::niflheimrAmpModel) {
                    constexpr const char* hints[]{"Primary distortion drive; higher settings add saturation.","Low-frequency EQ after the blend.","Midrange EQ amount.","Upper-frequency EQ after the blend.","Centre frequency of the MID control.","Focused upper-mid presence.","Low-frequency resonance and weight.","Amplifier output level.","Dirty body weight and low-order harmonics.","Low protection and distortion-band separation.","Upper-edge bite and clipping texture.","Body saturation density and compression.","Attack definition and recovery.","0% clean; 100% complete dirty voice with protected lows."};
                    control->slider.setTooltip(hints[i]);control->label.setTooltip(hints[i]);
                }
                control->activate=[this]{processor.activateNativeAmp(lane);};content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            for(int i=0;i<2;++i) {
                auto control=std::make_unique<NativeControlView>();
                control->bind(processor.parameters(),i?spectralforge::ampNativeOutputLevelID(context):spectralforge::ampNativeInputTrimID(context),i?"OUTPUT LEVEL":"INPUT TRIM","CHIMERA",0,{},-24,24,.01,3);
                control->slider.setTextValueSuffix(" dB");control->activate=[this]{processor.activateNativeAmp(lane);};content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            if(model==3 || model==15) {
                auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),spectralforge::ampNativeSoloID(context),"SOLO FOOTSWITCH","CHIMERA",2,{"OFF","ON"},0,1,1,3);
                control->activate=[this]{processor.activateNativeAmp(lane);};content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            if(split) {
                auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),"bandtone"+juce::String(lane+1),"BAND TONE","CHIMERA",0,{},-12,12,.01,3);
                control->slider.setTextValueSuffix(" dB");content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            if(mode==2 && lane==0)for(int i=0;i<2;++i) {
                auto control=std::make_unique<NativeControlView>();control->bind(processor.parameters(),i?"lowampmix":"lowcomp",i?"DI / AMP BLEND":"DI COMPRESSION","CHIMERA",0,{},0,1,.001,3);
                control->slider.textFromValueFunction=[i](double value){return juce::String(juce::roundToInt(value*100))+(i?"% AMP":"%");};
                control->slider.valueFromTextFunction=[](const juce::String& text){return text.getDoubleValue()/100.;};control->slider.updateText();
                content.addAndMakeVisible(*control);controls.push_back(std::move(control));
            }
            viewport.setViewPosition(0,0);
        }
        channel.syncSelectedId(processor.selectedAmpChannel(lane)+1);input.syncSelectedId(processor.selectedAmpNativeRoute(lane)+1);
        const int nextChannel=processor.selectedAmpChannel(lane);
        if(currentChannel!=nextChannel) {
            currentChannel=nextChannel;for(size_t i=0;i<controls.size();++i) {
                controls[i]->setVisible(i>=panel.controls.size() || spectralforge::ampNativeControlVisible(model,(int)i,currentChannel));
            }
            viewport.setViewPosition(0,0);resized();
        }
    }
    void resized() override {
        const int shown=(channel.isVisible()?1:0)+(input.isVisible()?1:0);
        const int half=(getWidth()-(resetChannel.isVisible()?132:detailed?0:56))/juce::jmax(1,shown);
        resetChannel.setBounds(getWidth()-129,14,126,24);
        channelLabel.setBounds(3,0,half-7,13);inputLabel.setBounds((channel.isVisible()?half:0)+3,0,half-7,13);
        channel.setBounds(3,14,half-8,24);input.setBounds((channel.isVisible()?half:0)+3,14,half-8,24);
        expand.setBounds(getWidth()-55,shown?14:0,52,24);
        const int header=shown?43:detailed?0:28;
        viewport.setBounds(0,header,getWidth(),juce::jmax(0,getHeight()-header));
        const bool studio=!detailed && spectralforge::studioSurface::enabled(*this);
        const int available=juce::jmax(100,getWidth()-11);
        const int columns=lowOverview?3:model==spectralforge::niflheimrAmpModel && detailed?7:
                          juce::jmax(2,available/(studio?98:110));
        const int cell=available/columns;
        int visible=0;
        std::vector<bool> placed(controls.size(),false);
        const auto place=[&](size_t index){if(placed[index])return;placed[index]=true;auto& control=controls[index];if(control->isVisible()){control->setBounds((visible%columns)*cell,(visible/columns)*103,cell-3,100);++visible;}};
        const auto placeLowEntry=[&] {
            if(!lowCompOpen.isVisible())return;
            const int x=(visible%columns)*cell,y=(visible/columns)*103;
            lowCompLabel.setBounds(x+3,y+8,cell-9,20);lowCompOpen.setBounds(x+5,y+37,cell-13,34);++visible;
        };
        if(lowOverview)for(auto id:{"bandtone1_control","lowcomp_control","lowampmix_control"})
            for(size_t i=0;i<controls.size();++i)if(controls[i]->getComponentID()==id)place(i);
        placeLowEntry();
        if(model==spectralforge::niflheimrAmpModel && controls.size()>=spectralforge::niflheimr::controlCount) {
            // Presentation order is independent of the stable host/DSP order.
            constexpr size_t order[]{0,1,2,4,3,5,6,8,9,10,11,12,13,7};
            for(auto index:order)place(index);
            for(size_t index=spectralforge::niflheimr::controlCount;index<controls.size();++index)place(index);
        } else for(size_t index=0;index<controls.size();++index)place(index);
        content.setSize(available,juce::jmax(viewport.getHeight(),((visible+columns-1)/columns)*103));
    }
private:
    spectralforge::ui::Changed<std::array<int,5>> refreshKey;
    uint64_t refreshCount{};
    ChimeraProcessor& processor;int lane{},context{-1},model{-1},currentChannel{-1};bool detailed{},currentSplit{},lowOverview{};
    juce::TextButton expand,resetChannel,lowCompOpen;juce::Component::SafePointer<juce::DialogWindow> dialog,lowCompDialog;
    juce::Label lowCompLabel;
    juce::Label channelLabel,inputLabel;StableAmpComboBox channel,input;
    juce::Viewport viewport;juce::Component content;std::vector<std::unique_ptr<NativeControlView>> controls;
};
