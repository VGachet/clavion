// SPDX-License-Identifier: GPL-3.0-or-later
#include "Toolbar.h"

#include "../PluginEditor.h"
#include "clavion/model/Scale.h"

namespace ui {

namespace {

void drawToolIcon(juce::Graphics& g, Tool t, juce::Rectangle<float> r, juce::Colour c)
{
    g.setColour(c);
    const float s = r.getWidth();
    const auto p = [&](float fx, float fy) { return juce::Point<float>(r.getX() + fx * s, r.getY() + fy * s); };
    juce::Path path;
    switch (t)
    {
        case Tool::Draw:
            path.startNewSubPath(p(0.2f, 0.8f));
            path.lineTo(p(0.3f, 0.55f));
            path.lineTo(p(0.7f, 0.15f));
            path.lineTo(p(0.85f, 0.3f));
            path.lineTo(p(0.45f, 0.7f));
            path.closeSubPath();
            g.strokePath(path, juce::PathStrokeType(1.6f));
            break;
        case Tool::Paint:
            g.fillEllipse(juce::Rectangle<float>(p(0.15f, 0.55f), p(0.45f, 0.85f)));
            g.drawLine(juce::Line<float>(p(0.38f, 0.6f), p(0.85f, 0.15f)), 2.2f);
            break;
        case Tool::PaintDrum:
            for (int i = 0; i < 4; ++i)
                g.fillRect(juce::Rectangle<float>(p(0.15f + 0.19f * static_cast<float>(i), (i % 2) ? 0.35f : 0.55f),
                                                  p(0.29f + 0.19f * static_cast<float>(i), (i % 2) ? 0.5f : 0.7f)));
            break;
        case Tool::Delete:
            g.drawLine(juce::Line<float>(p(0.25f, 0.25f), p(0.75f, 0.75f)), 2.2f);
            g.drawLine(juce::Line<float>(p(0.75f, 0.25f), p(0.25f, 0.75f)), 2.2f);
            break;
        case Tool::Mute:
            path.startNewSubPath(p(0.15f, 0.4f));
            path.lineTo(p(0.3f, 0.4f));
            path.lineTo(p(0.5f, 0.2f));
            path.lineTo(p(0.5f, 0.8f));
            path.lineTo(p(0.3f, 0.6f));
            path.lineTo(p(0.15f, 0.6f));
            path.closeSubPath();
            g.fillPath(path);
            g.drawLine(juce::Line<float>(p(0.6f, 0.35f), p(0.85f, 0.65f)), 1.8f);
            g.drawLine(juce::Line<float>(p(0.85f, 0.35f), p(0.6f, 0.65f)), 1.8f);
            break;
        case Tool::Slice:
        {
            const float dashes[] = { 3.0f, 2.0f };
            g.drawDashedLine(juce::Line<float>(p(0.5f, 0.1f), p(0.5f, 0.9f)), dashes, 2, 1.8f);
            g.fillRect(juce::Rectangle<float>(p(0.15f, 0.42f), p(0.45f, 0.58f)));
            g.fillRect(juce::Rectangle<float>(p(0.55f, 0.42f), p(0.85f, 0.58f)));
            break;
        }
        case Tool::Select:
        {
            const float dashes[] = { 2.5f, 2.0f };
            const auto rr = juce::Rectangle<float>(p(0.18f, 0.22f), p(0.82f, 0.78f));
            g.drawDashedLine({ rr.getTopLeft(), rr.getTopRight() }, dashes, 2, 1.4f);
            g.drawDashedLine({ rr.getTopRight(), rr.getBottomRight() }, dashes, 2, 1.4f);
            g.drawDashedLine({ rr.getBottomRight(), rr.getBottomLeft() }, dashes, 2, 1.4f);
            g.drawDashedLine({ rr.getBottomLeft(), rr.getTopLeft() }, dashes, 2, 1.4f);
            break;
        }
        case Tool::Zoom:
            g.drawEllipse(juce::Rectangle<float>(p(0.15f, 0.15f), p(0.62f, 0.62f)), 1.8f);
            g.drawLine(juce::Line<float>(p(0.58f, 0.58f), p(0.85f, 0.85f)), 2.4f);
            break;
        case Tool::Playback:
            path.addTriangle(p(0.3f, 0.2f), p(0.3f, 0.8f), p(0.8f, 0.5f));
            g.fillPath(path);
            break;
        case Tool::Interpolate:
        case Tool::Count:
            break;
    }
}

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
        auto r = getLocalBounds().toFloat().reduced(1.5f);
        g.setColour(active ? theme::accent.withAlpha(0.28f) : (over ? theme::panelLight : theme::panel));
        g.fillRoundedRectangle(r, 4.0f);
        if (active)
        {
            g.setColour(theme::accent);
            g.drawRoundedRectangle(r, 4.0f, 1.2f);
        }
        const float s = std::min(r.getWidth(), r.getHeight()) - 8.0f;
        drawToolIcon(g, tool_, r.withSizeKeepingCentre(s, s).translated(0.0f, down ? 1.0f : 0.0f),
                     active ? theme::accent : theme::text);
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
    snap_.setButtonText("Snap: " + snapName);

    const auto& sc = doc.scale;
    const bool scaleShown = sc.type != 0 && (sc.shading != 0 || sc.snapNotes || sc.snapInput);
    scale_.setButtonText(! scaleShown ? juce::String("Scale: off")
                                      : juce::String(clv::pitchClassName(sc.root)) + " " + clv::scaleTypes()[sc.type].name
                                            + (sc.snapNotes ? " *" : ""));
    color_.setButtonText("Col " + juce::String(ed_.currentColor + 1));
    color_.setColour(juce::TextButton::buttonColourId, theme::noteColour(ed_.currentColor).darker(0.3f));
    porta_.setToggleState(ed_.portaToggle, juce::dontSendNotification);
    slide_.setToggleState(ed_.slideToggle, juce::dontSendNotification);
    piano_.setToggleState(ed_.typingPiano, juce::dontSendNotification);
    piano_.setButtonText(ed_.typingPiano ? "Piano C" + juce::String(4 + ed_.pianoOctave) : "Typing piano");
    output_.setButtonText(doc.outputMode == clv::OutputMode::Mpe ? juce::String("Out: MPE")
                          : (doc.outputMode == clv::OutputMode::MonoBend ? "Mono " : "Out: ch ")
                                + juce::String(doc.midiChannel + 1));
    output_.setTooltip(doc.outputMode == clv::OutputMode::Plain ? "MIDI output: plain, slides are silent"
                       : "MIDI output, pitch bend range " + juce::String(doc.mpeBendRange) + " semitones");
    const auto chosen = doc.keyboardLayout;
    const auto lay = ed_.layout();
    const char* shortName = lay == clv::KeyboardLayout::Qwertz ? "QWERTZ"
                          : (lay == clv::KeyboardLayout::Qwerty ? "QWERTY" : "AZERTY");
    layout_.setButtonText(juce::String("Keys: ") + shortName + (chosen == clv::KeyboardLayout::Auto ? "*" : ""));
    layout_.setTooltip(juce::String("Keyboard layout: ") + clv::layoutName(lay)
                       + (chosen == clv::KeyboardLayout::Auto ? " (detected)" : " (forced)"));
    undo_.setEnabled(ed_.proc.history().canUndo());
    redo_.setEnabled(ed_.proc.history().canRedo());
    undo_.setTooltip("Undo " + juce::String(ed_.proc.history().undoName()));
    redo_.setTooltip("Redo " + juce::String(ed_.proc.history().redoName()));
    repaint();
}

void Toolbar::paint(juce::Graphics& g)
{
    g.fillAll(theme::panel);
    g.setColour(theme::border);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));
}

void Toolbar::resized()
{
    auto r = getLocalBounds().reduced(4, 3);
    const int h = r.getHeight();
    const auto place = [&](juce::Component& c, int w, int gap = 3) {
        c.setBounds(r.removeFromLeft(w));
        r.removeFromLeft(gap);
    };
    place(menu_, 62);
    place(toolsMenu_, 48, 8);
    for (auto* b : tools_)
        place(*b, h - 4, 2);
    r.removeFromLeft(6);
    place(snap_, 104);
    place(scale_, 112);
    place(color_, 50, 6);
    place(porta_, 44);
    place(slide_, 42, 6);
    place(piano_, 92, 1);
    place(octDown_, 22, 1);
    place(octUp_, 22, 6);

    auto right = r;
    const auto placeRight = [&](juce::Component& c, int w) {
        c.setVisible(right.getWidth() >= w);
        c.setBounds(right.removeFromRight(w));
        right.removeFromRight(3);
    };
    placeRight(redo_, 46);
    placeRight(undo_, 46);
    placeRight(dragMidi_, 70);
    placeRight(layout_, 104);
    placeRight(output_, 72);
}

} // namespace ui
