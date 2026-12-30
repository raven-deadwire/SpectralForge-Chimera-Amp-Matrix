#pragma once
#include "PluginProcessor.h"
#include "SignalOrder.h"
#include "PostStripLayout.h"
#include <functional>

// Visible instances follow the saved block order. A drag places the block
// under one undoable routing edit; hovering and paging never change the order.
namespace spectralforge::postRack {
inline constexpr int rowCount = postModuleCount - 1;
inline constexpr int visibleRows=4, lastFirst=rowCount-visibleRows;
inline constexpr int rackTop=330, rowHeight=postHardware::stripHeight, pitch=rowHeight+6;
inline constexpr int rackBottom=rackTop+(visibleRows-1)*pitch+rowHeight;
static_assert(rackBottom==740);
inline bool inWindow(int slot,int first) noexcept {return slot>=first && slot<first+visibleRows;}
inline int rowY(int slot,int first=0) noexcept {return rackTop+(slot-first)*pitch;}
inline juce::Rectangle<int> rowBounds(int slot,int first=0) noexcept {return {20,rowY(slot,first),1140,rowHeight};}
// Rack row r shows this POST module.
inline constexpr std::array<int, rowCount> rowModules{postDynamicsModule, postPreampModule, postEQModule, postModulationModule, postDelayModule, postReverbModule};
inline int rowOfModule(int module) noexcept { for (int r = 0; r < rowCount; ++r) if (rowModules[size_t(r)] == module) return r; return -1; }
// Component IDs are stable even when earlier instances are hidden.
struct Rows {
    std::array<int,postBlockCount> position{};
    // One visible case at a time. Keep local indices for swap destinations
    // in the other case, without including those panels in the viewport.
    std::array<int,postBlockCount> other{};
    int count{},otherCount{};
    bool parallel{},sideB{};
    int last() const noexcept {return juce::jmax(0,count-visibleRows);}
    bool operator==(const Rows&) const = default;
    static Rows read(const ChimeraProcessor& processor,const PostOrder& order,bool caseB=false) {
        Rows result;
        const auto chains=processor.requestedPostChains();
        result.parallel=chains.parallel;
        result.sideB=chains.parallel && caseB;
        result.position.fill(-1);result.other.fill(-1);
        for(int block:order.slots){
            if(postBlockSection(block)==postCreativeModule || !processor.postBlockShown(block))continue;
            if(chains.parallel && chains.isB(block)!=caseB)result.other[size_t(block)]=result.otherCount++;
            else result.position[size_t(block)]=result.count++;
        }
        return result;
    }
};
inline juce::String blockCaption(int block) { return moduleName(OrderRegion::post, juce::jlimit(0, postBlockCount - 1, block)).toUpperCase(); }
// A row's drag handle: grip dots, hand cursor, Escape cancels.
class Grip final : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit Grip(int moduleIndex) : module(moduleIndex) {
        setComponentID("postGrip" + juce::String(module));setWantsKeyboardFocus(true);setMouseClickGrabsKeyboardFocus(true);
        setMouseCursor(juce::MouseCursor::DraggingHandCursor);
        setTooltip("Drag to move " + blockCaption(module) + " in the POST order");
        setTitle(blockCaption(module) + " drag handle");
    }
    const int module;
    juce::Point<int> dots{14, 40};   // where the dots sit, in local coordinates
    std::function<void(const juce::MouseEvent&)> down, drag, up;
    std::function<bool()> escape;
    void mouseDown(const juce::MouseEvent& e) override { if (!e.mods.isPopupMenu() && down) down(e); }
    void mouseDrag(const juce::MouseEvent& e) override { if (drag) drag(e); }
    void mouseUp(const juce::MouseEvent& e) override { if (up) up(e); }
    bool keyPressed(const juce::KeyPress& key) override { return key == juce::KeyPress::escapeKey && escape && escape(); }
    void paint(juce::Graphics& g) override {
        g.setColour(juce::Colour(0xff9b968c).withAlpha(isMouseOverOrDragging() ? 1.f : .7f));
        for (int row = 0; row < 3; ++row) for (int column = 0; column < 2; ++column)
            g.fillEllipse(float(dots.x + column * 5), float(dots.y + row * 5), 2.5f, 2.5f);
    }
    void mouseEnter(const juce::MouseEvent&) override { repaint(); }
    void mouseExit(const juce::MouseEvent&) override { repaint(); }
};

// Positions are rack rows. Keep the four full-height units aligned with the
// grip overlay even when the native thumb is in between two positions.
class RowScroll final : public juce::ScrollBar,private juce::ScrollBar::Listener {
public:
    RowScroll():juce::ScrollBar(true) {
        setComponentID("postRackScroll");setName("POST rack rows");setTitle("Scroll the POST rack");
        setAutoHide(false);setSingleStepSize(1);setWantsKeyboardFocus(true);
        setColour(thumbColourId,juce::Colour(0xffe4bd82));setColour(backgroundColourId,juce::Colour(0xff171719));
        addListener(this);
    }
    ~RowScroll() override {removeListener(this);}
    std::function<bool(int)> moveRows;
    void sync(int count,int first) {
        row=first;
        setEnabled(count>visibleRows);
        setRangeLimits(0,juce::jmax(count,visibleRows),juce::dontSendNotification);
        setCurrentRange(row,visibleRows,juce::dontSendNotification);
    }
    void mouseWheelMove(const juce::MouseEvent&,const juce::MouseWheelDetails& wheel) override {
        if(moveRows && wheel.deltaY!=0.f)moveRows(wheel.deltaY>0?-1:1);
    }
private:
    int row{};
    void scrollBarMoved(juce::ScrollBar*,double start) override {
        const int delta=juce::roundToInt(start)-row;
        if(delta && moveRows)moveRows(delta);
        setCurrentRangeStart(row,juce::dontSendNotification);
    }
};

// The menu entries identify instances, not screen positions. When a family
// is full the user must explicitly pick a swap partner. No live unit is evicted.
class RackChoice final : public juce::Component {
public:
    RackChoice(ChimeraProcessor& owner,int blockId):processor(owner),block(blockId) {
        const auto suffix=juce::String(block);
        family.setComponentID("postType"+suffix);family.setName("Rack effect type");
        family.setTooltip("Change the effect type here. For a full bank, choose which rack to swap.");
        addAndMakeVisible(family);
        family.onChange=[this]{
            const int id=family.getSelectedId();
            if(id<=0)return;
            family.setSelectedId(block+1,juce::dontSendNotification);
            if(id==1000){
                if(processor.requestedPostChains().parallel && processor.movePostRackToChain(block,!snapshot.sideB) && refresh)refresh();
                return;
            }
            const bool swap=id>postBlockCount;
            const int target=(id-1)%postBlockCount;
            if(processor.changePostRack(block,target,swap) && refresh)refresh();
        };
        family.setBounds(0,0,182,25);
    }
    std::function<void()> refresh;
    void sync(const Rows& rows) {
        if(rows==snapshot)return;
        snapshot=rows;
        family.clear(juce::dontSendNotification);
        const auto names=postModuleNames();
        for(int section:rowModules){
            const auto name=names[section].toUpperCase().replace("POST ","");
            if(section==postBlockSection(block)){
                family.addItem(name+postSlotNumber(postBlockSlot(block)),block+1);
                continue;
            }
            const int available=processor.freePostBlock(section);
            if(available>=0)family.addItem(name,available+1);
            else {
                juce::PopupMenu swaps;
                for(int slot=0;slot<postSlotCount;++slot){
                    const int other=postBlock(section,slot);
                    const int here=rows.position[size_t(other)];
                    const bool second=here>=0?rows.sideB:!rows.sideB;
                    const auto where=rows.parallel?(second?"Case B / ":"Case A / "):"";
                    swaps.addItem(postBlockCount+other+1,juce::String("Swap with ")+where+"rack "
                                  +juce::String(1+(here>=0?here:rows.other[size_t(other)])));
                }
                family.getRootMenu()->addSubMenu(name+"   /   SWAP",swaps);
            }
        }
        if(rows.parallel){
            family.addSeparator();
            family.addItem(rows.sideB?"Move to Case A":"Move to Case B",1000);
        }
        family.setSelectedId(block+1,juce::dontSendNotification);
    }
private:
    ChimeraProcessor& processor;
    int block;
    juce::ComboBox family;
    Rows snapshot{};
};

// Own the grip targets and the right-hand rail, leaving the rack faces clickable.
class Overlay final : public juce::Component, private juce::Timer {
public:
    explicit Overlay(ChimeraProcessor& owner) : processor(owner) {
        setComponentID("postRackDrag");setInterceptsMouseClicks(false, true);
        vacancy.setComponentID("postCaseAdd");
        vacancy.onClick=[this]{if(addEffect)addEffect();};
        addChildComponent(vacancy);
        addAndMakeVisible(rail);rail.moveRows=[this](int delta){return scroll && scroll(delta);};
        for (int m = 0; m < postBlockCount; ++m) {
            auto& grip = *grips.emplace_back(std::make_unique<Grip>(m));addChildComponent(grip);
            if(postBlockSection(m)!=postCreativeModule){
                choices[size_t(m)]=std::make_unique<RackChoice>(owner,m);
                auto& choice=*choices[size_t(m)];
                choice.refresh=[this]{if(changed)changed();};
                addChildComponent(choice);
            }
            grip.down = [this, m](const juce::MouseEvent& e) { begin(m, e); };
            grip.drag = [this](const juce::MouseEvent& e) { move(e); };
            grip.up = [this](const juce::MouseEvent& e) { finish(e); };
            grip.escape = [this] { return cancel(); };
        }
    }
    void updateRail(int count,int first) {
        rail.setBounds(1142,rackTop-getY(),16,rackBottom-rackTop);rail.sync(count,first);
    }
    // The rack and its grip, in parent coordinates.
    void setBlock(int module, juce::Rectangle<int> block, juce::Rectangle<int> grip, juce::Point<int> dots = {14, 40}) {
        blocks[size_t(module)] = block;
        auto& g = *grips[size_t(module)];
        // A grip being dragged must keep mouse capture even after it scrolls out.
        const bool carried=dragging && source==module && block.isEmpty();
        g.setBounds(carried?juce::Rectangle<int>(-36,0,26,rowHeight):grip-getPosition());
        g.dots=dots;g.setVisible(carried || !block.isEmpty());
    }
    Grip& grip(int module) noexcept { return *grips[size_t(module)]; }
    bool isDragging() const noexcept { return dragging; }
    int draggedModule() const noexcept { return dragging ? source : -1; }
    // The block under the pointer, or -1 (outside every block).
    int dropModule() const noexcept { return dragging ? target : -1; }
    // The POST position the drop would take (0-based), or -1.
    int dropPosition() const { return dragging && target >= 0 ? processor.requestedOrder().post.position(target) : -1; }
    juce::String caption() const {
        if (!dragging) return {};
        if (target < 0) return blockCaption(source) + " > RELEASE TO CANCEL";
        if (target == source) return blockCaption(source) + " > KEEP POSITION";
        return blockCaption(source) + " > POSITION " + juce::String(dropPosition() + 1);
    }
    juce::String lastMessage;   // "Moved ...", "Move cancelled."
    std::function<void()> changed;   // after a drop moved the order
    std::function<bool(int)> scroll;

    std::function<void()> addEffect;
    void showCase(const Rows& rows) {
        occupied=juce::jmin(visibleRows,rows.count);
        secondCase=rows.sideB;
        vacancy.setVisible(occupied<visibleRows);
        if(occupied<visibleRows){
            vacancy.setBounds(456,rowY(occupied)-getY()+33,228,32);
            vacancy.setButtonText(secondCase?"+  ADD TO CASE B":"+  ADD TO CASE A");
        }
        for(int block=0;block<postBlockCount;++block){
            auto* choice=choices[size_t(block)].get();if(!choice)continue;
            const auto box=blocks[size_t(block)];
            choice->setVisible(!box.isEmpty());
            if(!box.isEmpty()){
                choice->setBounds(box.getX()-getX()+28,box.getY()-getY()+5,182,25);
                choice->sync(rows);
            }
        }
        repaint();
    }
    void paint(juce::Graphics& g) override {
        for(int row=occupied;row<visibleRows;++row){
            const auto box=(rowBounds(row)-getPosition()).toFloat().reduced(1.f);
            g.setColour(juce::Colour(0xff0e1011));g.fillRoundedRectangle(box,4);
            g.setColour(juce::Colour(0xff383a39));g.drawRoundedRectangle(box,4,1);
            for(float x:{box.getX()+14,box.getRight()-14})
                for(float y:{box.getY()+14,box.getBottom()-14}){
                    g.setColour(juce::Colour(0xff444341));g.fillEllipse(x-4,y-4,8,8);
                    g.setColour(juce::Colours::black);g.fillEllipse(x-3,y-3,6,6);
                }
            g.setFont(juce::FontOptions(16.f,juce::Font::bold));
            g.setColour(juce::Colour(secondCase?0xff83dacf:0xffedc184).withAlpha(.55f));
            g.drawText(juce::String(secondCase?"B  /  0":"A  /  0")+juce::String(row+1),
                       box.toNearestInt().reduced(38,0),juce::Justification::centredLeft);
        }
    }
    void paintOverChildren(juce::Graphics& g) override {
        const auto origin=getPosition();
        if (!dragging) return;
        for (int m = 0; m < postBlockCount; ++m) {
            const auto box = (blocks[size_t(m)] - origin).toFloat().reduced(1.f);
            if (box.isEmpty()) continue;
            if (m == source) { g.setColour(juce::Colours::black.withAlpha(.35f));g.fillRoundedRectangle(box, 4); }
            g.setColour(juce::Colour(0xffc4a678).withAlpha(m == target ? .95f : .35f));
            g.drawRoundedRectangle(box, 4, m == target ? 2.f : 1.f);
            if (m == target && m != source) { g.setColour(juce::Colour(0xffc4a678).withAlpha(.12f));g.fillRoundedRectangle(box, 4); }
        }
        const auto text = caption();
        juce::Font font(juce::FontOptions(10.f, juce::Font::bold));
        const float width = juce::GlyphArrangement::getStringWidth(font, text) + 20.f;
        const auto local = point - origin;
        const juce::Rectangle<float> tag(juce::jlimit(0.f, juce::jmax(0.f, getWidth() - width), float(local.x) + 14.f),
                                         juce::jlimit(0.f, float(getHeight() - 22), float(local.y) - 26.f), width, 22.f);
        g.setColour(juce::Colour(0xff0d1010).withAlpha(.94f));g.fillRoundedRectangle(tag, 4);
        g.setColour(juce::Colour(0xffc4a678));g.drawRoundedRectangle(tag, 4, 1.f);
        g.setColour(juce::Colour(0xffe1dbce));g.setFont(font);g.drawText(text, tag, juce::Justification::centred, false);
    }

private:
    ChimeraProcessor& processor;
    RowScroll rail;
    juce::TextButton vacancy;
    int occupied{visibleRows};bool secondCase{};
    std::vector<std::unique_ptr<Grip>> grips;
    std::array<juce::Rectangle<int>, postBlockCount> blocks{};
    std::array<std::unique_ptr<RackChoice>,postBlockCount> choices;
    bool pressed{}, dragging{};int source{-1}, target{-1};juce::Point<int> point;
    int edgeDirection{};
    void armScroll(int direction) {
        if(edgeDirection==direction)return;
        edgeDirection=direction;
        if(direction)startTimer(380);else stopTimer();
    }
    void timerCallback() override {
        if(!dragging || !isShowing() || !scroll || !scroll(edgeDirection)){armScroll(0);return;}
        target=blockAt(point);repaint();
    }
    void releaseGrip() {
        armScroll(0);
        if(source>=0 && blocks[size_t(source)].isEmpty())grips[size_t(source)]->setVisible(false);
        pressed=dragging=false;source=target=-1;repaint();
    }
    juce::Point<int> inParent(const juce::MouseEvent& e) const { return e.getEventRelativeTo(const_cast<Overlay*>(this)).getPosition() + getPosition(); }
    int blockAt(juce::Point<int> p) const noexcept { for (int m = 0; m < postBlockCount; ++m) if (blocks[size_t(m)].contains(p)) return m; return -1; }
    void begin(int module, const juce::MouseEvent&) { pressed = true;dragging = false;source = module;target = module; }
    void move(const juce::MouseEvent& e) {
        if (!pressed) return;   // released, or cancelled with Escape
        if (!dragging && e.getDistanceFromDragStart() < 6) return;
        dragging = true;point = inParent(e);target = blockAt(point);repaint();
        const bool inRack=point.x>=20 && point.x<1160 && point.y>=rackTop && point.y<rackBottom;
        armScroll(!inRack?0:point.y<rackTop+20?-1:point.y>=rackBottom-20?1:0);
    }
    void finish(const juce::MouseEvent& e) {
        const bool wasDragging = dragging && pressed;
        if (wasDragging) { point = inParent(e);target = blockAt(point); }
        const int from = source, to = target;
        releaseGrip();
        if (!wasDragging) return;   // a click: nothing moves
        if (to < 0 || to == from) { lastMessage = "Move cancelled.";return; }
        const int position = processor.requestedOrder().post.position(to);
        const bool parallel=processor.requestedPostChains().parallel;
        if (parallel?processor.movePostRackWithinChain(from,to):processor.placeModule(OrderRegion::post, from, position)) {
            lastMessage = "Moved " + blockCaption(from) + " to POST position " + juce::String(position + 1) + ".";
            if (changed) changed();
        }
    }
    bool cancel() {
        if (!pressed) return false;
        const bool was = dragging;releaseGrip();
        if (was) lastMessage = "Move cancelled.";
        repaint();return true;
    }
};
inline void layout(Overlay& overlay,const Rows& rows,int first) {
    overlay.setBounds(20,298,1158,443);
    overlay.updateRail(rows.count,first);
    for(int block=0;block<postBlockCount;++block){
        const int position=rows.position[size_t(block)];
        const auto box=rowBounds(position,first);
        overlay.setBlock(block,inWindow(position,first)?box:juce::Rectangle<int>(),box.withWidth(26),{12,68});
    }
}
} // namespace spectralforge::postRack
