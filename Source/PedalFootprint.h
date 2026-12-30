#pragma once
#include "PedalBoardCatalog.h"

namespace spectralforge::pedalStudio {
// Signal owners and physical cells are separate. A rocker has one bank of
// parameters. The empty position across from it stays electrically dry.
inline bool fullHeight(int model) noexcept {
    return model==30 || model==43 || model==47 || model==51;
}
inline int across(int position) noexcept {
    return (position+pedalParallelSplit)%pedalBoardCapacity;
}
inline int atPosition(const PedalBoardState& state,int position) noexcept {
    return state.instances[size_t(state.order[size_t(position)])].model;
}
inline bool covered(const PedalBoardState& state,int position) noexcept {
    return !atPosition(state,position) && fullHeight(atPosition(state,across(position)));
}
inline bool canReplace(const PedalBoardState& state,int position,int model) noexcept {
    // A legacy pair can be edited or removed, but a new pair cannot collide.
    return !model || (!covered(state,position) && (!fullHeight(model)
        || !atPosition(state,across(position)) || fullHeight(atPosition(state,position))));
}
inline int copyTarget(const PedalBoardState& state,int model) noexcept {
    for(int i=0;model && i<pedalBoardCapacity;++i)
        if(!atPosition(state,i) && canReplace(state,i,model))return state.order[size_t(i)];
    return -1;
}
inline int conflicts(const PedalBoardState& state) noexcept {
    int count=0;
    for(int i=0;i<pedalBoardCapacity;++i)
        if(fullHeight(atPosition(state,i)) && atPosition(state,across(i)))++count;
    return count;
}

// An insertion in Studio or Mixer skips cells under a stationary rocker.
// Keep the original endpoint swap across parallel paths. Reject a new
// collision before touching the undo stack, order, MIDI or parameter banks.
inline bool moveOrder(PedalBoardState& state,int source,int dest,bool physical) {
    if(!juce::isPositiveAndBelow(source,pedalBoardCapacity) ||
       !juce::isPositiveAndBelow(dest,pedalBoardCapacity) || source==dest)return false;
    const int before=physical?conflicts(state):0;
    if(physical && (covered(state,source) || covered(state,dest)))return false;
    auto order=state.order;
    if(state.parallel && (source<pedalParallelSplit)!=(dest<pedalParallelSplit)) {
        std::swap(order[size_t(source)],order[size_t(dest)]);
    } else {
        const int step=source<dest?1:-1;
        int previous=source;
        for(int i=source+step;i!=dest+step;i+=step) {
            if(physical && covered(state,i))continue;
            order[size_t(previous)]=order[size_t(i)];
            previous=i;
        }
        order[size_t(dest)]=state.order[size_t(source)];
    }
    std::swap(state.order,order);
    if(!physical || conflicts(state)<=before)return true;
    state.order=order;
    return false;
}
} // namespace spectralforge::pedalStudio
