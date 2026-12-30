// Saves the full editor and Easy mode as PNGs (not part of the test suite):
//   ChimeraEditorSnapshotProbe <directory>
//   ChimeraEditorSnapshotProbe --manual-practice <empty-directory>
#include "PluginEditor.h"
#include "ManualPracticeCapture.h"
#include <array>
#include <iostream>
namespace {
void save(juce::Component& c,const juce::File& f){f.deleteFile();juce::FileOutputStream out(f);juce::PNGImageFormat().writeImageToStream(c.createComponentSnapshot(c.getLocalBounds(),true,1.f),out);}
}
namespace {
juce::Component* componentWithId(juce::Component& root,const juce::String& id) {
    if(root.getComponentID()==id)return &root;
    for(auto* c:root.getChildren())if(auto* found=componentWithId(*c,id))return found;
    return nullptr;
}
void pumpPostUi() { juce::MessageManager::getInstance()->runDispatchLoopUntil(350); }
bool chooseRackDemo(juce::Component& root,const juce::String& name) {
    if(auto* box=dynamic_cast<juce::ComboBox*>(&root);box!=nullptr && box->isShowing()){
        for(int i=0;i<box->getNumItems();++i)if(box->getItemText(i).equalsIgnoreCase(name)){
            box->setSelectedItemIndex(i,juce::dontSendNotification);
            if(box->onChange)box->onChange();
            return box->getText().equalsIgnoreCase(name);
        }
    }
    for(auto* c:root.getChildren())if(chooseRackDemo(*c,name))return true;
    return false;
}
bool capturePostRack(juce::AudioProcessorEditor& editor,const juce::File& dir) {
    selectStudioView(dynamic_cast<ChimeraEditor&>(editor),false);
    auto* post=dynamic_cast<juce::Button*>(componentWithId(editor,"path.post"));
    if(post==nullptr || !post->isShowing() || !post->onClick){std::cerr<<"POST capture: visible navigation control missing\n";return false;}
    post->onClick();pumpPostUi();
    const auto pane=juce::Rectangle<int>(20,302,1140,438).getIntersection(editor.getLocalBounds());
    if(pane.getHeight()<400)return false;
    const auto shift=[&](int steps){
        auto* button=dynamic_cast<juce::TextButton*>(componentWithId(editor,steps>0?"postRackDown":"postRackUp"));
        for(int i=0;i<(steps>0?steps:-steps);++i){
            if(!button || !button->isShowing() || !button->isEnabled() || !button->onClick)return false;
            button->onClick();pumpPostUi();
        }
        return true;
    };
    const auto capture=[&](const char* file,const auto& names){
        for(const auto* name:names){
            if(!chooseRackDemo(editor,name)){std::cerr<<"POST capture: unable to select "<<name<<"\n";return false;}
            pumpPostUi();
        }
        auto png=dir.getChildFile(file);png.deleteFile();
        auto stream=png.createOutputStream();
        return stream && juce::PNGImageFormat().writeImageToStream(editor.createComponentSnapshot(pane,true,1.f),*stream);
    };
    if(!capture("post-rack-native.png",std::array{"Polar Press","Discrete Lift","Air Band","Spin Cabinet"}))return false;
    if(!shift(2) || !capture("post-rack-native-lower.png",std::array{"Tap Cloud","Hall Prime"}))return false;
    if(!shift(-2) || !capture("post-rack-legacy.png",std::array{"FET Limiter","Blue Channel","Passive Tube","Spatial Chorus"}))return false;
    if(!shift(2) || !capture("post-rack-legacy-lower.png",std::array{"Orbit 201","Hall 224"}))return false;
    for(const auto* id:{"postSlot2.2","postSlot4.4"}){
        auto* slot=dynamic_cast<juce::Button*>(componentWithId(editor,id));
        if(slot==nullptr || !slot->isShowing() || !slot->onClick){std::cerr<<"POST capture: slot not reachable: "<<id<<"\n";return false;}
        slot->onClick();pumpPostUi();
        if(!slot->getToggleState()){std::cerr<<"POST capture: slot not selected: "<<id<<"\n";return false;}
    }
    return capture("post-rack-mixed-slots.png",std::array{"Air Band","Memory Trail"});
}
}
int main(int argc,char** argv){
    if(argc<2)return 2;
    juce::ScopedJuceInitialiser_GUI init;
    const bool practice = juce::String(argv[1]) == "--manual-practice";
    if (practice && argc != 3) return 2;
    auto p=std::make_unique<ChimeraProcessor>();
    if (practice) p->setRateAndBufferSizeDetails(48000, 256);
    p->prepareToPlay(48000,256);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1180,780);
    for(int i=0;i<20;++i)juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    auto* e=dynamic_cast<ChimeraEditor*>(editor.get());
    if(practice){
        if(e==nullptr)return 3;
        return manualPractice::run(*p,*e,juce::File::getCurrentWorkingDirectory().getChildFile(argv[2]));
    }
    const juce::File dir{juce::String(argv[1])};dir.createDirectory();
    if(argc==3 && juce::String(argv[2])=="--post-art"){
        if(e==nullptr)return 3;
        e->setEasyMode(false,false);
        editor->setVisible(true);editor->addToDesktop(0);pumpPostUi();
        const bool ok=capturePostRack(*editor,dir);
        editor->removeFromDesktop();
        editor.reset();
        return ok?0:4;
    }
    for(bool easy:{false,true}){
        if(e)e->setEasyMode(easy);for(int i=0;i<10;++i)juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
        save(*editor,dir.getChildFile(easy?"editor_easy.png":"editor_full.png"));
    }
    editor.reset();return 0;
}
