#pragma once
#include "PluginProcessor.h"

namespace parameterLayoutTests {
// POST parallel routing follows the complete extra PRE bank.
inline int countThroughV55(const juce::AudioProcessor& processor) {
    return processor.getParameters().size()-spectralforge::postParallelParameterCount;
}
// Older append-only checks use offsets from the end of version 53. Keep their
// boundary independent of the later six heads (54) and extra PRE owners (55).
inline int countThroughV53(const juce::AudioProcessor& processor) {
    return countThroughV55(processor)-spectralforge::expansionAmpParameterCount()-spectralforge::extraPedalParameterCount;
}
}
