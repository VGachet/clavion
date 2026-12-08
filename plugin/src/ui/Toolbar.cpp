// SPDX-License-Identifier: GPL-3.0-or-later
#include "Toolbar.h"

#include "../PluginEditor.h"
#include "clavion/model/Scale.h"

namespace ui {

namespace {

/** Tool icons, drawn from 24-unit outlines into a 14 px box, 2 px strokes. */
void drawToolIcon(juce::Graphics& g, Tool t, juce::Rectangle<float> r, juce::Colour c)
{
    const float size = t == Tool::Playback ? 12.0f : 14.0f;
    const auto box = r.withSizeKeepingCentre(size, size);
    const auto toBox = juce::AffineTransform::scale(size / 24.0f).translated(box.getX(), box.getY());
    const auto stroke = [&](const char* svg, float width, bool roundCaps = true) {
        auto p = juce::Drawable::parseSVGPath(svg);
        p.applyTransform(toBox);
        g.strokePath(p, juce::PathStrokeType(width * size / 24.0f, juce::PathStrokeType::curved,
                                             roundCaps ? juce::PathStrokeType::rounded : juce::PathStrokeType::butt));
    };
    const auto fill = [&](juce::Path p) {
        p.applyTransform(toBox);
        g.fillPath(p);
    };
    g.setColour(c);
    switch (t)
    {
        case Tool::Draw:
            stroke("M4 20l4-1L19 8l-3-3L5 16z", 2.0f);
            stroke("M14 7l3 3", 2.0f);
            break;
        case Tool::Paint:
            stroke("M20 4L10 14", 2.0f);
            stroke("M10 14c-3 0-5 2-5 6 3 0 5-2 5-6z", 2.0f);
            break;
        case Tool::PaintDrum:
        {
            juce::Path p;
            p.addEllipse(2.0f, 12.0f, 4.0f, 4.0f);
            p.addEllipse(10.0f, 8.0f, 4.0f, 4.0f);
            p.addEllipse(18.0f, 12.0f, 4.0f, 4.0f);
            fill(p);
            break;
        }
        case Tool::Delete: stroke("M6 6l12 12M18 6L6 18", 2.4f); break;
        case Tool::Mute:
            stroke("M3 9h4l5-4v14l-5-4H3z", 2.0f, false);
            stroke("M16 9l5 6M21 9l-5 6", 2.0f, false);
            break;
        case Tool::Slice:
            stroke("M12 3v18", 2.0f);
            stroke("M3 12h6M15 12h6", 2.0f);
            break;
        case Tool::Select:
        {
            juce::Path p;
            p.addRectangle(4.0f, 4.0f, 16.0f, 16.0f);
            p.applyTransform(toBox);
            juce::Path dashed;
            const float dashes[] = { 3.0f * size / 24.0f, 3.0f * size / 24.0f };
            juce::PathStrokeType(2.0f * size / 24.0f).createDashedStroke(dashed, p, dashes, 2);
            g.fillPath(dashed);
            break;
        }
        case Tool::Zoom:
        {
            juce::Path p;
            p.addEllipse(4.0f, 4.0f, 12.0f, 12.0f);
            p.applyTransform(toBox);
            g.strokePath(p, juce::PathStrokeType(2.2f * size / 24.0f));
            stroke("M15 15l6 6", 2.2f);
            break;
        }
        case Tool::Playback:
        {
            juce::Path p;
            p.addTriangle(6.0f, 4.0f, 20.0f, 12.0f, 6.0f, 20.0f);
            fill(p);
            break;
        }
        case Tool::Interpolate:
        case Tool::Count:
            break;
    }
}

constexpr int kButtonH = 26;
constexpr int kIconW = 24;
constexpr float kPadX = 7.0f;

} // namespace

class Toolbar::IconButton final : public juce::Button
{
public:
    IconButton(ClavionEditor& e, Tool t) : juce::Button(toolName(t)), ed_(e), tool_(t)
    {
        setWantsKeyboardFocus(false);
        onClick = [this] { ed_.setTool(tool_); };
    }

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        const bool active = ed_.tool == tool_;
        const auto r = getLocalBounds().toFloat();
        const auto state = active ? theme::ButtonState::Active
                                  : (over || down ? theme::ButtonState::Hover : theme::ButtonState::Idle);
        theme::drawSkewButton(g, r, state);
        const auto fg = active ? theme::onChrome : (over ? juce::Colours::white : theme::text);
        drawToolIcon(g, tool_, r.translated(0.0f, down ? 0.5f : 0.0f), fg);
    }

private:
    ClavionEditor& ed_;
    Tool tool_;
};

Toolbar::Toolbar(ClavionEditor& e) : ed_(e)
{
    static constexpr struct { Tool t; const char* key; } kTools[] = {
        { Tool::Draw, "P" }, { Tool::Paint, "B" }, { Tool::PaintDrum, "N" }, { Tool::Delete, "D" }, { Tool::Mute, "T" },
        { Tool::Slice, "C" }, { Tool::Select, "E" }, { Tool::Zoom, "Z" }, { Tool::Playback, "Y" },
    };
    for (const auto& t : kTools)
    {
        auto* b = tools_.add(new IconButton(ed_, t.t));
        b->setTooltip(juce::String(toolName(t.t)) + " (" + t.key + ")");
        addAndMakeVisible(b);
    }

    for (auto* b : { &menu_, &toolsMenu_, &snap_, &scale_, &color_, &porta_, &slide_, &piano_, &octDown_, &octUp_,
                     &output_, &layout_, static_cast<juce::TextButton*>(&dragMidi_), &undo_, &redo_ })
    {
        b->setWantsKeyboardFocus(false);
        addAndMakeVisible(b);
    }
    menu_.getProperties().set(theme::prop::logo, true);
    octDown_.setButtonText(juce::String::fromUTF8("\xe2\x88\x92")); // minus sign
    snap_.getProperties().set(theme::prop::label, "Snap");
    scale_.getProperties().set(theme::prop::label, "Scale");
    output_.getProperties().set(theme::prop::label, "Out");
    layout_.getProperties().set(theme::prop::label, "Keys");
    porta_.setClickingTogglesState(true);
    slide_.setClickingTogglesState(true);
    piano_.setClickingTogglesState(true);

    menu_.onClick = [this] { ed_.showMainMenu(&menu_); };
    toolsMenu_.onClick = [this] { ed_.showMainMenu(&toolsMenu_); };
    snap_.onClick = [this] { ed_.showSnapMenu(&snap_); };
    scale_.onClick = [this] { ed_.showScaleMenu(&scale_); };
    color_.onClick = [this] { ed_.showColorMenu(&color_); };
    output_.onClick = [this] { ed_.showOutputMenu(&output_); };
    layout_.onClick = [this] {
        juce::PopupMenu m;
        for (int i = 0; i <= static_cast<int>(clv::KeyboardLayout::Qwertz); ++i)
            m.addItem(i + 1, clv::layoutName(static_cast<clv::KeyboardLayout>(i)), true,
                      static_cast<int>(ed_.proc.doc().keyboardLayout) == i);
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&layout_), [this](int r) {
            if (r > 0)
                ed_.proc.changeSettings([r](clv::PluginState& s) { s.keyboardLayout = static_cast<clv::KeyboardLayout>(r - 1); });
        });
    };
    porta_.onClick = [this] { ed_.runAction(clv::Action::TogglePorta); };
    slide_.onClick = [this] { ed_.runAction(clv::Action::ToggleSlide); };
    piano_.onClick = [this] { ed_.runAction(clv::Action::ToggleTypingPiano); };
    octDown_.onClick = [this] { ed_.pianoOctave = std::max(-4, ed_.pianoOctave - 1); ed_.documentChanged(); };
    octUp_.onClick = [this] { ed_.pianoOctave = std::min(4, ed_.pianoOctave + 1); ed_.documentChanged(); };
    dragMidi_.setTooltip("Drag the pattern to a Live clip slot or the desktop as a .mid file");
    dragMidi_.onDragOut = [this] { ed_.dragMidiOut(); };
    undo_.onClick = [this] { ed_.runAction(clv::Action::Undo); };
    redo_.onClick = [this] { ed_.runAction(clv::Action::Redo); };
    refresh();
}

Toolbar::~Toolbar() = default;

void Toolbar::refresh()
{
    const auto& doc = ed_.proc.doc();
    juce::String snapName = "Snap";
    for (const auto& m : clv::snapModes())
        if (m.mode == doc.globalSnap)
            snapName = m.name;
    snap_.setButtonText(snapName);

    const auto& sc = doc.scale;
    const bool scaleShown = sc.type != 0 && (sc.shading != 0 || sc.snapNotes || sc.snapInput);
    scale_.setButtonText(! scaleShown ? juce::String("off")
                                      : juce::String(clv::pitchClassName(sc.root)) + " " + clv::scaleTypes()[sc.type].name
                                            + (sc.snapNotes ? " *" : ""));
    color_.setButtonText("Col " + juce::String(ed_.currentColor + 1));
    color_.getProperties().set(theme::prop::swatch,
                               static_cast<juce::int64>(theme::noteColour(ed_.currentColor).getARGB()));
    porta_.setToggleState(ed_.portaToggle, juce::dontSendNotification);
    slide_.setToggleState(ed_.slideToggle, juce::dontSendNotification);
    piano_.setToggleState(ed_.typingPiano, juce::dontSendNotification);
    piano_.setButtonText(ed_.typingPiano ? "Piano C" + juce::String(4 + ed_.pianoOctave) : "Typing piano");
    output_.setButtonText(doc.outputMode == clv::OutputMode::Mpe ? juce::String("MPE")
                          : (doc.outputMode == clv::OutputMode::MonoBend ? "Mono ch " : "ch ")
                                + juce::String(doc.midiChannel + 1));
    output_.setTooltip(doc.outputMode == clv::OutputMode::Plain ? "MIDI output: plain, slides are silent"
                       : "MIDI output, pitch bend range " + juce::String(doc.mpeBendRange) + " semitones");
    const auto chosen = doc.keyboardLayout;
    const auto lay = ed_.layout();
    const char* shortName = lay == clv::KeyboardLayout::Qwertz ? "QWERTZ"
                          : (lay == clv::KeyboardLayout::Qwerty ? "QWERTY" : "AZERTY");
    layout_.setButtonText(juce::String(shortName) + (chosen == clv::KeyboardLayout::Auto ? "*" : ""));
    layout_.setTooltip(juce::String("Keyboard layout: ") + clv::layoutName(lay)
                       + (chosen == clv::KeyboardLayout::Auto ? " (detected)" : " (forced)"));
    undo_.setEnabled(ed_.proc.history().canUndo());
    redo_.setEnabled(ed_.proc.history().canRedo());
    undo_.setTooltip("Undo " + juce::String(ed_.proc.history().undoName()));
    redo_.setTooltip("Redo " + juce::String(ed_.proc.history().redoName()));
    resized();
    repaint();
}

void Toolbar::paint(juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff16171a), 0.0f, 0.0f, theme::panel, 0.0f, r.getBottom(), false));
    g.fillRect(r);
    g.setColour(theme::line);
    g.fillRect(r.removeFromBottom(1.0f));
}

void Toolbar::resized()
{
    auto r = getLocalBounds().withTrimmedBottom(1).reduced(10, 0);
    const int cy = r.getCentreY();
    const auto f = theme::ui(10.0f, theme::Weight::SemiBold, 0.05f);
    const auto widthOf = [&](juce::TextButton& b) {
        const auto label = b.getProperties()[theme::prop::label].toString().toUpperCase();
        const float extra = b.getProperties().contains(theme::prop::swatch) ? 14.0f : 0.0f;
        return theme::buttonWidth(f, b.getButtonText().toUpperCase(), kPadX, kButtonH, &f, label, extra);
    };
    const auto place = [&](juce::Component& c, int w, int gap = 3, int h = kButtonH) {
        c.setBounds(r.getX(), cy - h / 2, w, h);
        r.removeFromLeft(w + gap);
    };

    const int logoW = static_cast<int>(std::ceil(theme::textWidth(theme::gothic(24.0f), menu_.getButtonText()) + 20.0f
                                                 + theme::slant(30.0f) * 0.5f));
    place(menu_, logoW, 6, 30);
    place(toolsMenu_, widthOf(toolsMenu_), 8);
    for (auto* b : tools_)
        place(*b, kIconW, b == tools_.getLast() ? 8 : 3);
    place(snap_, widthOf(snap_));
    place(scale_, widthOf(scale_));
    place(color_, widthOf(color_));
    place(porta_, widthOf(porta_));
    place(slide_, widthOf(slide_), 8);
    place(piano_, widthOf(piano_));
    place(octDown_, kIconW);
    place(octUp_, kIconW, 6);

    auto right = r;
    const auto placeRight = [&](juce::TextButton& c) {
        const int w = widthOf(c);
        c.setVisible(right.getWidth() >= w);
        c.setBounds(right.getRight() - w, cy - kButtonH / 2, w, kButtonH);
        right.removeFromRight(w + 3);
    };
    placeRight(redo_);
    placeRight(undo_);
    placeRight(dragMidi_);
    placeRight(layout_);
    placeRight(output_);
}

} // namespace ui
