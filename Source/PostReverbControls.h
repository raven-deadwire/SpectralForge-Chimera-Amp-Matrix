#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PostSlots.h"
#include "ReverbControls.h"

// POST reverb controls (docs/POST_REVERB_CONTROLS.md): pre-delay, low cut,
// tone, width and freeze for the POST reverb of every slot. Appended at
// version hint 43, after every earlier parameter. At their defaults the
// reverb renders exactly as it did before they existed.
namespace spectralforge {
inline constexpr int postReverbControlsParameterVersion = 43, postReverbControlsPerSlot = 5;
inline constexpr int postReverbControlsParameterCount = postReverbControlsPerSlot * postSlotCount;
struct ReverbControlSpec {const char* id;const char* name;float minimum,maximum,initial;bool toggle;};
inline constexpr std::array<ReverbControlSpec, postReverbControlsPerSlot> reverbControlSpecs{{
    {"reverbpredelay", "Reverb pre-delay", 0.f, reverbPreDelayMaxMs, 0.f, false},
    {"reverblowcut", "Reverb low cut", reverbLowCutMinHz, reverbLowCutMaxHz, reverbLowCutMinHz, false},
    {"reverbtone", "Reverb tone", -1.f, 1.f, 0.f, false},
    {"reverbwidth", "Reverb width", 0.f, reverbWidthMax, 1.f, false},
    {"reverbfreeze", "Reverb freeze", 0.f, 1.f, 0.f, true}}};
inline juce::String reverbControlID(int slot, int control) { return postSlotID(slot, reverbControlSpecs[size_t(control)].id); }

// Slot 1 first, then slots 2 to 4, five parameters each.
inline void appendPostReverbControlParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    for (int slot = 0; slot < postSlotCount; ++slot)
        for (int control = 0; control < postReverbControlsPerSlot; ++control) {
            const auto& spec = reverbControlSpecs[size_t(control)];
            const juce::ParameterID id{reverbControlID(slot, control), postReverbControlsParameterVersion};const auto name = postSlotName(slot, spec.name);
            if (spec.toggle) layout.add(std::make_unique<juce::AudioParameterBool>(id, name, spec.initial > .5f));
            else layout.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>{spec.minimum, spec.maximum}, spec.initial));
        }
}

// The tempo shape (docs/POST_REVERB_SHAPE.md): shape, depth and length for every slot's reverb, appended at
// version hint 44. With the shape Off, the default, the reverb renders as it did before.
inline constexpr int postReverbShapeParameterVersion = 44, postReverbShapePerSlot = 3;
inline constexpr int postReverbShapeParameterCount = postReverbShapePerSlot * postSlotCount;
inline constexpr std::array<const char*, postReverbShapePerSlot> reverbShapeIDs{{"reverbshape", "reverbshapedepth", "reverbshapelength"}};
inline constexpr std::array<const char*, postReverbShapePerSlot> reverbShapeNames{{"Reverb shape", "Reverb shape depth", "Reverb shape length"}};
inline juce::StringArray reverbShapeChoices() { return {"Off", "Rise", "Rewind", "Chop", "Tide", "Duck"}; }
inline juce::StringArray reverbShapeLengthChoices() { return {"1/4", "1/2", "1 bar", "2 bars"}; }
inline constexpr int reverbShapeDefaultLength = 2;
inline juce::String reverbShapeID(int slot, int control) { return postSlotID(slot, reverbShapeIDs[size_t(control)]); }
inline void appendPostReverbShapeParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    constexpr int v = postReverbShapeParameterVersion;
    for (int slot = 0; slot < postSlotCount; ++slot) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbShapeID(slot, 0), v}, postSlotName(slot, reverbShapeNames[0]), reverbShapeChoices(), 0));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbShapeID(slot, 1), v}, postSlotName(slot, reverbShapeNames[1]), juce::NormalisableRange<float>{0.f, 1.f}, 1.f));
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbShapeID(slot, 2), v}, postSlotName(slot, reverbShapeNames[2]), reverbShapeLengthChoices(), reverbShapeDefaultLength));
    }
}

// DECAY (docs/POST_REVERB_DECAY.md): the reverb's decay time in seconds for every slot, appended at version
// hint 45. Below reverbDecayMinSeconds, the default, SIZE sets the decay and the reverb renders as it did.
inline constexpr int postReverbDecayParameterVersion = 45, postReverbDecayPerSlot = 1;
inline constexpr int postReverbDecayParameterCount = postReverbDecayPerSlot * postSlotCount;
inline juce::String reverbDecayID(int slot) { return postSlotID(slot, "reverbdecay"); }
inline juce::String reverbDecayText(float seconds) { return seconds < reverbDecayMinSeconds ? juce::String("SIZE") : juce::String(seconds, seconds < 10.f ? 2 : 1) + " s"; }
inline void appendPostReverbDecayParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    juce::NormalisableRange<float> range{0.f, reverbDecayMaxSeconds};range.setSkewForCentre(2.f);
    for (int slot = 0; slot < postSlotCount; ++slot)
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbDecayID(slot), postReverbDecayParameterVersion}, postSlotName(slot, "Reverb decay"), range, 0.f,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return reverbDecayText(v); })
                .withValueFromStringFunction([](const juce::String& t) { return t.trim().equalsIgnoreCase("SIZE") ? 0.f : t.getFloatValue(); })));
}
// More of the tempo shape (docs/POST_REVERB_SHAPE_MORE.md): bars or seconds, the length in seconds, the curve and
// the tone morph for every slot, appended at version hint 46. At the defaults the shape is what it was.
inline constexpr int postReverbShapeMoreParameterVersion = 46, postReverbShapeMorePerSlot = 4;
inline constexpr int postReverbShapeMoreParameterCount = postReverbShapeMorePerSlot * postSlotCount;
inline constexpr std::array<const char*, postReverbShapeMorePerSlot> reverbShapeMoreIDs{{"reverbshapeunit", "reverbshapeseconds", "reverbshapecurve", "reverbshapemorph"}};
inline constexpr std::array<const char*, postReverbShapeMorePerSlot> reverbShapeMoreNames{{"Reverb shape unit", "Reverb shape seconds", "Reverb shape curve", "Reverb shape morph"}};
inline juce::StringArray reverbShapeUnitChoices() { return {"Bars", "Seconds"}; }
inline juce::String reverbShapeMoreID(int slot, int control) { return postSlotID(slot, reverbShapeMoreIDs[size_t(control)]); }
inline void appendPostReverbShapeMoreParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    constexpr int v = postReverbShapeMoreParameterVersion;
    juce::NormalisableRange<float> seconds{reverbShapeMinSeconds, reverbShapeMaxSeconds};seconds.setSkewForCentre(1.f);
    for (int slot = 0; slot < postSlotCount; ++slot) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbShapeMoreID(slot, 0), v}, postSlotName(slot, reverbShapeMoreNames[0]), reverbShapeUnitChoices(), 0));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbShapeMoreID(slot, 1), v}, postSlotName(slot, reverbShapeMoreNames[1]), seconds, 1.f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbShapeMoreID(slot, 2), v}, postSlotName(slot, reverbShapeMoreNames[2]), juce::NormalisableRange<float>{-1.f, 1.f}, 0.f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbShapeMoreID(slot, 3), v}, postSlotName(slot, reverbShapeMoreNames[3]), juce::NormalisableRange<float>{-1.f, 1.f}, 0.f));
    }
}
// Character (docs/POST_REVERB_CHARACTER.md): converter, dirt and drift for every slot's reverb, appended at
// version hint 47. At the defaults (Off, 0, 0) the reverb renders as it did.
inline constexpr int postReverbCharacterParameterVersion = 47, postReverbCharacterPerSlot = 3;
inline constexpr int postReverbCharacterParameterCount = postReverbCharacterPerSlot * postSlotCount;
inline constexpr std::array<const char*, postReverbCharacterPerSlot> reverbCharacterIDs{{"reverbconverter", "reverbdirt", "reverbdrift"}};
inline constexpr std::array<const char*, postReverbCharacterPerSlot> reverbCharacterNames{{"Reverb converter", "Reverb dirt", "Reverb drift"}};
inline juce::StringArray reverbConverterChoices() { return {"Off", "Early", "Middle", "Late"}; }
inline juce::String reverbCharacterID(int slot, int control) { return postSlotID(slot, reverbCharacterIDs[size_t(control)]); }
inline void appendPostReverbCharacterParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    constexpr int v = postReverbCharacterParameterVersion;
    for (int slot = 0; slot < postSlotCount; ++slot) {
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbCharacterID(slot, 0), v}, postSlotName(slot, reverbCharacterNames[0]), reverbConverterChoices(), 0));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbCharacterID(slot, 1), v}, postSlotName(slot, reverbCharacterNames[1]), juce::NormalisableRange<float>{0.f, 1.f}, 0.f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbCharacterID(slot, 2), v}, postSlotName(slot, reverbCharacterNames[2]), juce::NormalisableRange<float>{0.f, 1.f}, 0.f));
    }
}
// Shimmer (docs/POST_REVERB_SHIMMER.md): amount and interval for every slot's reverb, appended at version hint 48.
// At amount 0, the default, the reverb renders as it did.
inline constexpr int postReverbShimmerParameterVersion = 48, postReverbShimmerPerSlot = 2;
inline constexpr int postReverbShimmerParameterCount = postReverbShimmerPerSlot * postSlotCount;
inline constexpr std::array<const char*, postReverbShimmerPerSlot> reverbShimmerIDs{{"reverbshimmer", "reverbshimmerinterval"}};
inline constexpr std::array<const char*, postReverbShimmerPerSlot> reverbShimmerNames{{"Reverb shimmer", "Reverb shimmer interval"}};
inline juce::StringArray reverbShimmerIntervalChoices() { return {"Octave up", "Fifth up", "Octave down"}; }
inline juce::String reverbShimmerID(int slot, int control) { return postSlotID(slot, reverbShimmerIDs[size_t(control)]); }
inline void appendPostReverbShimmerParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    constexpr int v = postReverbShimmerParameterVersion;
    for (int slot = 0; slot < postSlotCount; ++slot) {
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbShimmerID(slot, 0), v}, postSlotName(slot, reverbShimmerNames[0]), juce::NormalisableRange<float>{0.f, 1.f}, 0.f));
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbShimmerID(slot, 1), v}, postSlotName(slot, reverbShimmerNames[1]), reverbShimmerIntervalChoices(), 0));
    }
}
// Key (docs/POST_REVERB_KEY.md): amount, root, scale, tune and ring for every slot's reverb, appended at version
// hint 49. At amount 0, the default, the reverb renders as it did.
inline constexpr int postReverbKeyParameterVersion = 49, postReverbKeyPerSlot = 5;
inline constexpr int postReverbKeyParameterCount = postReverbKeyPerSlot * postSlotCount;
inline constexpr std::array<const char*, postReverbKeyPerSlot> reverbKeyIDs{{"reverbkey", "reverbkeyroot", "reverbkeyscale", "reverbkeytune", "reverbkeyring"}};
inline constexpr std::array<const char*, postReverbKeyPerSlot> reverbKeyNames{{"Reverb key", "Reverb key root", "Reverb key scale", "Reverb key tune", "Reverb key ring"}};
inline juce::StringArray reverbKeyRootChoices() { return {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"}; }
inline juce::StringArray reverbKeyScaleChoices() { return {"Major", "Minor", "Dorian", "Minor pentatonic", "Major pentatonic"}; }
inline juce::String reverbKeyID(int slot, int control) { return postSlotID(slot, reverbKeyIDs[size_t(control)]); }
inline void appendPostReverbKeyParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    constexpr int v = postReverbKeyParameterVersion;
    for (int slot = 0; slot < postSlotCount; ++slot) {
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbKeyID(slot, 0), v}, postSlotName(slot, reverbKeyNames[0]), juce::NormalisableRange<float>{0.f, 1.f}, 0.f));
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbKeyID(slot, 1), v}, postSlotName(slot, reverbKeyNames[1]), reverbKeyRootChoices(), 0));
        layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{reverbKeyID(slot, 2), v}, postSlotName(slot, reverbKeyNames[2]), reverbKeyScaleChoices(), 0));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbKeyID(slot, 3), v}, postSlotName(slot, reverbKeyNames[3]), juce::NormalisableRange<float>{-50.f, 50.f}, 0.f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbKeyID(slot, 4), v}, postSlotName(slot, reverbKeyNames[4]), juce::NormalisableRange<float>{0.f, 1.f}, .5f));
    }
}
// A drawn shape (docs/POST_REVERB_DRAW.md): a switch and sixteen levels for every slot's reverb, appended at
// version hint 51 (the SYNTH effect order took 50). With the switch off, the default, the reverb renders as it did.
inline constexpr int postReverbDrawParameterVersion = 51, postReverbDrawPerSlot = 1 + reverbShapeStepCount;
inline constexpr int postReverbDrawParameterCount = postReverbDrawPerSlot * postSlotCount;
// control 0 is the switch; 1 to 16 are the steps.
inline juce::String reverbDrawID(int slot, int control) { return postSlotID(slot, control == 0 ? juce::String("reverbshapedrawn") : "reverbshapestep" + juce::String(control)); }
inline juce::String reverbDrawName(int slot, int control) { return postSlotName(slot, control == 0 ? juce::String("Reverb shape drawn") : "Reverb shape step " + juce::String(control)); }
inline void appendPostReverbDrawParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    constexpr int v = postReverbDrawParameterVersion;
    for (int slot = 0; slot < postSlotCount; ++slot) {
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{reverbDrawID(slot, 0), v}, reverbDrawName(slot, 0), false));
        for (int step = 1; step <= reverbShapeStepCount; ++step)
            layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{reverbDrawID(slot, step), v}, reverbDrawName(slot, step), juce::NormalisableRange<float>{0.f, 1.f}, 1.f));
    }
}
// The key from MIDI (docs/POST_REVERB_KEY_MIDI.md): one switch for every slot's reverb, appended at version hint 52.
// Off, the default, the key is its root and scale as before.
inline constexpr int postReverbKeyMidiParameterVersion = 52, postReverbKeyMidiParameterCount = postSlotCount;
inline juce::String reverbKeyMidiID(int slot) { return postSlotID(slot, "reverbkeymidi"); }
inline void appendPostReverbKeyMidiParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    for (int slot = 0; slot < postSlotCount; ++slot)
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{reverbKeyMidiID(slot), postReverbKeyMidiParameterVersion}, postSlotName(slot, "Reverb key from MIDI"), false));
}
// The key found from the playing (docs/POST_REVERB_KEY_AUTO.md): one switch for every slot's reverb, appended at
// version hint 53. Off, the default, nothing is listened for and the key is as before.
inline constexpr int postReverbKeyAutoParameterVersion = 53, postReverbKeyAutoParameterCount = postSlotCount;
inline juce::String reverbKeyAutoID(int slot) { return postSlotID(slot, "reverbkeyauto"); }
inline void appendPostReverbKeyAutoParameters(juce::AudioProcessorValueTreeState::ParameterLayout& layout) {
    for (int slot = 0; slot < postSlotCount; ++slot)
        layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{reverbKeyAutoID(slot), postReverbKeyAutoParameterVersion}, postSlotName(slot, "Reverb key auto"), false));
}
// What a found key is called: "A major", "C# minor"; "" below 0.
inline juce::String reverbKeyFoundName(int key) { return key < 0 ? juce::String() : reverbKeyRootChoices()[key % 12] + (key >= 12 ? " minor" : " major"); }
// Every reverb bank appended after the shape's. The parameter-count checks of the tests count from the end
// through this, so a later reverb bank is added here and nowhere else.
inline constexpr int postReverbAfterShapeParameterCount = postReverbDecayParameterCount + postReverbShapeMoreParameterCount + postReverbCharacterParameterCount + postReverbShimmerParameterCount + postReverbKeyParameterCount
    + 1   // the SYNTH effect order (version hint 50, SynthEffects.h), between the key and the drawn shape
    + postReverbDrawParameterCount + postReverbKeyMidiParameterCount + postReverbKeyAutoParameterCount;
// The reverb banks appended to every slot after the slots' own banks.
inline constexpr bool isPostReverbAddedVersion(int version) noexcept { return version == postReverbControlsParameterVersion || version == postReverbShapeParameterVersion || version == postReverbDecayParameterVersion || version == postReverbShapeMoreParameterVersion || version == postReverbCharacterParameterVersion || version == postReverbShimmerParameterVersion || version == postReverbKeyParameterVersion || version == postReverbDrawParameterVersion || version == postReverbKeyMidiParameterVersion || version == postReverbKeyAutoParameterVersion; }

struct PostReverbControlParameters {
    std::array<std::atomic<float>*, postReverbControlsPerSlot> values{};
    std::array<std::atomic<float>*, postReverbShapePerSlot> shape{};
    std::atomic<float>* decay{};
    std::array<std::atomic<float>*, postReverbShapeMorePerSlot> more{};
    std::array<std::atomic<float>*, postReverbCharacterPerSlot> character{};
    std::array<std::atomic<float>*, postReverbShimmerPerSlot> shimmer{};
    std::array<std::atomic<float>*, postReverbKeyPerSlot> key{};
    std::array<std::atomic<float>*, postReverbDrawPerSlot> draw{};
    std::atomic<float>* keyMidi{};
    std::atomic<float>* keyAuto{};
    void bind(juce::AudioProcessorValueTreeState& state, int slot) {
        for (int i = 0; i < postReverbControlsPerSlot; ++i) values[size_t(i)] = state.getRawParameterValue(reverbControlID(slot, i));
        for (int i = 0; i < postReverbShapePerSlot; ++i) shape[size_t(i)] = state.getRawParameterValue(reverbShapeID(slot, i));
        decay = state.getRawParameterValue(reverbDecayID(slot));
        for (int i = 0; i < postReverbShapeMorePerSlot; ++i) more[size_t(i)] = state.getRawParameterValue(reverbShapeMoreID(slot, i));
        for (int i = 0; i < postReverbCharacterPerSlot; ++i) character[size_t(i)] = state.getRawParameterValue(reverbCharacterID(slot, i));
        for (int i = 0; i < postReverbShimmerPerSlot; ++i) shimmer[size_t(i)] = state.getRawParameterValue(reverbShimmerID(slot, i));
        for (int i = 0; i < postReverbKeyPerSlot; ++i) key[size_t(i)] = state.getRawParameterValue(reverbKeyID(slot, i));
        for (int i = 0; i < postReverbDrawPerSlot; ++i) draw[size_t(i)] = state.getRawParameterValue(reverbDrawID(slot, i));
        keyMidi = state.getRawParameterValue(reverbKeyMidiID(slot));
        keyAuto = state.getRawParameterValue(reverbKeyAutoID(slot));
    }
    // tempo and ppq are the session's, set by the caller.
    ReverbControls read() const noexcept {
        ReverbControls k;
        k.preDelayMs = values[0]->load();k.lowCutHz = values[1]->load();k.tone = values[2]->load();k.width = values[3]->load();k.freeze = values[4]->load() > .5f;
        k.shape = juce::roundToInt(shape[0]->load());k.shapeDepth = shape[1]->load();k.shapeLength = juce::roundToInt(shape[2]->load());
        k.decaySeconds = decay->load();
        k.shapeInSeconds = more[0]->load() > .5f;k.shapeSeconds = more[1]->load();k.shapeCurve = more[2]->load();k.shapeMorph = more[3]->load();
        k.converter = juce::roundToInt(character[0]->load());k.dirt = character[1]->load();k.drift = character[2]->load();
        k.shimmer = shimmer[0]->load();k.shimmerInterval = juce::roundToInt(shimmer[1]->load());
        k.keyAmount = key[0]->load();k.keyRoot = juce::roundToInt(key[1]->load());k.keyScale = juce::roundToInt(key[2]->load());k.keyTuneCents = key[3]->load();k.keyRing = key[4]->load();
        k.keyFromMidi = keyMidi->load() > .5f;k.keyAuto = keyAuto->load() > .5f;
        k.shapeDrawn = draw[0]->load() > .5f;if (k.shapeDrawn) for (int i = 0; i < reverbShapeStepCount; ++i) k.shapeSteps[size_t(i)] = draw[size_t(i) + 1]->load();
        return k;
    }
};
} // namespace spectralforge
