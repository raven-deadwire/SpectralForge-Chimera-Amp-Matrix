#pragma once
#include "AccessibleViewport.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <stdexcept>
inline juce::Component* editorSurface(juce::Component& root) {
    if(root.getComponentID()=="surface")return &root;
    for(auto* child:root.getChildren())if(auto* surface=editorSurface(*child))return surface;
    return nullptr;
}
// Exercise the same mixer action in native editor tests and the detached
// rack probes. Both presentations own the same controls and audio state.
template<class Editor> inline void selectStudioView(Editor& editor,bool studio) {
    auto* canvas=editorSurface(editor);
    auto* mixer=canvas?dynamic_cast<juce::Button*>(canvas->findChildWithID("preMixer")):nullptr;
    if(!mixer || !mixer->isVisible() || !mixer->isEnabled() || mixer->getToggleState()==editor.isStudio())
        throw std::runtime_error("Editor mixer action missing or inconsistent");
    if(editor.isStudio()==studio)return;
    mixer->triggerClick();
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+10000.;
    while(editor.isStudio()!=studio) {
        if(juce::Time::getMillisecondCounterHiRes()>=deadline || !juce::MessageManager::getInstance()->runDispatchLoopUntil(10))
            throw std::runtime_error("Editor mixer action did not switch presentation");
    }
    if(!mixer->isVisible() || !mixer->isEnabled() || mixer->getToggleState()==studio)
        throw std::runtime_error("Editor mixer action did not remain available for return");
}
// A viewport may intentionally show only part of a readable canvas. Require
// both ends of the target to be reachable, including after a window manager
// bounds an oversized test window. Ordinary non-editor bounds stay strict.
inline bool editorBoundsReachable(juce::Component& root,juce::Component& control) {
    for(auto* parent=control.getParentComponent();parent && parent!=&root;parent=parent->getParentComponent()) {
        auto* viewport=dynamic_cast<spectralforge::ui::AccessibleViewport*>(parent);
        if(!viewport || viewport->getComponentID()!="editorViewport")continue;
        auto* content=viewport->getViewedComponent();
        if(!content || !root.isParentOf(viewport))return false;
        const auto bounds=content->getLocalArea(&control,control.getLocalBounds());
        if(bounds.isEmpty() || !content->getLocalBounds().contains(bounds))return false;
        const auto previous=viewport->getViewPosition();
        viewport->setViewPosition(bounds.getPosition());
        const bool first=viewport->getViewArea().contains(bounds.getPosition());
        viewport->setViewPosition(bounds.getRight()-viewport->getMaximumVisibleWidth(),
                                  bounds.getBottom()-viewport->getMaximumVisibleHeight());
        const bool last=viewport->getViewArea().contains(juce::Point<int>{bounds.getRight()-1,bounds.getBottom()-1});
        viewport->setViewPosition(previous);
        return first && last;
    }
    return root.getLocalBounds().contains(root.getLocalArea(&control,control.getLocalBounds()));
}
