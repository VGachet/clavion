// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginEditor.h"

#include "clavion/io/MidiFile.h"
#include "clavion/model/Scale.h"
#include "platform/NativeKeys.h"
#include "ui/EventLane.h"
#include "ui/Keyboard.h"
#include "ui/NoteGrid.h"
#include "ui/Panels.h"
#include "ui/Ruler.h"
#include "ui/Toolbar.h"

namespace {

constexpr int kToolbarH = 44;
constexpr int kStatusH = 34;
constexpr int kKeyboardW = 76;
constexpr int kRulerH = 22;
constexpr int kScrollW = 8;
constexpr int kHScrollStrip = 19; // horizontal scrollbar row: 5 px, bar, 6 px
constexpr int kSplitterH = 8;

constexpr int kMenuSnapBase = 2000;
constexpr int kMenuAbout = 3000;
constexpr int kMenuDemo = 3001;
constexpr int kMenuClear = 3002;
constexpr int kMenuSelectOverlap = 3003;
constexpr int kMenuSelectStacked = 3004;
constexpr int kMenuSelectMuted = 3005;
constexpr int kMenuScaleSnapSel = 3006;
constexpr int kMenuLength = 3100; // + bars

#if JUCE_MAC
constexpr bool kMac = true;
#else
constexpr bool kMac = false;
#endif

int actionId(clv::Action a) { return static_cast<int>(a) + 1; }

} // namespace

// ===========================================================================
ClavionEditor::ClavionEditor(ClavionProcessor& p)
    : AudioProcessorEditor(p), proc(p)
{
    clv::native::acquire();
    setLookAndFeel(&lnf_);

    brush.length = clv::kPPQ / 4;
    brush.velocity = 0.8f;

    toolbar_ = std::make_unique<ui::Toolbar>(*this);
    keyboard_ = std::make_unique<ui::Keyboard>(*this);
    ruler_ = std::make_unique<ui::Ruler>(*this);
    grid_ = std::make_unique<ui::NoteGrid>(*this);
    lane_ = std::make_unique<ui::EventLane>(*this);
    for (juce::Component* c : { static_cast<juce::Component*>(toolbar_.get()), static_cast<juce::Component*>(keyboard_.get()),
                                static_cast<juce::Component*>(ruler_.get()), static_cast<juce::Component*>(grid_.get()),
                                static_cast<juce::Component*>(lane_.get()) })
        addAndMakeVisible(c);

    for (int i = 0; i < static_cast<int>(clv::NoteProperty::Count); ++i)
        laneBox_.addItem(clv::propertyName(static_cast<clv::NoteProperty>(i)), i + 1);
    laneBox_.setSelectedId(1, juce::dontSendNotification);
    laneBox_.setWantsKeyboardFocus(false);
    laneBox_.getProperties().set(theme::prop::compact, true);
    laneBox_.onChange = [this] {
        laneProperty = static_cast<clv::NoteProperty>(laneBox_.getSelectedId() - 1);
        lane_->repaint();
    };
    addAndMakeVisible(laneBox_);

    for (auto* s : { &hScroll_, &vScroll_ })
    {
        s->addListener(this);
        s->setAutoHide(false);
        addAndMakeVisible(s);
    }

    proc.addChangeListener(this);
    setWantsKeyboardFocus(true);
    setResizable(true, true);
    setResizeLimits(900, 520, 3000, 2000);
    setSize(1280, 780);
    startTimerHz(30);

    const auto dir = juce::SystemStats::getEnvironmentVariable("CLAVION_SCREENSHOT_DIR", {});
    if (dir.isNotEmpty() && juce::JUCEApplicationBase::isStandaloneApp())
        ui::startScreenshots(*this, juce::File(dir));
}

ClavionEditor::~ClavionEditor()
{
    stopTimer();
    panel_.reset();
    if (proc.inGesture())
        proc.cancelGesture();
    proc.auditionAllOff();
    proc.removeChangeListener(this);
    setLookAndFeel(nullptr);
    clv::native::release();
}

// ===========================================================================
// Shared state helpers
// ===========================================================================
clv::KeyboardLayout ClavionEditor::layout() const noexcept
{
    const auto chosen = proc.doc().keyboardLayout;
    return chosen == clv::KeyboardLayout::Auto ? clv::native::detectLayout() : chosen;
}

clv::Tick ClavionEditor::lineGrid() const noexcept
{
    const auto& d = proc.doc();
    const auto beat = clv::kPPQ * 4 / std::max<int>(1, d.tsDenominator);
    const clv::Tick candidates[] = { clv::kPPQ / 16, clv::kPPQ / 8, clv::kPPQ / 4, clv::kPPQ / 2, beat,
                                     clv::ticksPerBar(d.tsNumerator, d.tsDenominator),
                                     clv::ticksPerBar(d.tsNumerator, d.tsDenominator) * 4 };
    for (auto c : candidates)
        if (static_cast<double>(c) * view.pxPerTick >= 14.0)
            return c;
    return candidates[6];
}

clv::SnapContext ClavionEditor::snapContext() const
{
    clv::SnapContext c;
    const auto& d = proc.doc();
    c.globalMode = d.globalSnap;
    c.lineGrid = lineGrid();
    c.tsNumerator = d.tsNumerator;
    c.tsDenominator = d.tsDenominator;
    c.pattern = &d.pattern;
    for (const auto& m : d.markers)
        c.markers.push_back(m.time);
    return c;
}

clv::Tick ClavionEditor::snapGridTicks() const noexcept
{
    const auto g = clv::effectiveGrid(clv::SnapMode::Main, snapContext());
    return g > 0 ? g : clv::kPPQ / 4;
}

clv::Tick ClavionEditor::snapNearest(clv::Tick t, bool bypass) const
{
    return bypass ? t : clv::snapNearest(t, clv::SnapMode::Main, snapContext());
}

clv::Tick ClavionEditor::snapFloor(clv::Tick t, bool bypass) const
{
    return bypass ? t : clv::snapFloor(t, clv::SnapMode::Main, snapContext());
}

int ClavionEditor::snapKey(int key) const
{
    const auto& s = proc.doc().scale;
    key = std::clamp(key, 0, clv::kMaxKey);
    return s.snapNotes ? std::clamp(clv::snapToScale(key, s.root, s.type), 0, clv::kMaxKey) : key;
}

double ClavionEditor::playheadTick() const noexcept
{
    if (! proc.stats.playing.load(std::memory_order_relaxed))
        return -1.0;
    const auto len = static_cast<double>(proc.doc().pattern.length());
    const double t = proc.stats.ppq.load(std::memory_order_relaxed) * clv::kPPQ;
    return len > 0.0 ? std::fmod(std::max(0.0, t), len) : -1.0;
}

clv::Ids ClavionEditor::targets() const
{
    return clv::targetIds(proc.doc().pattern, proc.selection());
}

// ===========================================================================
// Layout and painting
// ===========================================================================
void ClavionEditor::resized()
{
    auto r = getLocalBounds();
    toolbar_->setBounds(r.removeFromTop(kToolbarH));
    statusArea_ = r.removeFromBottom(kStatusH);

    auto scrollRow = r.removeFromBottom(kHScrollStrip);
    auto left = r.removeFromLeft(kKeyboardW);
    auto rightColumn = r.removeFromRight(kScrollW);
    hScroll_.setBounds(scrollRow.withX(kKeyboardW).withWidth(r.getWidth()).withTrimmedTop(5).withHeight(kScrollW));

    if (showEventEditor)
    {
        const int laneH = std::clamp(laneHeight_, 60, std::max(60, r.getHeight() - 160));
        lane_->setBounds(r.removeFromBottom(laneH));
        lane_->setVisible(true);
        laneArea_ = left.removeFromBottom(laneH);
        laneBox_.setBounds(laneArea_.getX() + 4, laneArea_.getY() + 8, kKeyboardW - 7, 24);
        laneBox_.setVisible(true);
        splitter_ = r.removeFromBottom(kSplitterH).withX(0).withWidth(getWidth());
        left.removeFromBottom(kSplitterH);
        rightColumn.removeFromBottom(laneH + kSplitterH);
    }
    else
    {
        lane_->setVisible(false);
        laneBox_.setVisible(false);
        splitter_ = {};
        laneArea_ = {};
    }

    ruler_->setBounds(r.removeFromTop(kRulerH));
    left.removeFromTop(kRulerH);
    rightColumn.removeFromTop(kRulerH);
    grid_->setBounds(r);
    keyboard_->setBounds(left);
    vScroll_.setBounds(rightColumn);

    if (panel_ != nullptr)
    {
        const auto area = grid_->getBounds();
        if (! area.contains(panel_->getBounds().getTopLeft()))
            panel_->setTopLeftPosition(area.getRight() - panel_->getWidth() - 16, area.getY() + 12);
    }
    viewChanged();
}

void ClavionEditor::paint(juce::Graphics& g)
{
    g.fillAll(theme::window);

    // corner above the keyboard: time signature
    auto corner = juce::Rectangle<int>(0, kToolbarH, kKeyboardW, kRulerH);
    g.setColour(theme::panel);
    g.fillRect(corner);
    g.setColour(theme::line);
    g.fillRect(corner.removeFromBottom(1));
    g.fillRect(corner.removeFromRight(1));
    g.setColour(theme::muted);
    g.setFont(theme::ui(10.0f, theme::Weight::SemiBold));
    g.drawText(juce::String(proc.doc().tsNumerator) + "/" + juce::String(proc.doc().tsDenominator),
               juce::Rectangle<int>(8, kToolbarH + 6, kKeyboardW - 8, 12), juce::Justification::centredLeft);

    if (! splitter_.isEmpty())
    {
        auto d = splitter_.toFloat();
        g.setGradientFill(juce::ColourGradient::vertical(juce::Colours::black, d.getY(), juce::Colour(0xff111214), d.getBottom()));
        g.fillRect(d);
        g.setColour(theme::lineStrong);
        g.fillRect(d.removeFromTop(1.0f));
        g.setColour(theme::line);
        g.fillRect(d.removeFromBottom(1.0f));
    }
    if (! laneArea_.isEmpty())
    {
        g.setColour(theme::panel);
        g.fillRect(laneArea_);
        g.setColour(theme::line);
        g.fillRect(laneArea_.withLeft(laneArea_.getRight() - 1));
    }

    // status bar
    auto bar = statusArea_.toFloat();
    g.setColour(theme::panel);
    g.fillRect(bar);
    g.setColour(theme::line);
    g.fillRect(bar.removeFromTop(1.0f));
    bar.reduce(12.0f, 0.0f);

    const auto tagFont = theme::ui(11.0f, theme::Weight::Bold, 0.06f);
    const auto toolText = juce::String(ui::toolName(tool)).toUpperCase();
    const float tagH = 19.0f;
    const float tagW = theme::textWidth(tagFont, toolText) + 16.0f + theme::slant(tagH);
    const auto tag = juce::Rectangle<float>(bar.getX(), bar.getCentreY() - tagH * 0.5f, tagW, tagH);
    g.setGradientFill(theme::chromeActive(tag));
    g.fillPath(theme::skewedRect(tag));
    g.setColour(theme::onChrome);
    g.setFont(tagFont);
    g.drawText(toolText, tag, juce::Justification::centred, false);
    bar.removeFromLeft(tagW + 10.0f);

    const auto credits = juce::String("Clavion ") + CLAVION_VERSION + juce::String::fromUTF8(" \xc2\xb7 \xc2\xa9 2026 ") + CLAVION_AUTHOR
                       + juce::String::fromUTF8(" \xc2\xb7 GPL-3.0-or-later \xc2\xb7 ")
                       + juce::String(CLAVION_REPO_URL).fromFirstOccurrenceOf("://", false, false)
                       + juce::String::fromUTF8(" \xc2\xb7 not affiliated with Image-Line");
    const auto creditFont = theme::ui(10.0f, theme::Weight::Medium, 0.03f);
    const float creditW = std::min(bar.getWidth() * 0.6f, theme::textWidth(creditFont, credits) + 4.0f);
    g.setColour(theme::faint);
    g.setFont(creditFont);
    g.drawText(credits, bar.removeFromRight(creditW), juce::Justification::centredRight, true);
    g.setColour(theme::secondary);
    g.setFont(theme::ui(11.0f, theme::Weight::Medium));
    g.drawText(status, bar.withTrimmedRight(10.0f), juce::Justification::centredLeft, true);
}

void ClavionEditor::paintOverChildren(juce::Graphics& g)
{
    // Live takes no MIDI from Audio Units plug-ins: only the VST3 can feed
    // another track. Say so where it cannot be missed.
    if (proc.wrapperType == juce::AudioProcessor::wrapperType_AudioUnit && juce::PluginHostType().isAbletonLive())
    {
        const auto r = grid_->getBounds().removeFromTop(30).reduced(12, 4).toFloat();
        g.setColour(theme::window.withAlpha(0.92f));
        g.fillRect(r);
        g.setColour(theme::selected);
        g.drawRect(r, 1.0f);
        g.setFont(theme::ui(11.0f, theme::Weight::SemiBold, 0.03f));
        g.drawText("Audio Units version: Live does not route MIDI out of AU plug-ins. Load Clavion from Plug-Ins > VST3 instead.",
                   r.reduced(10.0f, 0.0f), juce::Justification::centredLeft, true);
    }

    if (proc.doc().pattern.empty() && panel_ == nullptr)
    {
        auto r = grid_->getBounds().withSizeKeepingCentre(420, 60);
        g.setColour(theme::secondary.withAlpha(0.7f));
        g.setFont(theme::ui(14.0f, theme::Weight::Medium));
        g.drawFittedText("Click to draw notes (P). Right click deletes.\nMenu Clavion > Help for routing to another Live track.",
                         r, juce::Justification::centred, 2);
    }
}

juce::MouseCursor ClavionEditor::getMouseCursor()
{
    return juce::MouseCursor::NormalCursor;
}

void ClavionEditor::mouseMove(const juce::MouseEvent& e)
{
    setMouseCursor(splitter_.contains(e.getPosition()) ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::NormalCursor);
}

void ClavionEditor::mouseDown(const juce::MouseEvent& e)
{
    draggingSplitter_ = splitter_.contains(e.getPosition());
}

void ClavionEditor::mouseDrag(const juce::MouseEvent& e)
{
    if (! draggingSplitter_)
        return;
    laneHeight_ = statusArea_.getY() - kHScrollStrip - e.getPosition().y - kSplitterH / 2;
    resized();
}

void ClavionEditor::mouseUp(const juce::MouseEvent&)
{
    draggingSplitter_ = false;
}

void ClavionEditor::viewChanged()
{
    view.clamp(static_cast<float>(grid_->getHeight()));
    updateScrollBars();
    grid_->repaint();
    ruler_->repaint();
    keyboard_->repaint();
    lane_->repaint();
}

void ClavionEditor::useAsBrush(const clv::Note& n)
{
    brush = n;
    brush.id = clv::kInvalidNoteId;
    brush.muted = false;
    brush.group = 0;
    currentColor = n.color;
    slideToggle = n.slide;
    portaToggle = n.porta && ! n.slide;
    toolbar_->refresh();
}

void ClavionEditor::documentChanged()
{
    toolbar_->refresh();
    grid_->repaint();
    ruler_->repaint();
    keyboard_->repaint();
    lane_->repaint();
    updateScrollBars();
    repaint(statusArea_);
}

void ClavionEditor::updateScrollBars()
{
    const double total = std::max<double>(static_cast<double>(proc.doc().pattern.length()) * 2.0,
                                          view.scrollTick + grid_->getWidth() / view.pxPerTick) + clv::kPPQ * 4;
    hScroll_.setRangeLimits(0.0, total, juce::dontSendNotification);
    hScroll_.setCurrentRange(view.scrollTick, grid_->getWidth() / view.pxPerTick, juce::dontSendNotification);
    const double keys = clv::kMaxKey + 1.0;
    vScroll_.setRangeLimits(0.0, keys, juce::dontSendNotification);
    vScroll_.setCurrentRange(keys - 1.0 - static_cast<double>(view.topKey), static_cast<double>(grid_->getHeight()) / static_cast<double>(view.keyHeight), juce::dontSendNotification);
}

void ClavionEditor::scrollBarMoved(juce::ScrollBar* bar, double start)
{
    if (bar == &hScroll_)
        view.scrollTick = start;
    else
        view.topKey = static_cast<float>(clv::kMaxKey + 1.0 - 1.0 - start);
    viewChanged();
}

void ClavionEditor::setStatus(const juce::String& s)
{
    if (s == status)
        return;
    status = s;
    repaint(statusArea_);
}

void ClavionEditor::setTool(ui::Tool t)
{
    tool = t;
    toolbar_->repaint();
    setStatus(juce::String(ui::toolName(t)) + " tool");
}

void ClavionEditor::select(clv::Ids ids, bool add)
{
    auto& s = proc.selection();
    if (! add)
        s.clear();
    for (auto id : ids)
        s.add(id);
    documentChanged();
}

void ClavionEditor::audition(int key, float velocity, int ms)
{
    if (auditionKey_ >= 0)
        proc.auditionNoteOff(auditionKey_);
    auditionKey_ = key;
    auditionUntil_ = juce::Time::getMillisecondCounter() + static_cast<juce::uint32>(ms);
    proc.auditionNoteOn(key, velocity);
}

void ClavionEditor::cycleLaneProperty(int delta)
{
    const int n = static_cast<int>(clv::NoteProperty::Count);
    setLaneProperty(static_cast<clv::NoteProperty>((static_cast<int>(laneProperty) + delta + n) % n));
    setStatus(juce::String("Event lane: ") + clv::propertyName(laneProperty));
}

void ClavionEditor::setLaneProperty(clv::NoteProperty p)
{
    laneProperty = p;
    laneBox_.setSelectedId(static_cast<int>(p) + 1, juce::dontSendNotification);
    lane_->repaint();
}

// ===========================================================================
// Timer, document changes
// ===========================================================================
void ClavionEditor::changeListenerCallback(juce::ChangeBroadcaster*)
{
    documentChanged();
}

void ClavionEditor::timerCallback()
{
    const double ph = playheadTick();
    if (std::abs(ph - lastPlayhead_) > 0.5)
    {
        lastPlayhead_ = ph;
        grid_->repaint();
        ruler_->repaint();
    }
    if (auditionKey_ >= 0 && juce::Time::getMillisecondCounter() > auditionUntil_)
    {
        proc.auditionNoteOff(auditionKey_);
        auditionKey_ = -1;
    }
}

// ===========================================================================
// Keyboard
// ===========================================================================
clv::KeyEvent ClavionEditor::makeKeyEvent(const juce::KeyPress& k) const
{
    clv::KeyEvent e;
    const auto lay = layout();
    const auto m = k.getModifiers();
    e.mods.primary = m.isCommandDown();
    e.mods.alt = m.isAltDown();
    e.mods.shift = m.isShiftDown();
    e.mods.rightShift = clv::native::isRightShiftDown();

    e.code = clv::native::lastKeyDown();
    if (e.code == clv::PhysicalKey::Unknown)
    {
        // No native info: derive the position from the character.
        const auto kc = k.getKeyCode();
        using K = clv::PhysicalKey;
        if (kc == juce::KeyPress::deleteKey) e.code = K::Delete;
        else if (kc == juce::KeyPress::backspaceKey) e.code = K::Backspace;
        else if (kc == juce::KeyPress::escapeKey) e.code = K::Escape;
        else if (kc == juce::KeyPress::returnKey) e.code = K::Enter;
        else if (kc == juce::KeyPress::tabKey) e.code = K::Tab;
        else if (kc == juce::KeyPress::spaceKey) e.code = K::Space;
        else if (kc == juce::KeyPress::leftKey) e.code = K::ArrowLeft;
        else if (kc == juce::KeyPress::rightKey) e.code = K::ArrowRight;
        else if (kc == juce::KeyPress::upKey) e.code = K::ArrowUp;
        else if (kc == juce::KeyPress::downKey) e.code = K::ArrowDown;
        else if (kc == juce::KeyPress::pageUpKey) e.code = K::PageUp;
        else if (kc == juce::KeyPress::pageDownKey) e.code = K::PageDown;
        else if (kc == juce::KeyPress::homeKey) e.code = K::Home;
        else if (kc == juce::KeyPress::endKey) e.code = K::End;
        else if (kc == juce::KeyPress::insertKey) e.code = K::Insert;
        else
            e.code = clv::keyForChar(lay, static_cast<char32_t>(juce::CharacterFunctions::toLowerCase(static_cast<juce::juce_wchar>(kc))));
    }

    e.character = clv::layoutChar(lay, e.code);
    if (e.character == 0)
        e.character = static_cast<char32_t>(juce::CharacterFunctions::toLowerCase(k.getTextCharacter()));
    return e;
}

bool ClavionEditor::keyPressed(const juce::KeyPress& k)
{
    const auto e = makeKeyEvent(k);
    if (clv::Keymap::isHostReserved(e, kMac))
        return false; // Cmd+Q / W / S... belong to Live

    if (e.code == clv::PhysicalKey::Escape)
    {
        if (panel_ != nullptr)
            closePanel(false);
        else if (! grid_->cancelGesture())
            select({});
        return true;
    }

    // Typing keyboard to piano (KBD-5): unmodified keys play notes.
    if (typingPiano && ! e.mods.primary && ! e.mods.alt && ! e.mods.shift)
    {
        if (const auto note = clv::typingPianoNote(e.code, pianoOctave))
        {
            if (pianoDown_.insert(e.code).second)
            {
                const int key = proc.doc().scale.snapInput ? snapKey(*note) : *note;
                pianoNotes_[e.code] = key;
                proc.auditionNoteOn(key, brush.velocity);
                setStatus("Typing piano: " + juce::String(clv::keyName(key)));
            }
            return true;
        }
    }

    const auto action = keymap_.resolve(e, kMac, typingPiano);
    if (action == clv::Action::None)
        return false; // let the host have it (space = play in Live)

    runAction(action);
    return true;
}

bool ClavionEditor::keyStateChanged(bool)
{
    for (auto it = pianoDown_.begin(); it != pianoDown_.end();)
    {
        if (! clv::native::isKeyDown(*it))
        {
            proc.auditionNoteOff(pianoNotes_[*it]);
            pianoNotes_.erase(*it);
            it = pianoDown_.erase(it);
        }
        else
            ++it;
    }
    return false;
}

// ===========================================================================
// Actions
// ===========================================================================
void ClavionEditor::copySelection(bool cut)
{
    auto& clip = ClavionProcessor::clipboard();
    clip.clear();
    for (auto id : proc.selection().ids())
        if (const auto* n = proc.doc().pattern.find(id))
            clip.push_back(*n);
    if (cut)
    {
        const auto ids = proc.selection().ids();
        proc.edit("Cut", [&](clv::Pattern& p) { clv::deleteNotes(p, ids); });
    }
    setStatus(juce::String(static_cast<int>(clip.size())) + " notes copied");
}

void ClavionEditor::paste()
{
    const auto clip = ClavionProcessor::clipboard();
    if (clip.empty())
        return;
    clv::Ids added;
    proc.edit("Paste", [&](clv::Pattern& p) {
        for (auto n : clip)
        {
            n.id = clv::kInvalidNoteId;
            added.push_back(p.add(n));
        }
    });
    select(added);
}

void ClavionEditor::runAction(clv::Action a)
{
    using A = clv::Action;
    const auto grid = snapGridTicks();
    auto& sel = proc.selection();
    const auto tgt = targets();
    const auto rangeStart = ruler_->selStart;
    const auto rangeEnd = ruler_->selEnd;
    const bool hasRange = rangeStart >= 0 && rangeEnd > rangeStart;

    switch (a)
    {
        case A::ToolDraw: setTool(ui::Tool::Draw); break;
        case A::ToolPaint: setTool(ui::Tool::Paint); break;
        case A::ToolPaintDrum: setTool(ui::Tool::PaintDrum); break;
        case A::ToolDelete: setTool(ui::Tool::Delete); break;
        case A::ToolMute: setTool(ui::Tool::Mute); break;
        case A::ToolSlice: setTool(ui::Tool::Slice); break;
        case A::ToolSelect: setTool(ui::Tool::Select); break;
        case A::ToolZoom: setTool(ui::Tool::Zoom); break;
        case A::ToolPlayback: setTool(ui::Tool::Playback); break;
        case A::ToolInterpolate: setTool(ui::Tool::Interpolate); break;

        case A::TogglePorta: portaToggle = ! portaToggle; slideToggle = slideToggle && ! portaToggle; break;
        case A::ToggleSlide: slideToggle = ! slideToggle; portaToggle = portaToggle && ! slideToggle; break;
        case A::NextLaneProperty: cycleLaneProperty(1); break;
        case A::PrevLaneProperty: cycleLaneProperty(-1); break;
        case A::ToggleKeyboardView: keyLabels = ! keyLabels; break;
        case A::ToggleGlobalSnap:
        {
            static clv::SnapMode previous = clv::SnapMode::Step1;
            proc.changeSettings([](clv::PluginState& s) {
                if (s.globalSnap == clv::SnapMode::None)
                    s.globalSnap = previous;
                else
                {
                    previous = s.globalSnap;
                    s.globalSnap = clv::SnapMode::None;
                }
            });
            break;
        }
        case A::ToggleEventEditor: showEventEditor = ! showEventEditor; resized(); break;
        case A::ToggleTypingPiano:
            typingPiano = ! typingPiano;
            if (! typingPiano)
            {
                for (const auto& [k, note] : pianoNotes_)
                    proc.auditionNoteOff(note);
                pianoNotes_.clear();
                pianoDown_.clear();
            }
            setStatus(typingPiano ? "Typing piano on: letters play notes, Shift+letter = shortcut" : "Typing piano off");
            break;
        case A::ToggleGhosts: setStatus("Ghost notes come in v2"); break;
        case A::ToggleGridHighlights:
            proc.changeSettings([](clv::PluginState& s) { s.scale.shading = static_cast<std::uint8_t>((s.scale.shading + 1) % 3); });
            break;
        case A::ToggleResizeFromLeft:
            resizeFromLeft = ! resizeFromLeft;
            setStatus(resizeFromLeft ? "Resize from left: on" : "Resize from left: off");
            break;

        case A::Undo:
            if (! proc.undo()) setStatus("Nothing to undo");
            break;
        case A::Redo:
            if (! proc.redo()) setStatus("Nothing to redo");
            break;
        case A::Cut: copySelection(true); break;
        case A::Copy: copySelection(false); break;
        case A::Paste: paste(); break;
        case A::Delete:
            // E-3: without a selection, Delete clears every note (FL behaviour).
            proc.edit("Delete", [&](clv::Pattern& p) { clv::deleteNotes(p, tgt); });
            break;
        case A::Duplicate:
        {
            clv::Ids copies;
            const auto interval = clv::duplicateInterval(proc.doc().pattern, tgt, grid);
            proc.edit("Duplicate", [&](clv::Pattern& p) { copies = clv::duplicate(p, tgt, interval); });
            select(copies);
            break;
        }
        case A::SelectAll: select(clv::selectAll(proc.doc().pattern)); break;
        case A::Deselect: select({}); break;
        case A::ShiftLeft: proc.edit("Shift left", [&](clv::Pattern& p) { clv::shiftTime(p, tgt, -grid); }); break;
        case A::ShiftRight: proc.edit("Shift right", [&](clv::Pattern& p) { clv::shiftTime(p, tgt, grid); }); break;
        case A::RotateLeft:
            proc.edit("Rotate left", [&](clv::Pattern& p) { clv::rotate(p, tgt, -grid, 0, p.length()); });
            break;
        case A::RotateRight:
            proc.edit("Rotate right", [&](clv::Pattern& p) { clv::rotate(p, tgt, grid, 0, p.length()); });
            break;
        case A::TransposeUp: proc.edit("Transpose", [&](clv::Pattern& p) { clv::transpose(p, tgt, 1); }); break;
        case A::TransposeDown: proc.edit("Transpose", [&](clv::Pattern& p) { clv::transpose(p, tgt, -1); }); break;
        case A::OctaveUp: proc.edit("Octave up", [&](clv::Pattern& p) { clv::transpose(p, tgt, 12); }); break;
        case A::OctaveDown: proc.edit("Octave down", [&](clv::Pattern& p) { clv::transpose(p, tgt, -12); }); break;
        case A::DiscardLengths:
            proc.edit("Discard lengths", [&](clv::Pattern& p) { clv::discardLengths(p, tgt, clv::kPPQ / 16); });
            break;
        case A::ChangeColor:
            proc.edit("Change colour", [&](clv::Pattern& p) { clv::setColor(p, tgt, currentColor); });
            break;
        case A::Mute: proc.edit("Mute", [&](clv::Pattern& p) { clv::setMuted(p, tgt, true); }); break;
        case A::Unmute: proc.edit("Unmute", [&](clv::Pattern& p) { clv::setMuted(p, tgt, false); }); break;
        case A::InsertSpace:
        case A::SliceInsertSpace:
        case A::DeleteSpace:
            if (! hasRange)
            {
                setStatus("Make a time selection first (Ctrl/Cmd+drag on the ruler)");
                break;
            }
            proc.edit(actionName(a), [&](clv::Pattern& p) {
                if (a == A::InsertSpace) clv::insertSpace(p, rangeStart, rangeEnd - rangeStart);
                else if (a == A::SliceInsertSpace) clv::sliceAndInsertSpace(p, rangeStart, rangeEnd - rangeStart);
                else clv::deleteSpace(p, rangeStart, rangeEnd - rangeStart);
            });
            break;

        case A::SelectOneRandom:
        case A::SelectMoreRandom:
        {
            static std::uint32_t seed = 1;
            clv::Selection base;
            if (a == A::SelectMoreRandom)
                base = sel;
            select(clv::selectOneMoreAtRandom(proc.doc().pattern, base, seed++));
            break;
        }
        case A::SelectByColor: select(clv::selectByColor(proc.doc().pattern, currentColor)); break;
        case A::SelectOdd: select(clv::selectOdd(proc.doc().pattern, grid)); break;
        case A::InvertSelection: select(clv::selectInvert(proc.doc().pattern, sel)); break;
        case A::SelectTimeAroundSelection:
        case A::SelectPrevTime:
        case A::SelectNextTime:
        {
            clv::Tick t0 = rangeStart, t1 = rangeEnd;
            if (a == A::SelectTimeAroundSelection || ! hasRange)
            {
                t0 = std::numeric_limits<clv::Tick>::max();
                t1 = 0;
                for (auto id : sel.ids())
                    if (const auto* n = proc.doc().pattern.find(id))
                    {
                        t0 = std::min(t0, n->start);
                        t1 = std::max(t1, n->end());
                    }
                if (t1 <= 0)
                {
                    t0 = 0;
                    t1 = grid;
                }
                t0 = clv::snapFloor(t0, clv::SnapMode::Main, snapContext());
            }
            const auto len = t1 - t0;
            if (a == A::SelectPrevTime) { t0 = std::max<clv::Tick>(0, t0 - len); t1 = t0 + len; }
            if (a == A::SelectNextTime) { t0 += len; t1 += len; }
            ruler_->selStart = t0;
            ruler_->selEnd = t1;
            select(clv::selectTimeRange(proc.doc().pattern, t0, t1));
            break;
        }

        case A::Group: proc.edit("Group", [&](clv::Pattern& p) { clv::groupNotes(p, tgt); }); break;
        case A::Ungroup: proc.edit("Ungroup", [&](clv::Pattern& p) { clv::ungroupNotes(p, tgt); }); break;

        case A::QuickQuantize:
            proc.edit("Quick quantize", [&](clv::Pattern& p) { clv::quickQuantize(p, tgt, grid, false); });
            break;
        case A::QuickQuantizeStarts:
            proc.edit("Quick quantize start times", [&](clv::Pattern& p) { clv::quickQuantize(p, tgt, grid, true); });
            break;
        case A::QuickChop:
        {
            clv::Ids pieces;
            proc.edit("Quick chop", [&](clv::Pattern& p) { pieces = clv::quickChop(p, tgt, grid); });
            break;
        }
        case A::Glue: proc.edit("Glue", [&](clv::Pattern& p) { clv::glue(p, tgt); }); break;
        case A::Quantize:
        case A::Chop:
        case A::Arpeggiate:
        case A::Strum:
        case A::Flip:
            openToolPanel(a);
            break;

        case A::ZoomIn: view.zoomAt(1.25, static_cast<float>(grid_->getWidth()) * 0.5f); viewChanged(); break;
        case A::ZoomOut: view.zoomAt(0.8, static_cast<float>(grid_->getWidth()) * 0.5f); viewChanged(); break;
        case A::QuickZoom1:
        case A::QuickZoom2:
        case A::QuickZoom3:
        {
            const int bars = a == A::QuickZoom1 ? 1 : (a == A::QuickZoom2 ? 4 : 16);
            view.pxPerTick = grid_->getWidth() / static_cast<double>(clv::ticksPerBar(proc.doc().tsNumerator, proc.doc().tsDenominator) * bars);
            viewChanged();
            break;
        }
        case A::ZoomOutFar:
        case A::ZoomFit: zoomFit(); break;
        case A::ZoomSelection:
        {
            if (sel.empty()) { zoomFit(); break; }
            clv::Tick t0 = std::numeric_limits<clv::Tick>::max(), t1 = 0;
            int k0 = clv::kMaxKey, k1 = 0;
            for (auto id : sel.ids())
                if (const auto* n = proc.doc().pattern.find(id))
                {
                    t0 = std::min(t0, n->start);
                    t1 = std::max(t1, n->end());
                    k0 = std::min<int>(k0, n->key);
                    k1 = std::max<int>(k1, n->key);
                }
            zoomToRange(t0, t1, k0 - 2, k1 + 2);
            break;
        }
        case A::CenterPlayhead:
        {
            const double ph = std::max(0.0, playheadTick());
            view.scrollTick = std::max(0.0, ph - grid_->getWidth() * 0.5 / view.pxPerTick);
            viewChanged();
            break;
        }

        case A::ImportMidi: importMidi(); break;
        case A::ExportMidi: exportMidi(); break;
        case A::AddMarker:
        case A::AddAutoMarker:
        {
            const double ph = playheadTick();
            const auto t = snapNearest(static_cast<clv::Tick>(ph >= 0.0 ? ph : view.scrollTick + grid_->getWidth() * 0.5 / view.pxPerTick), false);
            proc.changeSettings([&](clv::PluginState& s) {
                s.markers.push_back({ t, (a == A::AddAutoMarker ? "Auto " : "Marker ") + std::to_string(s.markers.size() + 1),
                                     clv::MarkerType::Normal });
            });
            break;
        }
        case A::ReservedV2: setStatus("This shortcut is reserved for a v2 feature"); break;
        case A::Escape: select({}); break;
        case A::None:
        case A::Count: break;
    }
    documentChanged();
}

void ClavionEditor::zoomToRange(clv::Tick t0, clv::Tick t1, int keyLo, int keyHi)
{
    if (t1 <= t0)
        t1 = t0 + clv::kPPQ;
    view.pxPerTick = grid_->getWidth() / static_cast<double>(t1 - t0);
    view.scrollTick = static_cast<double>(t0);
    const int keys = std::max(6, keyHi - keyLo + 1);
    view.keyHeight = static_cast<float>(grid_->getHeight()) / static_cast<float>(keys);
    view.topKey = static_cast<float>(keyHi);
    viewChanged();
}

void ClavionEditor::zoomFit()
{
    const auto& p = proc.doc().pattern;
    int k0 = 60, k1 = 72;
    clv::Tick end = p.length();
    if (! p.empty())
    {
        k0 = clv::kMaxKey;
        k1 = 0;
        for (const auto& n : p.notes())
        {
            k0 = std::min<int>(k0, n.key);
            k1 = std::max<int>(k1, n.key);
            end = std::max(end, n.end());
        }
    }
    view.keyHeight = 14.0f;
    view.pxPerTick = grid_->getWidth() / static_cast<double>(end + clv::kPPQ / 2);
    view.scrollTick = 0.0;
    view.topKey = static_cast<float>(k1) + std::max(2.0f, (static_cast<float>(grid_->getHeight()) / view.keyHeight - static_cast<float>(k1 - k0)) * 0.5f);
    viewChanged();
}

// ===========================================================================
// Panels
// ===========================================================================
void ClavionEditor::openToolPanel(clv::Action which)
{
    closePanel(false);
    if (proc.doc().pattern.empty())
    {
        setStatus("No notes to process");
        return;
    }
    switch (which)
    {
        case clv::Action::Quantize: panel_ = ui::makeQuantizePanel(*this); break;
        case clv::Action::Chop: panel_ = ui::makeChopPanel(*this); break;
        case clv::Action::Arpeggiate: panel_ = ui::makeArpPanel(*this); break;
        case clv::Action::Strum: panel_ = ui::makeStrumPanel(*this); break;
        case clv::Action::Flip: panel_ = ui::makeFlipPanel(*this); break;
        default: return;
    }
    panel_->setSize(460, 200);
    addAndMakeVisible(*panel_);
    const auto area = grid_->getBounds();
    panel_->setTopLeftPosition(area.getRight() - panel_->getWidth() - 16, area.getY() + 12);
    panel_->start();
    panel_->grabKeyboardFocus();
    setStatus(panel_->title + ": live preview. Enter = accept, Esc = cancel");
}

void ClavionEditor::openNoteProperties(clv::NoteId id)
{
    closePanel(false);
    if (proc.doc().pattern.find(id) == nullptr)
        return;
    panel_ = ui::makeNotePropsPanel(*this, id);
    panel_->setSize(470, 200);
    addAndMakeVisible(*panel_);
    const auto area = grid_->getBounds();
    panel_->setTopLeftPosition(area.getRight() - panel_->getWidth() - 16, area.getY() + 12);
    panel_->start();
    panel_->grabKeyboardFocus();
}

void ClavionEditor::closePanel(bool accept)
{
    if (panel_ == nullptr)
        return;
    if (accept)
        panel_->accept();
    else
        panel_->cancel();
    removeChildComponent(panel_.get());
    panel_.reset();
    grabKeyboardFocus();
    documentChanged();
}

// ===========================================================================
// Menus
// ===========================================================================
juce::PopupMenu ClavionEditor::buildMenu(int section)
{
    using A = clv::Action;
    juce::PopupMenu m;
    const auto add = [&](A a, bool enabled = true, bool ticked = false) {
        juce::PopupMenu::Item it(actionName(a));
        it.itemID = actionId(a);
        it.isEnabled = enabled;
        it.isTicked = ticked;
        if (const auto b = keymap_.bindingFor(a, kMac))
            it.shortcutKeyDescription = clv::describeBinding(*b, kMac, layout());
        m.addItem(it);
    };
    const bool hasSel = ! proc.selection().empty();
    const bool hasNotes = ! proc.doc().pattern.empty();

    switch (section)
    {
        case 1: // File
            add(A::ImportMidi);
            add(A::ExportMidi, hasNotes);
            m.addSeparator();
            m.addItem(kMenuDemo, "Load demo pattern");
            m.addItem(kMenuClear, "Clear pattern", hasNotes);
            break;
        case 2: // Edit
            add(A::Undo, proc.history().canUndo());
            add(A::Redo, proc.history().canRedo());
            m.addSeparator();
            add(A::Cut, hasSel);
            add(A::Copy, hasSel);
            add(A::Paste, ! ClavionProcessor::clipboard().empty());
            add(A::Delete, hasSel);
            add(A::Duplicate, hasNotes);
            m.addSeparator();
            add(A::ShiftLeft, hasNotes);
            add(A::ShiftRight, hasNotes);
            add(A::RotateLeft, hasNotes);
            add(A::RotateRight, hasNotes);
            add(A::TransposeUp, hasNotes);
            add(A::TransposeDown, hasNotes);
            add(A::OctaveUp, hasNotes);
            add(A::OctaveDown, hasNotes);
            m.addSeparator();
            add(A::DiscardLengths, hasNotes);
            add(A::ChangeColor, hasNotes);
            add(A::Mute, hasNotes);
            add(A::Unmute, hasNotes);
            m.addSeparator();
            add(A::InsertSpace);
            add(A::SliceInsertSpace);
            add(A::DeleteSpace);
            break;
        case 3: // Tools
            add(A::QuickQuantize, hasNotes);
            add(A::QuickQuantizeStarts, hasNotes);
            add(A::Quantize, hasNotes);
            m.addSeparator();
            add(A::QuickChop, hasNotes);
            add(A::Chop, hasNotes);
            add(A::Glue, hasNotes);
            m.addSeparator();
            add(A::Arpeggiate, hasNotes);
            add(A::Strum, hasNotes);
            add(A::Flip, hasNotes);
            m.addSeparator();
            m.addItem(kMenuScaleSnapSel, "Snap notes to scale", hasNotes && proc.doc().scale.type != 0);
            break;
        case 4: // Select
            add(A::SelectAll);
            add(A::Deselect, hasSel);
            add(A::InvertSelection);
            add(A::SelectByColor);
            add(A::SelectOdd);
            m.addItem(kMenuSelectOverlap, "Select overlapping");
            m.addItem(kMenuSelectStacked, "Select stacked");
            m.addItem(kMenuSelectMuted, "Select muted");
            add(A::SelectOneRandom);
            add(A::SelectMoreRandom);
            add(A::SelectTimeAroundSelection, hasSel);
            add(A::SelectPrevTime);
            add(A::SelectNextTime);
            break;
        case 5: // Group
            add(A::Group, hasNotes);
            add(A::Ungroup, hasNotes);
            break;
        case 6: // View
            add(A::ToggleEventEditor, true, showEventEditor);
            add(A::ToggleKeyboardView, true, keyLabels);
            add(A::ToggleTypingPiano, true, typingPiano);
            add(A::ToggleResizeFromLeft, true, resizeFromLeft);
            add(A::ToggleGridHighlights);
            add(A::NextLaneProperty);
            add(A::PrevLaneProperty);
            add(A::AddMarker);
            {
                juce::PopupMenu len;
                for (int bars : { 1, 2, 4, 8, 16 })
                    len.addItem(kMenuLength + bars, juce::String(bars) + (bars == 1 ? " bar" : " bars"));
                m.addSubMenu("Pattern length", len);
            }
            break;
        case 7: // Snap
            for (const auto& s : clv::snapModes())
                m.addItem(kMenuSnapBase + static_cast<int>(s.mode), s.name, true, proc.doc().globalSnap == s.mode);
            m.addSeparator();
            add(A::ToggleGlobalSnap);
            break;
        case 8: // Zoom
            add(A::ZoomIn);
            add(A::ZoomOut);
            add(A::QuickZoom1);
            add(A::QuickZoom2);
            add(A::QuickZoom3);
            add(A::ZoomSelection, hasSel);
            add(A::ZoomFit);
            add(A::CenterPlayhead);
            break;
        case 9: // Help
            m.addItem(kMenuAbout, "About Clavion");
            break;
        default: break;
    }
    return m;
}

void ClavionEditor::showMainMenu(juce::Component* target)
{
    juce::PopupMenu m;
    if (target != nullptr && target->getName() == "Tools")
        m = buildMenu(3);
    else
    {
        m.addSubMenu("File", buildMenu(1));
        m.addSubMenu("Edit", buildMenu(2));
        m.addSubMenu("Tools", buildMenu(3));
        m.addSubMenu("Select", buildMenu(4));
        m.addSubMenu("Group", buildMenu(5));
        m.addSubMenu("View", buildMenu(6));
        m.addSubMenu("Snap", buildMenu(7));
        m.addSubMenu("Zoom", buildMenu(8));
        m.addSubMenu("Help", buildMenu(9));
    }
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this](int r) { handleMenuResult(r); });
}

void ClavionEditor::showSnapMenu(juce::Component* target)
{
    buildMenu(7).showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this](int r) { handleMenuResult(r); });
}

void ClavionEditor::showZoomMenu(juce::Component* target)
{
    buildMenu(8).showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this](int r) { handleMenuResult(r); });
}

void ClavionEditor::showScaleMenu(juce::Component* target)
{
    const auto& sc = proc.doc().scale;
    juce::PopupMenu roots, types, shading, m;
    for (int i = 0; i < 12; ++i)
        roots.addItem(100 + i, clv::pitchClassName(i), true, sc.root == i);
    for (std::size_t i = 0; i < clv::scaleTypes().size(); ++i)
        types.addItem(200 + static_cast<int>(i), clv::scaleTypes()[i].name, true, sc.type == i);
    shading.addItem(300, "Default (none)", true, sc.shading == 0);
    shading.addItem(301, "Black notes", true, sc.shading == 1);
    shading.addItem(302, "Auto (scale)", true, sc.shading == 2);
    m.addSubMenu("Root", roots);
    m.addSubMenu("Scale", types);
    m.addItem(400, "Snap piano roll notes to scale", sc.type != 0, sc.snapNotes);
    m.addItem(401, "Snap typing keyboard to scale", sc.type != 0, sc.snapInput);
    m.addSubMenu("Shading", shading);
    m.addSeparator();
    m.addItem(500, "Detect scale from notes", ! proc.doc().pattern.empty());
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this](int r) {
        if (r <= 0)
            return;
        if (r == 500)
        {
            const auto d = clv::detectScale(proc.doc().pattern);
            proc.changeSettings([d](clv::PluginState& s) {
                s.scale.root = static_cast<std::uint8_t>(d.root);
                s.scale.type = static_cast<std::uint8_t>(d.type);
                s.scale.shading = 2;
            });
            setStatus(juce::String("Detected ") + clv::pitchClassName(d.root) + " " + clv::scaleTypes()[static_cast<std::size_t>(d.type)].name
                      + " (" + juce::String(juce::roundToInt(d.score * 100.0)) + "% in scale)");
            return;
        }
        proc.changeSettings([r](clv::PluginState& s) {
            if (r >= 100 && r < 112) s.scale.root = static_cast<std::uint8_t>(r - 100);
            else if (r >= 200 && r < 300)
            {
                s.scale.type = static_cast<std::uint8_t>(r - 200);
                if (s.scale.type != 0 && s.scale.shading == 0)
                    s.scale.shading = 2;
            }
            else if (r >= 300 && r < 303) s.scale.shading = static_cast<std::uint8_t>(r - 300);
            else if (r == 400) s.scale.snapNotes = ! s.scale.snapNotes;
            else if (r == 401) s.scale.snapInput = ! s.scale.snapInput;
        });
    });
}

void ClavionEditor::showColorMenu(juce::Component* target)
{
    juce::PopupMenu m;
    for (int i = 0; i < 16; ++i)
    {
        juce::PopupMenu::Item it("Colour " + juce::String(i + 1));
        it.itemID = i + 1;
        it.colour = theme::noteColour(i);
        it.isTicked = currentColor == i;
        m.addItem(it);
    }
    m.addSeparator();
    m.addItem(100, "Apply to selection (" + juce::String(static_cast<int>(proc.selection().size())) + ")", ! proc.selection().empty());
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this](int r) {
        if (r >= 1 && r <= 16)
        {
            currentColor = static_cast<std::uint8_t>(r - 1);
            brush.color = currentColor;
        }
        else if (r == 100)
            runAction(clv::Action::ChangeColor);
        documentChanged();
    });
}

void ClavionEditor::showOutputMenu(juce::Component* target)
{
    const auto& d = proc.doc();
    juce::PopupMenu m, channels, mono, bend;
    for (int ch = 1; ch <= 16; ++ch)
    {
        channels.addItem(ch, "Channel " + juce::String(ch), true,
                         d.outputMode == clv::OutputMode::Plain && d.midiChannel == ch - 1);
        mono.addItem(300 + ch, "Channel " + juce::String(ch), true,
                     d.outputMode == clv::OutputMode::MonoBend && d.midiChannel == ch - 1);
    }
    m.addSubMenu("Plain MIDI (no glides)", channels);
    m.addSubMenu("Mono bend (slides and porta as pitch bend, any instrument)", mono);
    m.addItem(100, "MPE (per-note pan, fine pitch, Mod X/Y, slides)", true, d.outputMode == clv::OutputMode::Mpe);
    m.addSeparator();
    for (int r : { 2, 5, 7, 12, 24, 36, 48, 96 })
        bend.addItem(200 + r, juce::String(r) + " semitones", true, d.mpeBendRange == r);
    m.addSubMenu("Pitch bend range (set the same in the instrument)", bend, d.outputMode != clv::OutputMode::Plain);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(target), [this](int r) {
        if (r <= 0)
            return;
        proc.changeSettings([r](clv::PluginState& s) {
            if (r >= 1 && r <= 16)
            {
                s.outputMode = clv::OutputMode::Plain;
                s.midiChannel = static_cast<std::uint8_t>(r - 1);
            }
            else if (r > 300 && r <= 316)
            {
                s.outputMode = clv::OutputMode::MonoBend;
                s.midiChannel = static_cast<std::uint8_t>(r - 301);
            }
            else if (r == 100)
                s.outputMode = clv::OutputMode::Mpe;
            else if (r > 200 && r < 300)
                s.mpeBendRange = static_cast<std::uint8_t>(r - 200);
        });
    });
}

void ClavionEditor::handleMenuResult(int id)
{
    if (id <= 0)
        return;
    if (id >= kMenuSnapBase && id < kMenuSnapBase + 100)
    {
        proc.changeSettings([id](clv::PluginState& s) { s.globalSnap = static_cast<clv::SnapMode>(id - kMenuSnapBase); });
        return;
    }
    if (id > kMenuLength && id <= kMenuLength + 64)
    {
        const auto bars = id - kMenuLength;
        proc.edit("Pattern length", [&](clv::Pattern& p) {
            p.setLength(clv::ticksPerBar(proc.doc().tsNumerator, proc.doc().tsDenominator) * bars);
        });
        return;
    }
    switch (id)
    {
        case kMenuAbout:
            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::InfoIcon, "Clavion " CLAVION_VERSION,
                "A piano roll for Ableton Live, with per-note velocity, pan, release, Mod X/Y and fine pitch,\n"
                "and the Quantize, Chop, Arpeggiate, Strum and Flip tools.\n\n"
                "(c) 2026 " CLAVION_AUTHOR " - GPL-3.0-or-later\n" CLAVION_REPO_URL "\n\n"
                "Routing: on another MIDI track set 'MIDI From' to the Clavion track, 'Clavion' output.\n\n"
                "Clavion is not affiliated with or endorsed by Image-Line. FL Studio is a trademark of Image-Line.",
                "OK", this);
            return;
        case kMenuDemo: loadShowcase(); return;
        case kMenuClear: proc.edit("Clear", [](clv::Pattern& p) { p.clear(); }); return;
        case kMenuSelectOverlap: select(clv::selectOverlapping(proc.doc().pattern)); return;
        case kMenuSelectStacked: select(clv::selectStacked(proc.doc().pattern)); return;
        case kMenuSelectMuted: select(clv::selectMuted(proc.doc().pattern)); return;
        case kMenuScaleSnapSel:
        {
            const auto tgt = targets();
            const auto sc = proc.doc().scale;
            proc.edit("Snap to scale", [&](clv::Pattern& p) { clv::snapKeysToScale(p, tgt, sc.root, sc.type); });
            return;
        }
        default: break;
    }
    if (id <= static_cast<int>(clv::Action::Count))
        runAction(static_cast<clv::Action>(id - 1));
}

// ===========================================================================
// MIDI files
// ===========================================================================
void ClavionEditor::importMidi()
{
    chooser_ = std::make_unique<juce::FileChooser>("Import MIDI file", juce::File(), "*.mid;*.midi");
    chooser_->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this](const juce::FileChooser& fc) {
                              const auto f = fc.getResult();
                              if (! f.existsAsFile())
                                  return;
                              juce::MemoryBlock data;
                              f.loadFileAsData(data);
                              std::string err;
                              const auto r = clv::readMidiFile(static_cast<const std::uint8_t*>(data.getData()), data.getSize(), &err);
                              if (! r)
                              {
                                  setStatus("Import failed: " + juce::String(err));
                                  return;
                              }
                              proc.replacePattern(r->pattern, "Import MIDI");
                              proc.changeSettings([&](clv::PluginState& s) {
                                  s.tsNumerator = static_cast<std::uint8_t>(std::clamp(r->tsNumerator, 1, 32));
                                  s.tsDenominator = static_cast<std::uint8_t>(std::clamp(r->tsDenominator, 1, 32));
                              });
                              zoomFit();
                              setStatus("Imported " + juce::String(static_cast<int>(r->pattern.size())) + " notes from " + f.getFileName());
                          });
}

void ClavionEditor::exportMidi()
{
    chooser_ = std::make_unique<juce::FileChooser>("Export MIDI file", juce::File::getSpecialLocation(juce::File::userHomeDirectory).getChildFile("Clavion pattern.mid"), "*.mid");
    chooser_->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this](const juce::FileChooser& fc) {
                              auto f = fc.getResult();
                              if (f == juce::File())
                                  return;
                              f = f.withFileExtension("mid");
                              clv::MidiExportOptions o;
                              o.bpm = proc.stats.bpm.load() > 0.0 ? proc.stats.bpm.load() : 120.0;
                              o.tsNumerator = proc.doc().tsNumerator;
                              o.tsDenominator = proc.doc().tsDenominator;
                              const auto bytes = clv::writeMidiFile(proc.doc().pattern, o);
                              if (f.replaceWithData(bytes.data(), bytes.size()))
                                  setStatus("Exported " + f.getFullPathName());
                              else
                                  setStatus("Export failed");
                          });
}

void ClavionEditor::dragMidiOut()
{
    if (proc.doc().pattern.empty())
        return;
    clv::MidiExportOptions o;
    o.bpm = proc.stats.bpm.load() > 0.0 ? proc.stats.bpm.load() : 120.0;
    o.tsNumerator = proc.doc().tsNumerator;
    o.tsDenominator = proc.doc().tsDenominator;
    const auto bytes = clv::writeMidiFile(proc.doc().pattern, o);
    const auto f = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("Clavion pattern.mid");
    if (f.replaceWithData(bytes.data(), bytes.size()))
        performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
}

// ===========================================================================
// Demo / showcase pattern (menu File > Load demo, screenshots)
// ===========================================================================
void ClavionEditor::loadShowcase()
{
    clv::Pattern p;
    p.setLength(clv::ticksPerBar() * 4);
    const auto bar = clv::ticksPerBar();
    const int chords[4][4] = { { 48, 55, 59, 64 }, { 45, 52, 55, 60 }, { 41, 48, 52, 57 }, { 43, 50, 53, 59 } };
    for (int c = 0; c < 4; ++c)
        for (int i = 0; i < 4; ++i)
        {
            clv::Note n;
            n.start = bar * c;
            n.length = bar - clv::kPPQ / 4;
            n.key = static_cast<std::uint8_t>(chords[c][i]);
            n.velocity = 0.62f + 0.08f * static_cast<float>(i);
            n.pan = 0.3f + 0.13f * static_cast<float>(i);
            n.color = 2;
            p.add(n);
        }
    const int melody[] = { 72, 74, 76, 79, 77, 76, 74, 72, 69, 71, 72, 74, 76, 74, 72, 71 };
    for (int i = 0; i < 16; ++i)
    {
        clv::Note n;
        n.start = clv::kPPQ * i;
        n.length = (i % 4 == 3) ? clv::kPPQ : clv::kPPQ / 2;
        n.key = static_cast<std::uint8_t>(melody[i]);
        n.velocity = 0.55f + 0.4f * static_cast<float>((i * 7) % 5) / 4.0f;
        n.pan = 0.5f + 0.35f * std::sin(static_cast<float>(i) * 0.7f);
        n.fineTune = static_cast<std::int16_t>(i % 5 == 0 ? 6 : 0);
        n.color = 9;
        n.slide = i == 7;
        p.add(n);
    }
    proc.replacePattern(p, "Load demo");
    proc.selection().clear();
    zoomFit();
}
