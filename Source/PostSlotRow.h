#pragma once
#include "PluginProcessor.h"
#include "EffectSelectionCatalog.h"
#include "EffectModelSync.h"
#include "HardwareArtwork.h"
#include "KnobInteraction.h"
#include "PostSlots.h"
#include "PostRackSurface.h"
#include "PostRackHeader.h"
#include <functional>

namespace spectralforge::postSlotUI {
inline const juce::Colour ink(0xffe1dbce), muted(0xffa4a79f), line(0xff3a3a34), panel(0xff171b1b), background(0xff0d1010), lit(0xffa5c1a0);

// The MODULATION (family 10), DELAY (1) or REVERB (2) row of slot 2, 3 or 4.
class EffectSlotRow final : public juce::Component, private juce::Timer {
public:
    EffectSlotRow(ChimeraProcessor& owner, int familyIndex, int slotIndex = 1) : processor(owner), family(familyIndex), slot(slotIndex) {
        setComponentID("postSlotRow" + juce::String(family) + postSlotSuffix(slot));
        const auto id = [this](const juce::String& x) { return postSlotID(slot, x); };
        header.setText(juce::String(family == 10 ? "MODULATION" : family == 1 ? "DELAY" : "REVERB") + postSlotNumber(slot), juce::dontSendNotification);
        header.setFont(juce::FontOptions(15.f));header.setColour(juce::Label::textColourId, ink);
        scope.setText("SLOT " + juce::String(slot + 1) + " / AFTER RIG MERGE", juce::dontSendNotification);scope.setFont(juce::FontOptions(11.5f));scope.setColour(juce::Label::textColourId, muted);
        for (auto* label : {&header, &scope}) addAndMakeVisible(*label);
        model.setName(juce::String(modelFamilies[size_t(family)].category) + postSlotNumber(slot) + " model");model.setComponentID(id(modelFamilies[size_t(family)].parameter));
        buildExtendedEffectMenu(*model.getRootMenu(), family);addAndMakeVisible(model);
        modelSync = std::make_unique<ExtendedEffectModelSync>(processor.parameters(), family, model, slot);
        model.onChange = [this] { refreshStyle(); };
        const juce::String on = family == 10 ? "choruson" : family == 1 ? "delayon" : "reverbon";
        enabled.setComponentID(id(on));enabled.setClickingTogglesState(true);addAndMakeVisible(enabled);
        enabledAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters(), id(on), enabled);
        expand.setButtonText("ALL");expand.setComponentID("postExpand" + juce::String(family == 10 ? 3 : family == 1 ? 4 : 5) + postSlotSuffix(slot));expand.setTooltip("Open all rack controls");addAndMakeVisible(expand);
        expand.onClick = [this] { if (onOpen) onOpen(); };
        const std::array<const char*, 3> ids = family == 10 ? std::array<const char*, 3>{"chorusrate", "chorusdepth", "chorusmix"} : family == 1 ? std::array<const char*, 3>{"delaytime", "delayfeedback", "delaymix"} : std::array<const char*, 3>{"reverbsize", "reverbdamping", "reverbmix"};
        const std::array<const char*, 3> names = family == 10 ? std::array<const char*, 3>{"RATE", "DEPTH", "MIX"} : family == 1 ? std::array<const char*, 3>{"TIME", "FEEDBACK", "MIX"} : std::array<const char*, 3>{"SIZE", "DAMPING", "MIX"};
        const std::array<const char*, 3> suffix = family == 10 ? std::array<const char*, 3>{" Hz", "", ""} : family == 1 ? std::array<const char*, 3>{" ms", "", ""} : std::array<const char*, 3>{"", "", ""};
        for (size_t k = 0; k < 3; ++k) {
            auto& label = labels[k];auto& slider = controls[k];
            label.setText(names[k], juce::dontSendNotification);label.setFont(juce::FontOptions(10.f));label.setJustificationType(juce::Justification::centred);label.setColour(juce::Label::textColourId, ink);
            slider.setName(names[k]);slider.setTooltip(juce::String(names[k]) + " (slot " + juce::String(slot + 1) + ")");slider.setScrollWheelEnabled(false);slider.setTextValueSuffix(suffix[k]);slider.setNumDecimalPlacesToDisplay(family == 10 && k == 0 ? 2 : 1);
            slider.setComponentID(id(ids[k]));ui::configureRotaryKnob(slider);slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 68, 22);
            slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            addAndMakeVisible(label);addAndMakeVisible(slider);
            attachments[k] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters(), id(ids[k]), slider);
        }
        if (family == 1) {
            sync.setButtonText("SYNC");sync.setComponentID(id("delaysync"));sync.setClickingTogglesState(true);sync.setTooltip("Quarter-note delay from TAP/manual tempo or HOST BPM.");addAndMakeVisible(sync);
            syncAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters(), id("delaysync"), sync);
            controls[0].textFromValueFunction = [this](double value) { return juce::String(sync.getToggleState() ? 60000.0 / processor.currentTempo() : value, 1); };
            controls[0].updateText();
        }
        enabled.onStateChange = [this] { const auto text = enabled.getToggleState() ? "ON" : "OFF";if (enabled.getButtonText() != text) { enabled.setButtonText(text);repaint(0, 0, 60, postHardware::stripHeight); } };
        enabled.setButtonText(enabled.getToggleState() ? "ON" : "OFF");
        refreshStyle();timerCallback();startTimerHz(15);
    }
    ~EffectSlotRow() override { stopTimer(); }
    std::function<void()> onOpen;
    int selectedModel() const { return juce::jmax(0, model.getSelectedId() - 1); }
    void paint(juce::Graphics& g) override {
        const float w = float(getWidth());const int m = selectedModel();
        g.setColour(panel.withAlpha(.9f));g.fillRoundedRectangle(getLocalBounds().toFloat(),4);
        postHardware::rack(g, {postHardware::faceX, 0, w - postHardware::faceX, postHardware::stripHeight}, family, m,
                           processor.postModuleLevel(family==10?3:family==1?4:5,slot));
        postHardware::paintRackStatus(g,juce::Colour(modelInfo(family,m).colour).withAlpha(.85f),
                                      enabled.getToggleState()?lit:line);
    }
    void resized() override {
        postHardware::layoutRackHeader(header,model,scope,enabled,expand);
        sync.setBounds(postHardware::syncBounds(postHardware::faceX,0,selectedModel()));
        for(int k=0;k<3;++k)postHardware::layoutMotion(controls[size_t(k)],labels[size_t(k)],family,selectedModel(),k,0,0);
    }
private:
    ChimeraProcessor& processor;int family{}, slot{1};int shownModel{-1};
    juce::Label header, scope;juce::ComboBox model;juce::TextButton enabled{"OFF"}, expand, sync;
    std::array<juce::Slider, 3> controls;std::array<juce::Label, 3> labels;
    std::unique_ptr<ExtendedEffectModelSync> modelSync;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enabledAttachment, syncAttachment;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 3> attachments;
    float shownLevel{-1};bool shownOn{};
    void refreshStyle() {
        const int m = selectedModel();if (m == shownModel) return;shownModel = m;
        model.setTooltip(juce::String(effectFamilyMenuName(family, m)) + "\n" + juce::String(modelInfo(family, m).character) + "\nSlot " + juce::String(slot + 1) + ", applied after rig merge.");
        for(size_t k=0;k<controls.size();++k)
            postHardware::styleMotion(controls[k],labels[k],family,m,int(k));
        resized();
        repaint();
    }
    void timerCallback() override {
        if (!isShowing()) return;
        refreshStyle();
        if (family == 1) { controls[0].setEnabled(!sync.getToggleState());controls[0].updateText(); }
        const float level = processor.postModuleLevel(family == 10 ? 3 : family == 1 ? 4 : 5, slot);
        const float shown = std::round(juce::Decibels::gainToDecibels(level, -60.f) * 10.f);
        if (!juce::approximatelyEqual(shown,shownLevel) || enabled.getToggleState() != shownOn) { shownLevel = shown;shownOn = enabled.getToggleState();repaint(postHardware::meter(postHardware::faceX,0,family,selectedModel())); }
    }
};
} // namespace spectralforge::postSlotUI
