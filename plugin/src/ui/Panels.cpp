// SPDX-License-Identifier: GPL-3.0-or-later
#include "Panels.h"

#include "../PluginEditor.h"
#include "clavion/model/Scale.h"
#include "clavion/tools/Template.h"

namespace ui {

namespace {

constexpr int kTitleH = 26;
constexpr int kButtonsH = 34;
constexpr int kPad = 10;

juce::String percent(double v) { return juce::String(juce::roundToInt(v * 100.0)) + "%"; }
juce::String signedPercent(double v) { return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v * 100.0)) + "%"; }

juce::String timeMulLabel(double index)
{
    static const char* names[] = { "1/4x", "1/3x", "1/2x", "1x", "2x", "3x", "4x" };
    return names[std::clamp(juce::roundToInt(index) + 3, 0, 6)];
}

} // namespace

ToolPanel::ToolPanel(ClavionEditor& e, juce::String t) : title(std::move(t)), ed_(e)
{
    for (auto* b : { &accept_, &reset_, &cancel_ })
    {
        b->setWantsKeyboardFocus(false);
        addAndMakeVisible(b);
    }
    accept_.setColour(juce::TextButton::buttonColourId, theme::accent.darker(0.5f));
    accept_.onClick = [this] { ed_.closePanel(true); };
    cancel_.onClick = [this] { ed_.closePanel(false); };
    reset_.onClick = [this] {
        resetParams();
        syncControls();
        preview();
    };
    setWantsKeyboardFocus(true);
}

ToolPanel::~ToolPanel()
{
    if (started_ && ! finished_)
        ed_.proc.cancelGesture();
}

void ToolPanel::start()
{
    targets_ = ed_.targets();
    ed_.proc.beginGesture();
    started_ = true;
    preview();
}

void ToolPanel::preview()
{
    if (! started_ || finished_)
        return;
    ed_.proc.updateGesture([this](clv::Pattern& p) { result_ = run(p, targets_); });
    ed_.documentChanged();
}

void ToolPanel::accept()
{
    if (! started_ || finished_)
        return;
    finished_ = true;
    const bool hadSelection = ! ed_.proc.selection().empty();
    ed_.proc.commitGesture(title.toStdString());
    if (hadSelection && ! result_.empty())
        ed_.proc.selection().set(result_);
    ed_.proc.selection().prune(ed_.proc.doc().pattern);
}

void ToolPanel::cancel()
{
    if (! started_ || finished_)
        return;
    finished_ = true;
    ed_.proc.cancelGesture();
}

void ToolPanel::addSection(const juce::String& name)
{
    Item it;
    auto label = std::make_unique<juce::Label>(juce::String(), name);
    label->setFont(theme::font(12.0f, true));
    label->setColour(juce::Label::textColourId, theme::accent);
    it.control = std::move(label);
    it.width = 400;
    it.height = 20;
    it.lineBreak = true;
    addAndMakeVisible(*it.control);
    items_.push_back(std::move(it));
}

namespace {

/** The value box is built before the panel joins the editor (and its look
    and feel), so its colours are set on the slider itself. */
void styleKnobTextBox(juce::Slider& s)
{
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    s.setColour(juce::Slider::textBoxTextColourId, theme::text);
}

} // namespace

void ToolPanel::addKnob(const juce::String& name, double min, double max, double step, float& value,
                        std::function<juce::String(double)> format)
{
    auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
    s->setRange(min, max, step);
    s->setValue(value, juce::dontSendNotification);
    styleKnobTextBox(*s);
    s->setTextBoxStyle(juce::Slider::TextBoxBelow, true, 66, 16);
    s->setDoubleClickReturnValue(true, value);
    s->setWantsKeyboardFocus(false);
    if (format)
        s->textFromValueFunction = format;
    s->updateText();
    auto* raw = s.get();
    s->onValueChange = [this, raw, &value] {
        value = static_cast<float>(raw->getValue());
        preview();
    };

    Item it;
    it.label = std::make_unique<juce::Label>(juce::String(), name);
    it.label->setJustificationType(juce::Justification::centred);
    it.label->setFont(theme::font(11.0f));
    it.sync = [raw, &value] { raw->setValue(value, juce::dontSendNotification); };
    it.kind = 1;
    it.control = std::move(s);
    addAndMakeVisible(*it.control);
    addAndMakeVisible(*it.label);
    items_.push_back(std::move(it));
}

void ToolPanel::addIntKnob(const juce::String& name, int min, int max, int& value, std::function<juce::String(double)> format)
{
    auto s = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
    s->setRange(min, max, 1.0);
    s->setValue(value, juce::dontSendNotification);
    styleKnobTextBox(*s);
    s->setTextBoxStyle(juce::Slider::TextBoxBelow, true, 66, 16);
    s->setDoubleClickReturnValue(true, value);
    s->setWantsKeyboardFocus(false);
    if (format)
        s->textFromValueFunction = format;
    s->updateText();
    auto* raw = s.get();
    s->onValueChange = [this, raw, &value] {
        value = juce::roundToInt(raw->getValue());
        preview();
    };

    Item it;
    it.label = std::make_unique<juce::Label>(juce::String(), name);
    it.label->setJustificationType(juce::Justification::centred);
    it.label->setFont(theme::font(11.0f));
    it.sync = [raw, &value] { raw->setValue(value, juce::dontSendNotification); };
    it.kind = 1;
    it.control = std::move(s);
    addAndMakeVisible(*it.control);
    addAndMakeVisible(*it.label);
    items_.push_back(std::move(it));
}

void ToolPanel::addCombo(const juce::String& name, const juce::StringArray& items, int& index, int width)
{
    auto c = std::make_unique<juce::ComboBox>();
    c->addItemList(items, 1);
    c->setSelectedItemIndex(index, juce::dontSendNotification);
    c->setWantsKeyboardFocus(false);
    auto* raw = c.get();
    c->onChange = [this, raw, &index] {
        index = raw->getSelectedItemIndex();
        preview();
    };

    Item it;
    it.label = std::make_unique<juce::Label>(juce::String(), name);
    it.label->setFont(theme::font(11.0f));
    it.sync = [raw, &index] { raw->setSelectedItemIndex(index, juce::dontSendNotification); };
    it.kind = 2;
    it.control = std::move(c);
    it.width = width;
    it.height = 44;
    addAndMakeVisible(*it.control);
    addAndMakeVisible(*it.label);
    items_.push_back(std::move(it));
}

void ToolPanel::addToggle(const juce::String& name, bool& value)
{
    auto t = std::make_unique<juce::ToggleButton>(name);
    t->setToggleState(value, juce::dontSendNotification);
    t->setWantsKeyboardFocus(false);
    auto* raw = t.get();
    t->onClick = [this, raw, &value] {
        value = raw->getToggleState();
        preview();
    };
    Item it;
    it.sync = [raw, &value] { raw->setToggleState(value, juce::dontSendNotification); };
    it.kind = 3;
    it.control = std::move(t);
    it.width = 150;
    it.height = 24;
    addAndMakeVisible(*it.control);
    items_.push_back(std::move(it));
}

void ToolPanel::syncControls()
{
    for (auto& it : items_)
        if (it.sync)
            it.sync();
}

void ToolPanel::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour(juce::Colours::black.withAlpha(0.35f));
    g.fillRoundedRectangle(r.translated(2.0f, 3.0f), 6.0f);
    g.setColour(theme::panel);
    g.fillRoundedRectangle(r.reduced(0.5f), 6.0f);
    g.setColour(theme::border);
    g.drawRoundedRectangle(r.reduced(0.5f), 6.0f, 1.0f);
    g.setColour(theme::panelLight);
    g.fillRoundedRectangle(r.removeFromTop(static_cast<float>(kTitleH)).reduced(1.0f), 5.0f);
    g.setColour(theme::text);
    g.setFont(theme::font(13.0f, true));
    g.drawText(title, getLocalBounds().removeFromTop(kTitleH).reduced(kPad, 0), juce::Justification::centredLeft);
    if (! showsTargetCount())
        return;
    g.setColour(theme::dim);
    g.setFont(theme::font(11.0f));
    g.drawText(juce::String(static_cast<int>(targets_.size())) + " notes", getLocalBounds().removeFromTop(kTitleH).reduced(kPad, 0),
               juce::Justification::centredRight);
}

void ToolPanel::resized()
{
    // Flow layout: rows of controls, wrapping at the panel width.
    const int width = getWidth() - 2 * kPad;
    int x = kPad, y = kTitleH + 8, rowH = 0, prevKind = 0;
    for (auto& it : items_)
    {
        // Toggles get their own rows: never mixed with knobs or combos.
        const bool kindBreak = prevKind != 0 && prevKind != it.kind && (prevKind == 3 || it.kind == 3);
        prevKind = it.kind;
        if (it.lineBreak || kindBreak || x + it.width > kPad + width)
        {
            if (x > kPad)
            {
                y += rowH + 6;
                x = kPad;
                rowH = 0;
            }
        }
        if (it.label != nullptr && it.height > 50)
        {
            it.label->setBounds(x, y, it.width, 14);
            it.control->setBounds(x, y + 14, it.width, it.height - 14);
        }
        else if (it.label != nullptr)
        {
            it.label->setBounds(x, y, it.width, 14);
            it.control->setBounds(x, y + 16, it.width, 24);
        }
        else
            it.control->setBounds(x, y, std::min(it.width, width), it.height);
        x += it.width + 6;
        rowH = std::max(rowH, it.height);
        if (it.lineBreak)
        {
            y += rowH + 4;
            x = kPad;
            rowH = 0;
        }
    }
    y += rowH + 10;

    auto buttons = juce::Rectangle<int>(kPad, y, width, kButtonsH - 8);
    accept_.setBounds(buttons.removeFromRight(80));
    buttons.removeFromRight(6);
    cancel_.setBounds(buttons.removeFromRight(70));
    reset_.setBounds(buttons.removeFromLeft(60));

    const int wanted = y + kButtonsH;
    if (getHeight() != wanted)
        setSize(getWidth(), wanted);
}

void ToolPanel::mouseDown(const juce::MouseEvent& e)
{
    if (e.y < kTitleH)
        dragger_.startDraggingComponent(this, e);
}

void ToolPanel::mouseDrag(const juce::MouseEvent& e)
{
    if (e.mouseDownPosition.y < kTitleH)
        dragger_.dragComponent(this, e, nullptr);
}

bool ToolPanel::keyPressed(const juce::KeyPress& k)
{
    if (k == juce::KeyPress::returnKey)
    {
        ed_.closePanel(true);
        return true;
    }
    if (k == juce::KeyPress::escapeKey)
    {
        ed_.closePanel(false);
        return true;
    }
    return false;
}

// ===========================================================================
// Quantize (Alt+Q)
// ===========================================================================
namespace {

class QuantizePanel final : public ToolPanel
{
public:
    explicit QuantizePanel(ClavionEditor& e) : ToolPanel(e, "Quantize")
    {
        juce::StringArray grids { "Current snap", "1/16 (step)", "1/8", "1/4 (beat)", "1/16 triplet", "1/8 triplet", "1/32" };
        for (const auto& t : clv::grooveTemplates())
            grids.add("Groove: " + juce::String(t.name));
        addSection("Grid");
        addCombo("Grid / groove template", grids, grid_, 250);
        addSection("Amounts");
        addKnob("Start", 0.0, 1.0, 0.01, start_, percent);
        addKnob("Sensitivity", 0.0, 1.0, 0.01, sensitivity_, percent);
        addKnob("Duration", 0.0, 1.0, 0.01, duration_, percent);
        addKnob("Groove vel.", 0.0, 1.0, 0.01, velocity_, percent);
        addSection("Durations");
        addCombo("Mode", { "Quantize duration", "Quantize end time", "Leave duration", "Leave end time" }, mode_, 200);
    }

private:
    clv::Ids run(clv::Pattern& p, const clv::Ids& ids) override
    {
        clv::QuantizeParams q;
        static const clv::Tick grids[] = { 0, clv::kPPQ / 4, clv::kPPQ / 2, clv::kPPQ, clv::kPPQ / 6, clv::kPPQ / 3, clv::kPPQ / 8 };
        if (grid_ == 0)
            q.grid = ed_.snapGridTicks();
        else if (grid_ < 7)
            q.grid = grids[grid_];
        else
            q.groove = &clv::grooveTemplates()[static_cast<std::size_t>(grid_ - 7)];
        q.start = start_;
        q.sensitivity = sensitivity_;
        q.duration = duration_;
        q.mode = static_cast<clv::QuantizeMode>(mode_);
        q.levels.velocity = velocity_;
        clv::quantize(p, ids, q);
        return ids;
    }

    void resetParams() override
    {
        grid_ = 0;
        start_ = sensitivity_ = duration_ = 1.0f;
        velocity_ = 0.0f;
        mode_ = 2;
    }

    int grid_ = 0, mode_ = 2;
    float start_ = 1.0f, sensitivity_ = 1.0f, duration_ = 1.0f, velocity_ = 0.0f;
};

// ===========================================================================
// Chop (Alt+U)
// ===========================================================================
class ChopPanel final : public ToolPanel
{
public:
    explicit ChopPanel(ClavionEditor& e) : ToolPanel(e, "Chop")
    {
        juce::StringArray patterns { "Snap grid" };
        for (const auto& t : clv::chopPatterns())
            patterns.add(t.name);
        addSection("Pattern");
        addCombo("Chop pattern", patterns, pattern_, 220);
        addToggle("Absolute (grid aligned)", absolute_);
        addSection("Time and levels");
        addIntKnob("Time", -3, 3, time_, timeMulLabel);
        addKnob("Velocity", 0.0, 1.0, 0.01, velocity_, percent);
        addKnob("Pitch", 0.0, 1.0, 0.01, pitch_, percent);
        addToggle("Group notes", group_);
    }

private:
    clv::Ids run(clv::Pattern& p, const clv::Ids& ids) override
    {
        if (pattern_ == 0)
        {
            const auto f = clv::timeMultiplier(time_);
            const auto grid = std::max<clv::Tick>(1, static_cast<clv::Tick>(std::llround(static_cast<double>(ed_.snapGridTicks()) * f)));
            auto out = clv::quickChop(p, ids, grid);
            out.insert(out.end(), ids.begin(), ids.end());
            if (group_)
                clv::groupNotes(p, out);
            return out;
        }
        clv::ChopParams c;
        c.pattern = &clv::chopPatterns()[static_cast<std::size_t>(pattern_ - 1)];
        c.timeMul = time_;
        c.absolute = absolute_;
        c.groupNotes = group_;
        c.levels.velocity = velocity_;
        c.levels.pitch = pitch_;
        return clv::chop(p, ids, c);
    }

    void resetParams() override
    {
        pattern_ = 0;
        time_ = 0;
        absolute_ = true;
        group_ = false;
        velocity_ = pitch_ = 0.0f;
    }

    int pattern_ = 0, time_ = 0;
    bool absolute_ = true, group_ = false;
    float velocity_ = 0.0f, pitch_ = 0.0f;
};

// ===========================================================================
// Arpeggiate (Alt+A)
// ===========================================================================
class ArpPanel final : public ToolPanel
{
public:
    explicit ArpPanel(ClavionEditor& e) : ToolPanel(e, "Arpeggiate")
    {
        juce::StringArray patterns;
        for (const auto& t : clv::arpPatterns())
            patterns.add(t.name);
        const juce::StringArray order { "Normal", "Flip", "Alternate" };
        addSection("Pattern");
        addCombo("Arp pattern", patterns, pattern_, 200);
        addCombo("Pattern mode", order, patternMode_, 120);
        addSection("Range and timing");
        addIntKnob("Time", -3, 3, time_, timeMulLabel);
        addIntKnob("Range", 1, 4, range_, [](double v) { return juce::String(juce::roundToInt(v)) + " oct"; });
        addKnob("Gate", 0.05, 1.0, 0.01, gate_, percent);
        addKnob("Velocity", 0.0, 1.0, 0.01, velocity_, percent);
        addCombo("Range mode", order, rangeMode_, 120);
        addCombo("Sync", { "Time", "Block", "Chord" }, sync_, 110);
        addToggle("Group notes", group_);
    }

private:
    clv::Ids run(clv::Pattern& p, const clv::Ids& ids) override
    {
        clv::ArpParams a;
        a.pattern = &clv::arpPatterns()[static_cast<std::size_t>(pattern_)];
        a.patternMode = static_cast<clv::ArpOrder>(patternMode_);
        a.timeMul = time_;
        a.range = range_;
        a.rangeMode = static_cast<clv::ArpOrder>(rangeMode_);
        a.sync = static_cast<clv::ArpSync>(sync_);
        a.gate = gate_;
        a.levels.velocity = velocity_;
        a.groupNotes = group_;
        return clv::arpeggiate(p, ids, a);
    }

    void resetParams() override
    {
        pattern_ = patternMode_ = rangeMode_ = 0;
        time_ = 0;
        range_ = 1;
        sync_ = 1;
        gate_ = 1.0f;
        velocity_ = 0.0f;
        group_ = false;
    }

    int pattern_ = 0, patternMode_ = 0, rangeMode_ = 0, time_ = 0, range_ = 1, sync_ = 1;
    float gate_ = 1.0f, velocity_ = 0.0f;
    bool group_ = false;
};

// ===========================================================================
// Strum (Alt+S)
// ===========================================================================
class StrumPanel final : public ToolPanel
{
public:
    explicit StrumPanel(ClavionEditor& e) : ToolPanel(e, "Strum")
    {
        addSection("Start");
        addToggle("Strum start times", p_.startOn);
        addToggle("Preserve end", p_.preserveEnd);
        addToggle("Trigger ahead", p_.triggerAhead);
        addToggle("Alternate", p_.alternate);
        addKnob("Time", -1.0, 1.0, 0.01, p_.time, signedPercent);
        addKnob("Tension", -1.0, 1.0, 0.01, p_.timeTension, signedPercent);
        addKnob("Velocity", -1.0, 1.0, 0.01, p_.velocity, signedPercent);
        addKnob("Vel. tension", -1.0, 1.0, 0.01, p_.velocityTension, signedPercent);
        addSection("End");
        addToggle("Strum end times", p_.endOn);
        addToggle("Chop chords", p_.chopChords);
        addKnob("End time", -1.0, 1.0, 0.01, p_.endTime, signedPercent);
        addKnob("End tension", -1.0, 1.0, 0.01, p_.endTension, signedPercent);
    }

private:
    clv::Ids run(clv::Pattern& p, const clv::Ids& ids) override
    {
        clv::strum(p, ids, p_);
        return ids;
    }
    void resetParams() override { p_ = {}; }
    clv::StrumParams p_;
};

// ===========================================================================
// Flip (Alt+Y)
// ===========================================================================
class FlipPanel final : public ToolPanel
{
public:
    explicit FlipPanel(ClavionEditor& e) : ToolPanel(e, "Flip")
    {
        addSection("Mirror");
        addToggle("Horizontal (time)", p_.horizontal);
        addToggle("Preserve start times", p_.preserveStartTimes);
        addToggle("Vertical (pitch)", p_.vertical);
    }

private:
    clv::Ids run(clv::Pattern& p, const clv::Ids& ids) override
    {
        clv::flip(p, ids, p_);
        return ids;
    }
    void resetParams() override { p_ = {}; }
    clv::FlipParams p_;
};

// ===========================================================================
// Note properties (double click, PROP-8)
// ===========================================================================
class NotePropsPanel final : public ToolPanel
{
public:
    NotePropsPanel(ClavionEditor& e, clv::NoteId id) : ToolPanel(e, "Note properties"), id_(id)
    {
        if (const auto* n = e.proc.doc().pattern.find(id))
            original_ = *n;
        load();
        addSection("Properties");
        for (int i = 0; i < static_cast<int>(clv::NoteProperty::Count); ++i)
        {
            const auto prop = static_cast<clv::NoteProperty>(i);
            addKnob(clv::propertyName(prop), 0.0, 1.0, 0.001, values_[static_cast<std::size_t>(i)],
                    [prop](double v) {
                        const auto s = juce::String(clv::formatProperty(prop, static_cast<float>(v)));
                        return s.fromFirstOccurrenceOf(" - ", false, false);
                    });
        }
        addSection("Note");
        addIntKnob("Key", 0, clv::kMaxKey, key_, [](double v) { return juce::String(clv::keyName(juce::roundToInt(v))); });
        addKnob("Length", 1.0 / 16.0, 16.0, 1.0 / 64.0, length_, [](double v) { return juce::String(v, 3) + " beats"; });
        juce::StringArray colours;
        for (int c = 1; c <= 16; ++c)
            colours.add("Colour " + juce::String(c));
        addCombo("Colour", colours, color_, 110);
        addToggle("Slide", slide_);
        addToggle("Porta", porta_);
        addToggle("Muted", muted_);
    }

private:
    void load()
    {
        for (int i = 0; i < static_cast<int>(clv::NoteProperty::Count); ++i)
            values_[static_cast<std::size_t>(i)] = clv::getNormalized(original_, static_cast<clv::NoteProperty>(i));
        key_ = original_.key;
        length_ = static_cast<float>(static_cast<double>(original_.length) / clv::kPPQ);
        color_ = original_.color;
        slide_ = original_.slide;
        porta_ = original_.porta;
        muted_ = original_.muted;
    }

    clv::Ids run(clv::Pattern& p, const clv::Ids&) override
    {
        const auto* n = p.find(id_);
        if (n == nullptr)
            return {};
        auto c = *n;
        for (int i = 0; i < static_cast<int>(clv::NoteProperty::Count); ++i)
            clv::setNormalized(c, static_cast<clv::NoteProperty>(i), values_[static_cast<std::size_t>(i)]);
        c.key = static_cast<std::uint8_t>(key_);
        c.length = std::max<clv::Tick>(1, static_cast<clv::Tick>(std::llround(static_cast<double>(length_) * clv::kPPQ)));
        c.color = static_cast<std::uint8_t>(color_);
        c.slide = slide_;
        c.porta = porta_;
        c.muted = muted_;
        p.update(c);
        return { id_ };
    }

    void resetParams() override { load(); }
    bool showsTargetCount() const override { return false; }

    clv::NoteId id_;
    clv::Note original_;
    std::array<float, static_cast<std::size_t>(clv::NoteProperty::Count)> values_ {};
    int key_ = 60, color_ = 0;
    float length_ = 1.0f;
    bool slide_ = false, porta_ = false, muted_ = false;
};

} // namespace

std::unique_ptr<ToolPanel> makeQuantizePanel(ClavionEditor& e) { return std::make_unique<QuantizePanel>(e); }
std::unique_ptr<ToolPanel> makeChopPanel(ClavionEditor& e) { return std::make_unique<ChopPanel>(e); }
std::unique_ptr<ToolPanel> makeArpPanel(ClavionEditor& e) { return std::make_unique<ArpPanel>(e); }
std::unique_ptr<ToolPanel> makeStrumPanel(ClavionEditor& e) { return std::make_unique<StrumPanel>(e); }
std::unique_ptr<ToolPanel> makeFlipPanel(ClavionEditor& e) { return std::make_unique<FlipPanel>(e); }
std::unique_ptr<ToolPanel> makeNotePropsPanel(ClavionEditor& e, clv::NoteId id) { return std::make_unique<NotePropsPanel>(e, id); }

} // namespace ui
