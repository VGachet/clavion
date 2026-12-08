// SPDX-License-Identifier: GPL-3.0-or-later
#include "EventLane.h"

#include "../PluginEditor.h"

namespace ui {

namespace {
constexpr float kPadTop = 20.0f;    // room for the lane tab
constexpr float kPadBottom = 6.0f;  // stems start 6 px above the bottom
constexpr float kHit = 5.0f;
} // namespace

float EventLane::valueAt(float y) const
{
    const float h = static_cast<float>(getHeight()) - kPadTop - kPadBottom;
    return std::clamp(1.0f - (y - kPadTop) / std::max(1.0f, h), 0.0f, 1.0f);
}

float EventLane::yFor(float value) const
{
    const float h = static_cast<float>(getHeight()) - kPadTop - kPadBottom;
    return kPadTop + (1.0f - value) * h;
}

void EventLane::paint(juce::Graphics& g)
{
    const auto& v = ed_.view;
    const auto& doc = ed_.proc.doc();
    const auto& sel = ed_.proc.selection();
    const auto prop = ed_.laneProperty;
    const float w = static_cast<float>(getWidth());
    const float h = static_cast<float>(getHeight());

    g.fillAll(theme::lane);

    // value lines at 25 / 50 / 75 %
    for (float f : { 0.25f, 0.5f, 0.75f })
    {
        g.setColour(f == 0.5f && clv::isBipolar(prop) ? juce::Colour(0x1affffff) : juce::Colour(0x0fffffff));
        g.fillRect(0.0f, std::floor(yFor(f)), w, 1.0f);
    }

    // beats and bars
    const auto bar = clv::ticksPerBar(doc.tsNumerator, doc.tsDenominator);
    const auto beat = clv::kPPQ * 4 / std::max<int>(1, doc.tsDenominator);
    for (auto t = static_cast<clv::Tick>(v.scrollTick) / beat * beat; v.tickToX(static_cast<double>(t)) < w; t += beat)
    {
        g.setColour(t % bar == 0 ? juce::Colour(0x4dc9ced5) : juce::Colour(0x0fffffff));
        g.fillRect(std::floor(v.tickToX(static_cast<double>(t))), 0.0f, 1.0f, h);
    }

    // stems and diamond heads
    const float base = clv::isBipolar(prop) ? yFor(0.5f) : yFor(0.0f);
    const bool hasSel = ! sel.empty();
    const auto drawStem = [&](const clv::Note& n, juce::Colour c) {
        const float x = std::floor(v.tickToX(static_cast<double>(n.start))) + 3.0f;
        const float y = std::round(yFor(clv::getNormalized(n, prop)));
        g.setColour(c);
        g.fillRect(juce::Rectangle<float>(x, std::min(y, base), 1.0f, std::max(1.0f, std::abs(base - y))));
        const auto d = theme::diamond({ x + 0.5f, y }, 6.0f);
        g.fillPath(d);
        g.setColour(juce::Colours::white.withAlpha(c.getFloatAlpha()));
        g.strokePath(d, juce::PathStrokeType(1.0f));
    };
    for (int pass = 0; pass < 2; ++pass)
        for (const auto& n : doc.pattern.notes())
        {
            const bool selected = sel.contains(n.id);
            if (selected != (pass == 1))
                continue;
            const float x = v.tickToX(static_cast<double>(n.start));
            if (x < -8.0f || x > w + 8.0f)
                continue;
            auto c = selected ? theme::selected : theme::noteColour(n.color);
            if (! selected && hasSel)
                c = c.withMultipliedAlpha(0.35f);
            if (n.muted)
                c = c.withMultipliedAlpha(0.35f);
            drawStem(n, c);
        }

    // past the pattern end
    const float endX = std::floor(v.tickToX(static_cast<double>(doc.pattern.length())));
    if (endX < w)
    {
        g.setColour(theme::outOfLoop);
        g.fillRect(juce::Rectangle<float>(std::max(0.0f, endX), 0.0f, w - std::max(0.0f, endX), h));
        g.setColour(theme::text);
        g.fillRect(endX, 0.0f, 1.0f, h);
    }

    if (mode_ == Mode::Line)
    {
        g.setColour(theme::bright);
        g.drawLine(juce::Line<float>(down_, last_), 1.5f);
    }

    // lane tab
    const auto name = juce::String(clv::propertyName(prop));
    const auto f = theme::gothic(16.0f);
    const float tw = theme::textWidth(f, name) + 20.0f + theme::slant(20.0f);
    theme::drawTag(g, { 8.0f, 6.0f, tw, 20.0f }, name, f, theme::lineStrong, juce::Colour(0xffeef0f3));
}

std::vector<const clv::Note*> EventLane::editableBetween(float x0, float x1) const
{
    if (x0 > x1)
        std::swap(x0, x1);
    std::vector<const clv::Note*> out;
    const auto& sel = ed_.proc.selection();
    const auto& notes = ed_.proc.inGesture() ? ed_.proc.gestureBase().notes() : ed_.proc.doc().pattern.notes();
    for (const auto& n : notes)
    {
        if (! sel.empty() && ! sel.contains(n.id))
            continue; // PROP-3: with a selection only selected notes change
        const float x = ed_.view.tickToX(static_cast<double>(n.start));
        if (x >= x0 - kHit && x <= x1 + kHit)
            out.push_back(&n);
    }
    return out;
}

void EventLane::apply()
{
    const auto prop = ed_.laneProperty;
    const auto values = values_;
    ed_.proc.updateGesture([&](clv::Pattern& p) {
        for (const auto& [id, value] : values)
            if (const auto* n = p.find(id))
            {
                auto c = *n;
                clv::setNormalized(c, prop, value);
                p.update(c);
            }
    });
}

void EventLane::mouseDown(const juce::MouseEvent& e)
{
    if (ed_.proc.inGesture())
        return;
    down_ = last_ = e.position;
    values_.clear();

    if (e.mods.isAltDown())
        mode_ = Mode::Reset; // PROP-5
    else if (e.mods.isRightButtonDown())
        mode_ = Mode::Line;  // EV-1
    else if (e.mods.isShiftDown())
        mode_ = Mode::Constant; // PROP-4
    else
        mode_ = Mode::Freehand;

    constant_ = valueAt(e.position.y);
    ed_.proc.beginGesture();
    mouseDrag(e);
}

void EventLane::mouseDrag(const juce::MouseEvent& e)
{
    if (mode_ == Mode::None)
        return;
    const auto prop = ed_.laneProperty;

    switch (mode_)
    {
        case Mode::Freehand:
        {
            // Interpolate between the last and current mouse points.
            for (const auto* n : editableBetween(last_.x, e.position.x))
            {
                const float x = ed_.view.tickToX(static_cast<double>(n->start));
                const float span = e.position.x - last_.x;
                const float t = std::abs(span) < 1.0f ? 1.0f : std::clamp((x - last_.x) / span, 0.0f, 1.0f);
                values_[n->id] = valueAt(last_.y + (e.position.y - last_.y) * t);
            }
            break;
        }
        case Mode::Constant:
            for (const auto* n : editableBetween(last_.x, e.position.x))
                values_[n->id] = constant_;
            break;
        case Mode::Reset:
            for (const auto* n : editableBetween(last_.x, e.position.x))
                values_[n->id] = clv::defaultNormalized(prop);
            break;
        case Mode::Line:
        {
            values_.clear();
            for (const auto* n : editableBetween(down_.x, e.position.x))
            {
                const float x = ed_.view.tickToX(static_cast<double>(n->start));
                const float span = e.position.x - down_.x;
                const float t = std::abs(span) < 1.0f ? 1.0f : std::clamp((x - down_.x) / span, 0.0f, 1.0f);
                values_[n->id] = valueAt(down_.y + (e.position.y - down_.y) * t);
            }
            break;
        }
        case Mode::None: break;
    }

    last_ = e.position;
    apply();
    const float shown = mode_ == Mode::Reset ? clv::defaultNormalized(prop)
                                             : (mode_ == Mode::Constant ? constant_ : valueAt(e.position.y));
    ed_.setStatus(clv::formatProperty(prop, shown));
    repaint();
}

void EventLane::mouseUp(const juce::MouseEvent&)
{
    if (mode_ == Mode::None)
        return;
    mode_ = Mode::None;
    ed_.proc.commitGesture(clv::propertyName(ed_.laneProperty));
    ed_.documentChanged();
}

void EventLane::mouseMove(const juce::MouseEvent& e)
{
    ed_.setStatus(clv::formatProperty(ed_.laneProperty, valueAt(e.position.y)));
}

void EventLane::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (e.mods.isCommandDown())
        ed_.view.zoomAt(std::pow(1.15, static_cast<double>(w.deltaY) * 4.0), e.position.x);
    else
        ed_.view.scrollTick = std::max(0.0, ed_.view.scrollTick - (w.deltaX + w.deltaY) * 400.0 / ed_.view.pxPerTick);
    ed_.viewChanged();
}

} // namespace ui
