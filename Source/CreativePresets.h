#pragma once
#include "CreativeFX.h"
#include <juce_gui_basics/juce_gui_basics.h>

// Sound settings travel between slots. Placement belongs to the host project.
namespace spectralforge::creativeUI {
struct CreativePreset {
    const char* name;
    int model, sync;
    float a, b, c, mix, output;
    int pattern{}, attack{}, stereo{}, laser{};
};
inline constexpr std::array<CreativePreset, 19> creativeBank{{
    {"Iron Gallop",     0,4, 62,94,65, 84, 0, 2, 4,0},
    {"Split Pulse",     0,3, 50,85,73, 76, 0, 4,12,1},
    {"Minor Climb",     1,3, 48,62,13, 37,-1},
    {"Octave Relay",    1,4, 54,10,32, 44,-1},
    {"Slow Drift",      2,0, 35, 7,18, 31, 0},
    {"Tape Brake",      2,0, 59,96,94, 74,-1},
    {"Pitch Plunge",    3,0, 48,33,80, 61,-1, 0,0,0,laserPitchDive},
    {"Updraft",         3,0, 34,28,58, 50,-1, 0,0,0,laserPitchRise},
    {"Resonant Arc",    3,0, 61,36,47, 47,-2, 0,0,0,laserFilterSweep},
    {"Twin Halo",       4,0, 56,17,34, 27,-1},
    {"Copper Teeth",    4,0, 29,22,48, 32,-2},
    {"Frost Bed",       5,0, 62,22,76, 39,-2},
    {"Short Sustain",   5,0, 19,38,49, 46,-1},
    {"Fracture",        6,4, 76,41, 8, 61,-1},
    {"Reverse Shards",  6,5, 59,72,82, 53,-1},
    {"Dust",            7,0, 41,35,28, 34,-1},
    {"Broken Radio",    7,0, 73,69,69, 58,-2},
    {"Glacial Bloom",   8,0, 65,15,80, 43,-2},
    {"Glass Rain",      8,0, 85,72,25, 34,-2}
}};

class CreativePresetBar final : public juce::Component {
    using State=juce::AudioProcessorValueTreeState;
    using Sound=std::vector<std::pair<juce::String,float>>;
    struct Slot { int choice{}; Sound undo; };
public:
    explicit CreativePresetBar(State& s):state(s) {
        label.setText("PRESET",juce::dontSendNotification);
        label.setFont(juce::FontOptions(12.f,juce::Font::bold));
        label.setJustificationType(juce::Justification::centredRight);
        addAndMakeVisible(label);
        choice.setComponentID("creativePreset");choice.setName("Creative factory preset");
        choice.setTextWhenNothingSelected("Choose a sound");
        int i=1;
        for(const auto& p:creativeBank)
            choice.addItem(juce::String(creativeModels[size_t(p.model)].name)+"  /  "+p.name,i++);
        choice.onChange=[this]{current().choice=choice.getSelectedId();apply.setEnabled(current().choice>0);};
        addAndMakeVisible(choice);
        auto button=[this](juce::TextButton& b,const char* id,const char* tip){
            b.setComponentID(id);b.setTooltip(tip);addAndMakeVisible(b);
        };
        button(apply,"creativePresetApply","Load and switch on the selected slot. Keep its placement and custom step grid.");
        button(undo,"creativePresetUndo","Restore this slot's sound from before its last preset load");
        button(open,"creativePresetOpen","Open a Creative preset in this slot and switch it on");
        button(save,"creativePresetSave","Save this slot's sound and custom steps as a Creative preset");
        apply.onClick=[this]{
            const int index=choice.getSelectedItemIndex();
            if(!juce::isPositiveAndBelow(index,int(creativeBank.size())))return;
            const auto& p=creativeBank[size_t(index)];
            Sound sound{{"creativeA",p.a},{"creativeB",p.b},{"creativeC",p.c},{"creativeMix",p.mix},
                        {"creativeSync",float(p.sync)},{"creativeOutput",p.output}};
            if(p.model==0){
                sound.emplace_back("creativePattern",float(p.pattern));
                sound.emplace_back("creativeAttack",float(p.attack));
                sound.emplace_back("creativeStereo",float(p.stereo));
            }
            if(p.model==3)sound.emplace_back("creativeLaserMode",float(p.laser));
            sound.emplace_back("creativeModel",float(p.model));
            load(sound);
        };
        undo.onClick=[this]{
            if(current().undo.empty())return;
            write(current().undo);current().undo.clear();clearChoice();
        };
        save.onClick=[this]{chooseFile(true);};
        open.onClick=[this]{chooseFile(false);};
        setSlot(0);
    }
    std::function<void()> changed;
    void setSlot(int next) {
        slot=juce::jlimit(0,postSlotCount-1,next);
        choice.setSelectedId(current().choice,juce::dontSendNotification);
        apply.setEnabled(current().choice>0);undo.setEnabled(!current().undo.empty());
    }
    void resized() override {
        auto r=getLocalBounds().reduced(0,2);
        label.setBounds(r.removeFromLeft(88).withTrimmedRight(8));
        for(auto* b:{&save,&open,&undo,&apply}){
            b->setBounds(r.removeFromRight(b==&save?90:72));r.removeFromRight(6);
        }
        choice.setBounds(r);
    }
    // Reuse a canonical key list for capture and validation. Reject a partial,
    // foreign or invalid file before sending a single parameter gesture.
    juce::String serialise() const {
        auto root=std::make_unique<juce::DynamicObject>();
        root->setProperty("format","chimera-creative-v1");
        for(const auto& [id,value]:capture())if(id!="creativeOn")root->setProperty(id,double(value));
        return juce::JSON::toString(juce::var(root.release()));
    }
    bool restore(const juce::String& data) {
        auto json=juce::JSON::parse(data);
        auto* root=json.getDynamicObject();
        if(!root || root->getProperty("format").toString()!="chimera-creative-v1")return false;
        auto sound=capture();
        for(auto& [key,value]:sound){
            if(key=="creativeOn")continue;
            const auto& v=root->getProperty(key);
            if(!v.isInt() && !v.isInt64() && !v.isDouble())return false;
            const auto range=state.getParameter(postSlotID(slot,key))->getNormalisableRange();
            const double x=double(v);
            if(!std::isfinite(x) || x<range.start || x>range.end || std::abs(double(range.snapToLegalValue(float(x)))-x)>.0001)return false;
            value=float(x);
        }
        load(sound);clearChoice();return true;
    }
private:
    Slot& current() {return slots[size_t(slot)];}
    void clearChoice(){current().choice=0;setSlot(slot);}
    Sound capture() const {
        Sound result;
        const auto read=[&](const juce::String& id){result.emplace_back(id,state.getRawParameterValue(postSlotID(slot,id))->load());};
        for(auto key:{"creativeA","creativeB","creativeC","creativeMix","creativeOutput","creativeSync","creativeAttack",
                      "creativeLength","creativeStereo","creativePattern","creativeLaserMode"})read(key);
        for(int step=0;step<creativeSlicerSteps;++step)read(creativeStepKey(step));
        read("creativeModel");read("creativeOn");return result;
    }
    void write(const Sound& sound) {
        for(const auto& [key,value]:sound){
            auto* p=state.getParameter(postSlotID(slot,key));
            const float normal=p->convertTo0to1(value);
            if(std::abs(p->getValue()-normal)<1.e-6f)continue;
            p->beginChangeGesture();p->setValueNotifyingHost(normal);p->endChangeGesture();
        }
        if(changed)changed();
    }
    void load(Sound& sound) {
        current().undo=capture();
        if(sound.back().first=="creativeOn")sound.back().second=1.f;
        else sound.emplace_back("creativeOn",1.f);
        write(sound);undo.setEnabled(true);
    }
    void chooseFile(bool saving) {
        using Browser=juce::FileBrowserComponent;
        const auto data=saving?serialise():juce::String();
        chooser=std::make_unique<juce::FileChooser>(saving?"Save Creative preset":"Open Creative preset",juce::File{},"*.chimeracreative");
        juce::Component::SafePointer<CreativePresetBar> safe(this);
        chooser->launchAsync(Browser::canSelectFiles|(saving?Browser::saveMode|Browser::warnAboutOverwriting:Browser::openMode),
            [safe,saving,data,selected=slot](const juce::FileChooser& dialog){
                if(!safe)return;
                const auto file=dialog.getResult();if(file==juce::File{})return;
                if(saving){
                    const auto dest=file.withFileExtension(".chimeracreative");
                    if((dest==file || !dest.exists()) && dest.replaceWithText(data))return;
                }else if(safe->slot==selected && file.getSize()<=64*1024 && safe->restore(file.loadFileAsString()))return;
                juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon,"Creative preset",
                    saving?"Could not save this file. Choose a new name.":"Could not open the preset in the selected slot.");
            });
    }
    State& state;
    std::array<Slot,postSlotCount> slots;
    int slot{};
    juce::Label label;juce::ComboBox choice;
    juce::TextButton apply{"APPLY"},undo{"UNDO"},open{"OPEN"},save{"SAVE AS"};
    std::unique_ptr<juce::FileChooser> chooser;
};
} // namespace spectralforge::creativeUI
