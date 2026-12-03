// Saves the full editor and Easy mode as PNGs (not part of the test suite):
//   ChimeraEditorSnapshotProbe <directory>
#include "PluginEditor.h"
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
    auto* post=dynamic_cast<juce::Button*>(componentWithId(editor,"path.post"));
    if(post==nullptr || !post->isShowing() || !post->onClick){std::cerr<<"POST capture: visible navigation control missing\n";return false;}
    post->onClick();pumpPostUi();
    const char* names[]{"Polar Press","Discrete Lift","Air Band","Spin Cabinet","Tap Cloud","Hall Prime"};
    for(const auto* name:names){
        if(!chooseRackDemo(editor,name)){std::cerr<<"POST capture: unable to select "<<name<<"\n";return false;}
        pumpPostUi();
    }
    auto file=dir.getChildFile("post-rack-native.png");
    file.deleteFile();
    auto stream=file.createOutputStream();
    const auto pane=juce::Rectangle<int>(20,302,1140,438).getIntersection(editor.getLocalBounds());
    return pane.getHeight()>=400 && stream
        && juce::PNGImageFormat().writeImageToStream(editor.createComponentSnapshot(pane,true,1.f),*stream);
}
}
int main(int argc,char** argv){
    if(argc<2)return 2;
    juce::ScopedJuceInitialiser_GUI init;
    auto p=std::make_unique<ChimeraProcessor>();p->prepareToPlay(48000,256);
    std::unique_ptr<juce::AudioProcessorEditor> editor(p->createEditor());
    editor->setSize(1180,780);
    for(int i=0;i<20;++i)juce::MessageManager::getInstance()->runDispatchLoopUntil(20);
    const juce::File dir{juce::String(argv[1])};dir.createDirectory();
    auto* e=dynamic_cast<ChimeraEditor*>(editor.get());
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
