#pragma once
#include "PluginEditor.h"
#include "EditorSurface.h"
#include "IRBrowserPanel.h"
#include "ReleaseInfo.h"
#include <cmath>
#include <iostream>
#include <stdexcept>

// Only used by ChimeraEditorSnapshotProbe. All navigation is in the production
// editor, including the detached dialog opened by the global IR LIBRARY button.
namespace manualPractice {
inline void require(bool ok, const juce::String& message) {
    if (!ok) throw std::runtime_error(message.toStdString());
}

inline void pump(int ms = 50) {
    require(juce::MessageManager::getInstance()->runDispatchLoopUntil(ms), "Native UI loop stopped");
}

template<class Predicate> void waitFor(Predicate ready, const juce::String& message) {
    const auto deadline = juce::Time::getMillisecondCounterHiRes() + 5000.;
    while (!ready() && juce::Time::getMillisecondCounterHiRes() < deadline) pump(20);
    require(ready(), message);
}

template<class T> T* findVisible(juce::Component& root, const juce::String& key) {
    if (!root.isShowing()) return nullptr;
    if (root.getComponentID() == key || root.getName() == key)
        if (auto* c = dynamic_cast<T*>(&root)) return c;
    for (auto* child : root.getChildren())
        if (auto* c = findVisible<T>(*child, key)) return c;
    return nullptr;
}

template<class T> T& control(juce::Component& root, const juce::String& key) {
    auto* c = findVisible<T>(root, key);
    require(c != nullptr && !c->getLocalBounds().isEmpty() && c->isEnabled(),
            "Missing or disabled visible control: " + key);
    return *c;
}

inline void click(juce::Component& root, const char* key) {
    auto& button = control<juce::Button>(root, key);
    require(bool(button.onClick), juce::String(key) + " has no click action");
    button.triggerClick();
}

inline float raw(ChimeraProcessor& p, const juce::String& id) {
    const auto* value = p.parameters().getRawParameterValue(id);
    require(value != nullptr, "Missing parameter: " + id);
    return value->load();
}

inline void set(ChimeraProcessor& p, const juce::String& id, float v) {
    auto* parameter = p.parameters().getParameter(id);
    require(parameter != nullptr, "Missing parameter: " + id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(v));
    require(std::abs(raw(p, id) - v) < 0.001f, "Unexpected value for " + id);
}

using Properties = std::initializer_list<std::pair<const char*, juce::var>>;
inline juce::var object(Properties fields = {}) {
    juce::var result(new juce::DynamicObject());
    for (const auto& field : fields) result.getDynamicObject()->setProperty(field.first, field.second);
    return result;
}

struct Frame {
    juce::var conditions;
    juce::MemoryBlock encoded;
};

inline Frame frame(juce::Component& surface, const char* filename, Properties properties) {
    require(surface.isShowing() && surface.getPeer() != nullptr, "Capture needs a visible native peer");
    auto img = surface.createComponentSnapshot(surface.getLocalBounds(), true, 1.f);
    require(img.isValid() && img.getWidth() == surface.getWidth() && img.getHeight() == surface.getHeight(),
            "Snapshot failed or dimensions changed");
    Frame result{object(properties), {}};
    auto& state = *result.conditions.getDynamicObject();
    state.setProperty("file", filename);
    state.setProperty("width", img.getWidth());
    state.setProperty("height", img.getHeight());
    {
        juce::MemoryOutputStream png(result.encoded, false);
        require(juce::PNGImageFormat().writeImageToStream(img, png), "PNG encoding failed");
    }
    return result;
}

inline juce::String chooseAmp(ChimeraProcessor& p, ChimeraEditor& e, int lane, const char* name) {
    const auto suffix = juce::String(lane + 1);
    auto& selector = control<AmpSelector>(e, "ampSelect" + suffix);
    auto& head = control<AmpHeadControlView>(e, "ampHead" + suffix);
    int id = 0;
    for (int i = 0; i < selector.getNumItems(); ++i)
        if (selector.getItemText(i) == name) id = selector.getItemId(i);
    require(id > 0 && selector.selectMenuResult(id), "Amp selection failed: " + juce::String(name));
    waitFor([&]{ return p.selectedAmpModel(lane) == id - 1 && head.displayedModel() == id - 1
                     && selector.getText() == name; }, "Processor and HEAD disagree: " + juce::String(name));
    return selector.getText();
}

inline Frame dual(ChimeraProcessor& p, ChimeraEditor& e) {
    set(p, "mode", 1);
    set(p, "dualtype", 0);
    set(p, "dualblend", 0.5f);
    waitFor([&]{ auto* mode = findVisible<juce::ComboBox>(e, "Routing Mode");
                 return mode && mode->getText() == "DUAL" && findVisible<juce::Component>(e, "cabRoomOverview"); },
            "DUAL routing did not open its cabinet room");
    click(e, "path.head");
    waitFor([&]{ return findVisible<AmpSelector>(e, "ampSelect2") != nullptr; }, "DUAL HEAD did not open");
    waitFor([&]{ return !control<juce::Button>(e, "path.head").isDown(); }, "HEAD button did not settle");
    const auto first = chooseAmp(p, e, 0, "Twinstone");
    const auto second = chooseAmp(p, e, 1, "Weald 50");
    const auto& mode = control<juce::ComboBox>(e, "Routing Mode");
    const auto& type = control<juce::ComboBox>(e, "Dual type");
    const auto& mix = control<juce::Slider>(e, "dualblend");
    require(control<juce::Button>(e, "path.head").getToggleState() && !findVisible<AmpSelector>(e, "ampSelect3")
            && type.getText() == "BLEND" && std::abs(mix.getValue() - .5) < .001,
            "Expected HEAD with two active rigs and centered BLEND");
    return frame(e, "dual.png", {{"mode", mode.getText()}, {"page", "HEAD"}, {"type", type.getText()},
          {"blend", mix.getValue()}, {"rig1", first}, {"rig2", second}});
}

inline IRBrowserPanel* libraryWindow() {
    for (int i = 0; i < juce::TopLevelWindow::getNumTopLevelWindows(); ++i)
        if (auto* dialog = dynamic_cast<juce::DialogWindow*>(juce::TopLevelWindow::getTopLevelWindow(i)))
            if (dialog->isShowing() && dialog->getName() == "SpectralForge Chimera / Cabinet library / Rig 1")
                if (auto* panel = dynamic_cast<IRBrowserPanel*>(spectralforge::ui::dialogContent(*dialog))) return panel;
    return nullptr;
}

inline Frame cabinet(ChimeraProcessor& p, ChimeraEditor& e) {
    // Start from a different source. Clicking LOAD after the snapshot must
    // really change Rig 1 / Mic A, rather than merely closing the window.
    set(p, "cabtype1", 2);
    set(p, "ocab1_Aon", 1);
    click(e, "irlibrary");
    waitFor([]{ return libraryWindow() != nullptr; }, "Rig 1 Cabinet Library did not open");
    auto& lib = *libraryWindow();
    // LaunchOptions may switch title bars after sizing the window, leaving
    // platform-specific spare space in the client. Restore the panel's design
    // size before capturing its complete content, including the action row.
    auto* dialog = lib.findParentComponentOfClass<juce::DialogWindow>();
    require(dialog != nullptr, "IR library lost its native dialog");
    if (dialog->getContentComponent() == &lib) dialog->setContentComponentSize(1000, 672);
    else lib.setSize(1000, 672);
    waitFor([&]{ return lib.getWidth() == 1000 && lib.getHeight() == 672; }, "IR library design size not available");
    for (auto* child : lib.getChildren())
        require(!child->isVisible() || lib.getLocalBounds().contains(child->getBounds()),
                "IR library control outside capture area: " + child->getComponentID());
    auto& search = control<juce::TextEditor>(lib, "irsearch");
    auto& filter = control<juce::ComboBox>(lib, "iravailability");
    auto& list = control<juce::ListBox>(lib, "irlist");
    auto& details = control<juce::TextEditor>(lib, "ircapturedetails");
    filter.setSelectedId(3, juce::sendNotificationSync);
    search.setText("V30", false);
    require(bool(search.onTextChange), "IR search has no filter action");
    search.onTextChange();
    require(list.getListBoxModel() && list.getListBoxModel()->getNumRows() == 1 && filter.getText() == "Factory",
            "Factory V30 search must produce exactly one result");
    list.selectRow(0);
    const auto filename = spectralforge::IRMetadata::factoryFilename(0);
    auto& load = control<juce::Button>(lib, "irload");
    require(list.getSelectedRow() == 0 && details.getText().contains("File: " + filename)
            && details.getText().contains("Shure SM57") && load.getButtonText() == "LOAD INTO RIG",
            "Factory V30 preview or LOAD INTO RIG is missing");
    auto result = frame(lib, "cabinet-library.png", {{"mode", control<juce::ComboBox>(e, "Routing Mode").getText()},
        {"rig", 1}, {"search", search.getText()}, {"filter", filter.getText()}, {"filename", filename},
        {"loadEnabled", load.isEnabled()}, {"libraryStatus", control<juce::Label>(lib, "irstatus").getText()}});
    click(lib, "irload");
    waitFor([&]{ return libraryWindow() == nullptr && raw(p, "cabtype1") == 1 && raw(p, "ocab1_Aon") == 0; },
            "LOAD INTO RIG did not commit the selected factory IR to Rig 1 / Mic A");
    result.conditions.getDynamicObject()->setProperty("loadedSource", int(raw(p, "cabtype1")));
    return result;
}

inline Frame dynamics(ChimeraProcessor& p, ChimeraEditor& e) {
    set(p, "mode", 0);
    set(p, "mbBandCount", 0);
    set(p, "mbOn", 1);
    set(p, "mbBand2_mode", 0);
    set(p, "mbBand2_bypass", 0);
    set(p, "mbBand2_solo", 0);
    set(p, "mbBand2_threshold", -24);
    set(p, "mbBand2_ratio", 3);
    waitFor([&]{ return control<juce::ComboBox>(e, "Routing Mode").getText() == "CLASSIC"; },
            "CLASSIC routing did not settle");
    click(e, "commonDynamics.open.multiband");
    waitFor([&]{ return findVisible<juce::ComboBox>(e, "commonDynamics.multibandBand") != nullptr; },
            "MULTIBAND did not open");
    waitFor([&]{ return !control<juce::Button>(e, "commonDynamics.open.multiband").isDown(); },
            "MULTIBAND entry did not settle");
    auto& band = control<juce::ComboBox>(e, "commonDynamics.multibandBand");
    band.setSelectedId(2, juce::sendNotificationSync);
    const auto& threshold = control<juce::Slider>(e, "mbBand2_threshold");
    const auto& ratio = control<juce::Slider>(e, "mbBand2_ratio");
    const auto& count = control<juce::ComboBox>(e, "mbBandCount");
    require(count.getText() == "4 BANDS" && band.getText() == "Band 2 / LOW MID"
            && control<juce::Button>(e, "mbOn").getToggleState()
            && !control<juce::Button>(e, "mbBand2_bypass").getToggleState()
            && !control<juce::Button>(e, "mbBand2_solo").getToggleState()
            && !findVisible<juce::Slider>(e, "mbBand1_threshold")
            && std::abs(threshold.getValue() + 24) < .001 && std::abs(ratio.getValue() - 3) < .001,
            "Expected editable low-mid band 2, downward compression, -24 dB / 3:1");
    return frame(e, "dynamics.png", {{"mode", control<juce::ComboBox>(e, "Routing Mode").getText()},
         {"page", "MULTIBAND"}, {"bands", count.getText().getIntValue()}, {"band", band.getSelectedId()},
         {"bandLabel", band.getText()}, {"thresholdDb", threshold.getValue()}, {"ratio", ratio.getValue()},
         {"bandMode", control<juce::ComboBox>(e, "mbBand2_mode").getText()},
         {"crossover1Hz", raw(p, "mbCrossover1")}, {"crossover2Hz", raw(p, "mbCrossover2")},
         {"attackMs", raw(p, "mbBand2_attack")}, {"releaseMs", raw(p, "mbBand2_release")}, {"enabled", true}});
}

inline int run(ChimeraProcessor& p, ChimeraEditor& e, const juce::File& directory) {
    try {
        require(directory.createDirectory().wasOk() && directory.getNumberOfChildFiles(juce::File::findFilesAndDirectories) == 0,
                "Supply an empty capture directory");
        e.setEasyMode(false, false);
        e.setViewSize({1180, 780}, 1.f);
        e.setViewPosition({0, 0});
        e.addToDesktop(juce::ComponentPeer::windowIsTemporary);
        e.setVisible(true);
        waitFor([&]{ return e.isShowing() && e.getPeer(); }, "Full Editor has no native peer");
        require(e.getWidth() == 1180 && e.getHeight() == 780 && !e.easyModeActive(), "Unexpected Full Editor layout");
        selectStudioView(e,false);
        auto heads = dual(p, e);
        auto library = cabinet(p, e);
        auto band = dynamics(p, e);
        const auto screens = object({{"dual", heads.conditions}, {"cabinet-library", library.conditions}, {"dynamics", band.conditions}});
        const auto state = object({{"source_sha", CHIMERA_SOURCE_SHA}, {"revision", spectralforge::release::revision},
              {"version", spectralforge::release::version}, {"sampleRate", p.getSampleRate()},
              {"blockSize", p.getBlockSize()}, {"uiScale", e.preferredViewScale()}, {"audio", "idle"},
              {"platform", juce::SystemStats::getOperatingSystemName()}, {"screens", screens}});
        // Publish evidence only after all three native scenes and the IR load
        // postcondition succeed. The state file is the completion marker.
        for (const auto* item : {&heads, &library, &band}) {
            const auto name = item->conditions["file"].toString();
            require(directory.getChildFile(name).replaceWithData(item->encoded.getData(), item->encoded.getSize()),
                    "Could not write " + name);
        }
        require(directory.getChildFile("capture-state.json").replaceWithText(juce::JSON::toString(state)), "Cannot write state");
        e.removeFromDesktop();
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Manual practice capture: " << error.what() << "\n";
        return 4;
    }
}
} // namespace manualPractice
