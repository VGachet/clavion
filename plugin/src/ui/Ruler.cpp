// SPDX-License-Identifier: GPL-3.0-or-later
#include "Ruler.h"

#include "../PluginEditor.h"

namespace ui {

void Ruler::paint(juce::Graphics& g)
{
    const auto& v = ed_.view;
    const auto& doc = ed_.proc.doc();
    const float h = static_cast<float>(getHeight());
    const auto bar = clv::ticksPerBar(doc.tsNumerator, doc.tsDenominator);
    const auto beat = clv::kPPQ * 4 / std::max<int>(1, doc.tsDenominator);

    g.fillAll(theme::panel);

    if (selStart >= 0 && selEnd > selStart)
    {
        g.setColour(theme::selection.withAlpha(0.35f));
        g.fillRect(juce::Rectangle<float>(v.tickToX(static_cast<double>(selStart)), 0.0f,
                                          v.tickToX(static_cast<double>(selEnd)) - v.tickToX(static_cast<double>(selStart)), h));
    }

    const auto first = static_cast<clv::Tick>(v.scrollTick) / beat * beat;
    const auto last = static_cast<clv::Tick>(v.xToTickExact(static_cast<float>(getWidth()))) + beat;
    const bool showBeats = static_cast<double>(beat) * v.pxPerTick > 18.0;
    const int barStep = std::max(1, static_cast<int>(std::ceil(40.0 / (static_cast<double>(bar) * v.pxPerTick))));

    for (auto t = first; t <= last; t += beat)
    {
        const float x = v.tickToX(static_cast<double>(t));
        const bool isBar = t % bar == 0;
        if (isBar)
        {
            const auto barIndex = t / bar;
            g.setColour(theme::gridBar);
            g.drawVerticalLine(static_cast<int>(x), h * 0.35f, h);
            if (barIndex % barStep == 0)
            {
                g.setColour(theme::text);
                g.setFont(theme::font(11.0f, true));
                g.drawText(juce::String(barIndex + 1), juce::Rectangle<float>(x + 3.0f, 1.0f, 40.0f, h * 0.6f),
                           juce::Justification::centredLeft, false);
            }
        }
        else if (showBeats)
        {
            g.setColour(theme::gridBeat);
            g.drawVerticalLine(static_cast<int>(x), h * 0.7f, h);
        }
    }

    // Pattern end (loop length): draggable.
    const float endX = v.tickToX(static_cast<double>(doc.pattern.length()));
    juce::Path tri;
    tri.addTriangle(endX - 6.0f, 0.0f, endX + 6.0f, 0.0f, endX, 9.0f);
    g.setColour(theme::accent2);
    g.fillPath(tri);
    g.drawVerticalLine(static_cast<int>(endX), 0.0f, h);

    for (const auto& m : doc.markers)
    {
        const float x = v.tickToX(static_cast<double>(m.time));
        g.setColour(theme::accent);
        g.drawVerticalLine(static_cast<int>(x), 0.0f, h);
        g.setFont(theme::font(10.0f));
        g.drawText(juce::String::fromUTF8(m.name.c_str()), juce::Rectangle<float>(x + 2.0f, h * 0.5f, 120.0f, h * 0.5f),
                   juce::Justification::centredLeft, true);
    }

    const double ph = ed_.playheadTick();
    if (ph >= 0.0)
    {
        const float x = v.tickToX(ph);
        juce::Path p;
        p.addTriangle(x - 5.0f, h - 8.0f, x + 5.0f, h - 8.0f, x, h);
        g.setColour(theme::playhead);
        g.fillPath(p);
    }

    g.setColour(theme::border);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, static_cast<float>(getWidth()));
}

void Ruler::mouseMove(const juce::MouseEvent& e)
{
    const float endX = ed_.view.tickToX(static_cast<double>(ed_.proc.doc().pattern.length()));
    setMouseCursor(std::abs(e.position.x - endX) < 6.0f ? juce::MouseCursor::LeftRightResizeCursor
                                                         : juce::MouseCursor::NormalCursor);
}

void Ruler::mouseDown(const juce::MouseEvent& e)
{
    const auto t = std::max<clv::Tick>(0, ed_.view.xToTick(e.position.x));
    const float endX = ed_.view.tickToX(static_cast<double>(ed_.proc.doc().pattern.length()));

    if (e.mods.isPopupMenu())
    {
        juce::PopupMenu m;
        m.addItem(1, "Add marker here");
        m.addItem(2, "Set pattern end here");
        m.addItem(3, "Insert space (time selection)", selEnd > selStart);
        m.addItem(4, "Delete space (time selection)", selEnd > selStart);
        m.addItem(5, "Remove markers");
        const auto snapped = ed_.snapNearest(t, e.mods.isAltDown());
        m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withMousePosition(),
                        [this, snapped](int r) {
                            auto& p = ed_.proc;
                            if (r == 1)
                                p.changeSettings([&](clv::PluginState& s) {
                                    s.markers.push_back({ snapped, "Marker " + std::to_string(s.markers.size() + 1),
                                                         clv::MarkerType::Normal });
                                });
                            else if (r == 2)
                                p.edit("Pattern length", [&](clv::Pattern& pat) {
                                    pat.setLength(std::max<clv::Tick>(clv::Pattern::kMinLength, snapped));
                                });
                            else if (r == 3)
                                p.edit("Insert space", [&](clv::Pattern& pat) { clv::insertSpace(pat, selStart, selEnd - selStart); });
                            else if (r == 4)
                                p.edit("Delete space", [&](clv::Pattern& pat) { clv::deleteSpace(pat, selStart, selEnd - selStart); });
                            else if (r == 5)
                                p.changeSettings([](clv::PluginState& s) { s.markers.clear(); });
                        });
        return;
    }

    if (std::abs(e.position.x - endX) < 6.0f)
    {
        drag_ = Drag::PatternEnd;
        ed_.proc.beginGesture();
        return;
    }

    if (e.mods.isCommandDown())
    {
        drag_ = Drag::TimeSelect;
        anchor_ = ed_.snapNearest(t, e.mods.isAltDown());
        selStart = selEnd = anchor_;
        repaint();
    }
}

void Ruler::mouseDoubleClick(const juce::MouseEvent& e)
{
    drag_ = Drag::TimeSelect;
    anchor_ = ed_.snapFloor(std::max<clv::Tick>(0, ed_.view.xToTick(e.position.x)), e.mods.isAltDown());
    selStart = anchor_;
    selEnd = anchor_ + ed_.snapGridTicks();
    ed_.select(clv::selectTimeRange(ed_.proc.doc().pattern, selStart, selEnd));
    repaint();
}

void Ruler::mouseDrag(const juce::MouseEvent& e)
{
    const auto t = ed_.snapNearest(std::max<clv::Tick>(0, ed_.view.xToTick(e.position.x)), e.mods.isAltDown());
    if (drag_ == Drag::PatternEnd)
    {
        const auto len = std::max<clv::Tick>(clv::Pattern::kMinLength, t);
        ed_.proc.updateGesture([len](clv::Pattern& p) { p.setLength(len); });
        ed_.setStatus("Pattern length: " + juce::String(static_cast<double>(len) / clv::kPPQ, 2) + " beats");
    }
    else if (drag_ == Drag::TimeSelect)
    {
        selStart = std::min(anchor_, t);
        selEnd = std::max(anchor_, t);
        ed_.select(clv::selectTimeRange(ed_.proc.doc().pattern, selStart, selEnd));
        repaint();
    }
}

void Ruler::mouseUp(const juce::MouseEvent&)
{
    if (drag_ == Drag::PatternEnd)
        ed_.proc.commitGesture("Pattern length");
    drag_ = Drag::None;
}

void Ruler::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    ed_.view.zoomAt(std::pow(1.15, static_cast<double>(w.deltaY) * 4.0), e.position.x);
    ed_.viewChanged();
}

} // namespace ui
