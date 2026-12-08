// SPDX-License-Identifier: GPL-3.0-or-later
#include "Keyboard.h"

#include "../PluginEditor.h"
#include "clavion/model/Scale.h"

namespace ui {

void Keyboard::paint(juce::Graphics& g)
{
    const auto& v = ed_.view;
    const auto& scale = ed_.proc.doc().scale;
    const float w = static_cast<float>(getWidth());
    const int lo = std::max(0, v.yToKey(static_cast<float>(getHeight())));
    const int hi = std::min(clv::kMaxKey, v.yToKey(0.0f));
    const auto layout = ed_.layout();

    g.fillAll(theme::background);
    for (int k = lo; k <= hi; ++k)
    {
        const float y = v.keyToY(k);
        const bool black = theme::isBlackKey(k);
        auto row = juce::Rectangle<float>(0.0f, y, w, v.keyHeight);

        juce::Colour c = black ? juce::Colour(0xff15181b) : juce::Colour(0xffe9edf0);
        if (scale.type != 0 && scale.shading == 2 && ! clv::inScale(k, scale.root, scale.type))
            c = c.interpolatedWith(theme::background, 0.55f);
        if (k > clv::kMaxMidiKey)
            c = c.withMultipliedAlpha(0.4f);
        if (k == playing_)
            c = theme::accent;
        g.setColour(c);
        g.fillRect(black ? row.withWidth(w * 0.62f) : row);
        if (black)
        {
            g.setColour(juce::Colour(0xffe9edf0));
            g.fillRect(row.withTrimmedLeft(w * 0.62f));
        }
        g.setColour(juce::Colour(0x40000000));
        g.drawHorizontalLine(static_cast<int>(y + v.keyHeight), 0.0f, w);

        const bool isC = k % 12 == 0;
        const bool isRoot = scale.type != 0 && k % 12 == scale.root;
        if ((isC || (ed_.keyLabels && v.keyHeight >= 12.0f)) && v.keyHeight >= 9.0f)
        {
            g.setColour(isRoot ? theme::accent.darker(0.5f) : juce::Colour(0xff4a545c));
            g.setFont(theme::font(std::min(11.0f, v.keyHeight - 2.0f), isC));
            if (isC || ! black)
                g.drawText(clv::keyName(k), row.withTrimmedRight(4.0f), juce::Justification::centredRight, false);
        }

        if (ed_.typingPiano)
        {
            const int offset = k - (48 + 12 * ed_.pianoOctave);
            const auto keys = clv::typingPianoKeysFor(offset);
            if (! keys.empty() && v.keyHeight >= 9.0f)
            {
                // Two physical keys can play the same note (end of the bottom
                // row, start of the top row): show both, top row first.
                using K = clv::PhysicalKey;
                const auto topRow = [](K pk) {
                    return (pk >= K::Digit0 && pk <= K::Digit9) || pk == K::Minus || pk == K::Equal || pk == K::BracketLeft
                        || pk == K::BracketRight || pk == K::KeyQ || pk == K::KeyW || pk == K::KeyE || pk == K::KeyR
                        || pk == K::KeyT || pk == K::KeyY || pk == K::KeyU || pk == K::KeyI || pk == K::KeyO || pk == K::KeyP;
                };
                auto ordered = keys;
                std::stable_partition(ordered.begin(), ordered.end(), topRow);
                juce::String label;
                for (auto pk : ordered)
                    if (const auto ch = clv::layoutChar(layout, pk); ch != 0)
                        label += juce::String(clv::toUtf8(ch)).toUpperCase();
                if (label.isNotEmpty())
                {
                    const float bw = 13.0f * static_cast<float>(label.length()) + 2.0f;
                    auto badge = juce::Rectangle<float>(w * 0.62f - bw - 2.0f, y + 1.0f, bw, v.keyHeight - 2.0f);
                    g.setColour(theme::accent2.withAlpha(0.9f));
                    g.fillRoundedRectangle(badge, 2.0f);
                    g.setColour(juce::Colours::black);
                    g.setFont(theme::font(std::min(11.0f, v.keyHeight - 3.0f), true));
                    g.drawText(label, badge, juce::Justification::centred, false);
                }
            }
        }
    }
    g.setColour(theme::border);
    g.drawVerticalLine(getWidth() - 1, 0.0f, static_cast<float>(getHeight()));
}

void Keyboard::mouseDown(const juce::MouseEvent& e)
{
    const int key = ed_.view.yToKey(e.position.y);
    if (e.mods.isMiddleButtonDown())
    {
        zooming_ = true;
        zoomStartHeight_ = ed_.view.keyHeight;
        zoomKey_ = key;
        return;
    }
    if (e.mods.isCommandDown())
    {
        rangeStart_ = key;
        ed_.select(clv::selectKeyRange(ed_.proc.doc().pattern, key, key), e.mods.isShiftDown());
        return;
    }
    if (e.mods.isPopupMenu())
        return;

    playing_ = key;
    ed_.proc.auditionNoteOn(key, ed_.brush.velocity);
    ed_.setStatus(juce::String(clv::keyName(key)));
    repaint();
}

void Keyboard::mouseDrag(const juce::MouseEvent& e)
{
    const int key = std::clamp(ed_.view.yToKey(e.position.y), 0, clv::kMaxKey);
    if (zooming_)
    {
        const float factor = std::pow(1.01f, static_cast<float>(-e.getDistanceFromDragStartY()));
        const float anchorY = ed_.view.keyToY(zoomKey_);
        ed_.view.keyHeight = std::clamp(zoomStartHeight_ * factor, 5.0f, 40.0f);
        ed_.view.topKey = static_cast<float>(zoomKey_) + anchorY / ed_.view.keyHeight;
        ed_.viewChanged();
        return;
    }
    if (rangeStart_ >= 0)
    {
        ed_.select(clv::selectKeyRange(ed_.proc.doc().pattern, std::min(rangeStart_, key), std::max(rangeStart_, key)),
                   e.mods.isShiftDown());
        return;
    }
    if (playing_ >= 0 && key != playing_)
    {
        ed_.proc.auditionNoteOff(playing_);
        playing_ = key;
        ed_.proc.auditionNoteOn(key, ed_.brush.velocity);
        repaint();
    }
}

void Keyboard::mouseUp(const juce::MouseEvent&)
{
    if (playing_ >= 0)
        ed_.proc.auditionNoteOff(playing_);
    playing_ = -1;
    rangeStart_ = -1;
    zooming_ = false;
    repaint();
}

void Keyboard::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& w)
{
    ed_.view.topKey += w.deltaY * 12.0f;
    ed_.viewChanged();
}

} // namespace ui
