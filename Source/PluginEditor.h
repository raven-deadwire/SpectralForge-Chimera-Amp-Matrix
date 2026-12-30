#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "CabinetSelector.h"
#include "ReleaseSupport.h"
#include "PedalBoardPanel.h"
#include "AmpSelector.h"
#include "AmpNativePanel.h"
#include "AmpHeadControlView.h"
#include "PostNativePanel.h"
#include "GraphicalEQPanel.h"
#include "EffectSelectionCatalog.h"
#include "SignalPathView.h"
#include "PrecisionTunerPanel.h"
#include "CommonDynamicsPanel.h"
#include "AutoSetController.h"
#include "AccessibleViewport.h"
#include "EasyModeView.h"
#include "EffectModelSync.h"
#include "CreativePanel.h"
#include "CreativePage.h"
#include "PostRackDrag.h"
#include "PostSlotRow.h"
#include "SynthPage.h"

class CabRoomOverview;

class ChimeraLookAndFeel : public juce::LookAndFeel_V4 {
public:
    ChimeraLookAndFeel();
    bool studio{};
    void drawLinearSlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider::SliderStyle,juce::Slider&) override;
    void drawRotarySlider(juce::Graphics&,int,int,int,int,float,float,float,juce::Slider&) override;
    void drawButtonBackground(juce::Graphics&,juce::Button&,const juce::Colour&,bool,bool) override;
    void drawButtonText(juce::Graphics&,juce::TextButton&,bool,bool) override;
    juce::Font getTextButtonFont(juce::TextButton&,int) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
};
class ChimeraEditor : public juce::AudioProcessorEditor, private juce::Timer,
                       public juce::FileDragAndDropTarget,
                       private juce::AudioProcessorValueTreeState::Listener, private juce::AsyncUpdater {
public:
    explicit ChimeraEditor(ChimeraProcessor&);
    ~ChimeraEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void fitToDisplay();
    void setViewSize(juce::Point<int> size,float preferredScale=0.f);
    float preferredViewScale() const noexcept {return requestedScale;}
    juce::Point<int> viewPosition() const {return editorViewport.getViewPosition();}
    void setViewPosition(juce::Point<int> position) {editorViewport.setViewPosition(position);}
    static constexpr int fitScaleItem=5;
    bool isInterestedInFileDrag(const juce::StringArray&) override;
    void filesDropped(const juce::StringArray&,int,int) override;
    uint64_t metadataRefreshCount() const noexcept {return metadataReads;}
    // Presentation only: Easy view edits the same parameters as the full editor.
    void setEasyMode(bool easy,bool rememberChoice=false);
    bool isStudio() const noexcept {return !mixerOpen;}
    bool easyModeActive() const noexcept {return easyMode;}
#if CHIMERA_ROUTING_DIAGNOSTICS
    struct RoutingProbe { uint64_t ticks{}, skipped{}, refreshed{}; double entered{}, finished{}; bool visible{}, messageThread{}; };
    const RoutingProbe& routingProbe() const noexcept { return routeProbe; }
#endif
private:
#if CHIMERA_ROUTING_DIAGNOSTICS
    RoutingProbe routeProbe;
#endif
    using CA=juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SA=juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA=juce::AudioProcessorValueTreeState::ButtonAttachment;
    void timerCallback() override;
    void parameterChanged(const juce::String&,float) override {triggerAsyncUpdate();}
    void handleAsyncUpdate() override {updateModeUI();}
    void updateModeUI();
    void updateBandLabels();
    void updateHardwareStyles();
    void refreshVisibleState();
    void refreshMeters();
    void repaintDesign(juce::Rectangle<int>);
    bool stateDirty{true};
    unsigned presetCheckTick{};
    uint64_t metadataReads{};
    spectralforge::ui::Changed<std::array<double,4>> bandKey;
    spectralforge::ui::Changed<std::array<double,3>> tempoKey;
    spectralforge::ui::Changed<std::array<int,2>> inputMeterKey,outputMeterKey;
    spectralforge::ui::Changed<std::array<int,5>> loudnessKey;
    spectralforge::ui::Changed<std::array<float,3>> tunerKey;
    spectralforge::ui::Changed<int> lowMeterKey;
    std::array<spectralforge::ui::Changed<std::array<int,2>>,3> postMeterKeys;
    spectralforge::ui::Changed<juce::String> cpuText,transportText,pitchText;
    juce::Label callbackLoad;
    void setupSlider(juce::Slider&,const juce::String&,const juce::String& suffix={});
    void loadIR(int);
    void exportCabinet(int lane);
    void openCabWorkspace(int,bool focusRequested=false);
    void openAmpHead(int);
    void chooseIR(int,bool folder);
    void browseIR(int,const juce::File&);
    void showInfo();
    void showSupport();
    void showTesterCode();
    void showDiagnostics();
    void trackDialog(juce::DialogWindow*);
    void markPresetCustom();
    void showIRDetails(int);
    void referenceFile(bool save);
    void layoutControls();
    void paintCanvas(juce::Graphics&);
    void midiMenu();
    void navigateSignalPath(spectralforge::signalPath::Node);
    void openSignalPath();
    std::unique_ptr<SignalPathView> signalPath;
    juce::Component::SafePointer<juce::DialogWindow> pathDialog;
    std::unique_ptr<juce::AlertWindow> testerDialog;
    std::array<juce::String,3> pathSelections{{"cab","cab","cab"}};
    ChimeraProcessor& processor;
    // Declared before children so their images/peers die first. The last editor
    // releases native GPU artwork while JUCE and the DLL are still alive.
    juce::SharedResourcePointer<spectralforge::art::RasterBank> artwork;
    ChimeraLookAndFeel look;
    struct Canvas : juce::Component {
        std::function<void(juce::Graphics&)> draw;
        std::function<bool(juce::Point<int>,float)> wheel;
        void paint(juce::Graphics& g) override {if(draw)draw(g);}
        void mouseWheelMove(const juce::MouseEvent& event,const juce::MouseWheelDetails& detail) override {
            if(!wheel || !wheel(event.getPosition(),detail.deltaY))juce::Component::mouseWheelMove(event,detail);
        }
    };
    // Non-owning hierarchy: viewport -> scrollContent -> transformed canvas.
    // Members are declared in parent-before-child order for safe teardown.
    spectralforge::ui::AccessibleViewport editorViewport;
    juce::Component scrollContent;
    Canvas canvas;
    float requestedScale{}; // Presentation only; 0 = automatic fit, never a parameter.
    // Only the presentation changes. The two layouts share every host attachment.
    bool mixerOpen{};
    static constexpr int studioLift=114;
    juce::TextButton mixerButton{"MIXER"};
    spectralforge::originalHead::Meter studioIn{true},studioOut{false};
    std::vector<juce::Component::SafePointer<juce::Component>> folded;
    void layoutChassis();
    void paintChassis(juce::Graphics&);
    bool isPedalStudio() const noexcept {return isStudio() && page==1 && !tunerViewOpen;}
    PedalBoardPanel boardPanel;
    juce::Label preEngineStatus;
    bool lastBoardEnabled{};
    juce::TooltipWindow tooltips{this,600};
    // Updates own a network worker. Ordinary editor open/close must not start
    // one or join one during host project teardown.
    std::shared_ptr<spectralforge::release::ReleaseSupport> support;
    juce::Image wordmark,brandEmblem;
    std::vector<juce::Component::SafePointer<juce::DialogWindow>> dialogs;
    std::vector<float> presetValues;
    juce::Label title,routingHelp,x1Label,x2Label,pitchStatus;
    juce::ComboBox mode,quality,scale,inputMode,presets,dualType,preOrder,gainOrder,transposeMode;
    juce::Slider doublerTime,tempo,dualBlend,dualFrequency;
    juce::Label dualLabel;
    juce::TextButton doublerOn{"DOUBLER"},midi{"MIDI"},tap{"TAP"},hostTempo{"HOST"},metronome{"CLICK"},presetPrevious{"<"},presetNext{">"},presetSave{"SAVE AS"},presetLoad{"OPEN"},delaySync{"SYNC"};
    std::unique_ptr<CA> inputModeAttachment,dualTypeAttachment,preOrderAttachment,gainOrderAttachment;
    std::array<std::unique_ptr<SA>,4> utilitySliders;
    std::array<std::unique_ptr<BA>,4> utilityButtons;
    juce::Slider x1,x2;
    std::unique_ptr<CA> ma;
    juce::TextButton headerAutoSet{"AUTO SET"};
    // OVERSAMPLING: Auto plus the released 1x-8x choices (docs/OVERSAMPLING_AUTO.md).
    static constexpr int oversamplingAutoItem=9;
    void syncOversamplingChoice();
    std::unique_ptr<SA> a1,a2;
    std::array<juce::Slider,8> globalSliders;
    std::array<std::unique_ptr<SA>,8> globalAttachments;
    int betaUiTicks{25};
    juce::TextButton toneShortcut{"TONE EQ"};
    juce::TextButton pitchOn{"TRANSPOSE"},tunerOn{"TUNER"},tunerMute{"AUTO MUTE"},info{"INFO"};
    // Integrated loudness and true-peak max of the output; click to reset.
    juce::TextButton outputLoudness;
    std::array<std::unique_ptr<BA>,3> globalButtons;
    juce::TextButton compareA{"A"},compareB{"B"},copyAB{"COPY"},matchAB{"MATCH"},irLibraryButton{"IR LIBRARY"};
    bool matchWarningAcknowledged{false};
    juce::ScopedMessageBox matchWarning;
    std::array<std::unique_ptr<spectralforge::GraphicalEQPanel>,2> eqPanels;
    // Direct navigation only: these never toggle audio processing.
    static constexpr std::array<spectralforge::CommonDynamicsPanel::Page,8> dynamicsEntryPages{
        spectralforge::CommonDynamicsPanel::Page::gate,
        spectralforge::CommonDynamicsPanel::Page::expander,
        spectralforge::CommonDynamicsPanel::Page::compressor,
        spectralforge::CommonDynamicsPanel::Page::limiter,
        spectralforge::CommonDynamicsPanel::Page::multiband,
        spectralforge::CommonDynamicsPanel::Page::deesser,
        spectralforge::CommonDynamicsPanel::Page::saturation,
        spectralforge::CommonDynamicsPanel::Page::filter};
    std::array<juce::TextButton,8> dynamicsEntries;
    void updateDynamicsEntries();
    std::unique_ptr<spectralforge::CommonDynamicsPanel> dynamicsPanel;
    std::unique_ptr<spectralforge::autoset::Controller> autoSetController; // after dynamicsPanel: destroyed first
    bool dynamicsViewOpen{};
    int selectedEQBank{}; // Presentation only; never a host parameter or sound-state edit.
    std::unique_ptr<CabRoomOverview> cabRoom;
    std::unique_ptr<PrecisionTunerPanel> precisionTuner;
    juce::TextButton tunerOpen{"TUNER"},easyOpen{"EASY VIEW"};
    InputGuide inputGuide; // Standalone only, over the brand art while the input is muted
    std::unique_ptr<EasyModeView> easyView;
    bool easyMode{};
    int presetOrigin{}; // Factory preset (id) the current CUSTOM sound started from, or 0.
    void publishAutoSetStatus();
    bool tunerViewOpen{};
    bool showRigControls{};
    int page{0}; // Start on the amp/RIGS view; navigation leaves the signal path unchanged.
    juce::Slider lowComp,lowAmpMix;
    juce::Label lowCompLabel,diVoice,diNote;
    std::unique_ptr<SA> lowCompAttachment,lowAmpMixAttachment;
    struct FXUI {
        int lastModel{-1};
        spectralforge::ui::Changed<bool> power;
        juce::Label header,scope,description;
        juce::ComboBox model;
        std::unique_ptr<CA> modelAttachment;
        std::unique_ptr<spectralforge::ExtendedEffectModelSync> modelSync; // DELAY / REVERB / MODULATION: released choice + extension
        juce::TextButton enabled{"ON"},expand{"ALL"};
        std::array<juce::Slider,5> controls;
        std::array<juce::Label,5> labels;
        std::array<std::unique_ptr<SA>,5> attachments;
        std::unique_ptr<BA> button;
    };
    std::array<std::unique_ptr<PostNativePanel>,3> postPanels;
    std::unique_ptr<spectralforge::creativeUI::CreativeStrip> creativeStrip;
    std::unique_ptr<spectralforge::synthUI::SynthPage> synthPage;   // page 4
    std::unique_ptr<spectralforge::creativeUI::CreativePage> creativePage;   // page 5
    std::array<FXUI,11> effects; // drive, delay, reverb, comp, filter, fuzz, boost, bus, preamp, EQ, chorus
    std::array<int,5> pedalOrder{4,3,5,6,0};
    bool lastEnvelopeFirst{true},lastBoostAfterDrive{};
    static constexpr std::array<int,6> rackOrder{7,8,9,10,1,2};
    // POST page rows follow the POST order (docs/SIGNAL_ORDER_1_4.md, "Drag on
    // the POST page"): row r (rackOrder) sits in display slot rackSlots[r].
    std::array<int,6> rackSlots{0,1,2,3,4,5};
    spectralforge::PostOrder shownRackOrder=spectralforge::PostOrder::initial();
    int firstRackRow{};
    float rackWheelRemainder{};
    juce::TextButton rackUp{"UP"},rackDown{"DOWN"};
    bool scrollRack(int delta);
    bool rackVisible(int row) const noexcept {return spectralforge::postRack::inWindow(rackSlots[size_t(row)],firstRackRow);}
    int rackRowY(int row) const noexcept {return spectralforge::postRack::rowY(rackSlots[size_t(row)],firstRackRow);}
    void showRackRows();
    std::unique_ptr<spectralforge::postRack::Overlay> rackDrag;
    void layoutRack();
    // POST second slots (docs/POST_SECOND_SLOTS.md): each row and the CREATIVE
    // strip show slot 1 or slot 2 of their section (presentation only).
    // Slots 3 and 4 (docs/POST_FOUR_SLOTS.md) are two more sets: index 0-2 is slot 2-4.
    static constexpr int extraSlots=spectralforge::postSlotCount-1;
    std::array<std::array<std::unique_ptr<PostNativePanel>,3>,extraSlots> postPanelsExtra;
    std::array<std::array<std::unique_ptr<spectralforge::postSlotUI::EffectSlotRow>,3>,extraSlots> effectRowsExtra;   // rows 3-5
    std::array<std::unique_ptr<spectralforge::creativeUI::CreativeStrip>,extraSlots> creativeStripsExtra;
    juce::TextButton postAdd{"+ ADD"};
    void showPostAddMenu();
    std::array<std::unique_ptr<spectralforge::postSlotUI::SlotSelector>,spectralforge::postModuleCount> slotSelectors;
    std::array<int,spectralforge::postModuleCount> shownSlot{};
    // Rack row (0-5) to POST section, and whether a row shows its second slot.
    static int rowSection(int row) noexcept {return spectralforge::postRack::rowModules[(size_t)juce::jlimit(0,5,row)];}
    bool rowShowsSecond(int row) const noexcept {return shownSlot[(size_t)rowSection(row)]>0;}
    void showPostSlot(int section,int slot);
    void openRackEffect(int family,int slot);
    void openCreativePanel(int slot=0);
    struct LaneUI {
        int lastModel{-1};
        spectralforge::ui::Changed<std::array<uint64_t,6>> cabKey;
        spectralforge::IRMetadata metadata;
        juce::String status;
        juce::Label header,range,toneLabel,tonePivot,cabStatus,ampReference;
        AmpSelector amp;
        std::unique_ptr<AmpNativePanel> nativePanel;
        std::unique_ptr<AmpHeadControlView> head;
        CabinetSelector cabType;
        juce::Slider drive,level,bass,lm,hm,treble,pres,res,bandTone,cabLow,cabHigh;
        std::array<juce::Label,8> knobLabels;
        juce::Label lowLabel,highLabel;
        juce::TextButton mute{"MUTE"},solo{"SOLO"},polarity{"INV"},cabOn{"CAB"},ampOn{"AMP"},load{"IRs"},details{"TAGS"};
        std::array<std::unique_ptr<SA>,8> sa;
        std::unique_ptr<SA> toneAttachment,lowAttachment,highAttachment;
        std::array<std::unique_ptr<BA>,5> buttons;
        std::array<juce::Slider*,8> controls() {return {&drive,&level,&bass,&lm,&hm,&treble,&pres,&res};}
    };
    std::array<LaneUI,3> lanes;
    std::unique_ptr<juce::FileChooser> chooser;
    int lastMode{-1};
    bool lastDualCross{},lastTuner{};
};
