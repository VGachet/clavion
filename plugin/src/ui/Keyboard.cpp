// SPDX-License-Identifier: GPL-3.0-or-later
#include "Keyboard.h"

#include "../PluginEditor.h"
#include "clavion/model/Scale.h"

namespace ui {

void Keyboard::paint(juce::Graphics& g)
{
    const auto& v = ed_.view;
    const auto& scale = ed_.proc.doc().scale;
    const float w = static_cast<float>(getWidth()) - 1.0f; // right border
    const int lo = std::max(0, v.yToKey(static_cast<float>(getHeight())));
    const int hi = std::min(clv::kMaxKey, v.yToKey(0.0f));
    const auto layout = ed_.layout();
    const float blackW = std::round(w * 46.0f / 75.0f);

    // key.white: horizontal chrome
    juce::ColourGradient white(juce::Colour(0xff8d939b), 0.0f, 0.0f, juce::Colour(0xffc3c8ce), w, 0.0f, false);
    white.addColour(0.16, juce::Colour(0xffe6e9ec));
    white.addColour(0.60, juce::Colour(0xfff7f8f9));

    g.fillAll(theme::window);
    for (int k = lo; k <= hi; ++k)
    {
        const float y = v.keyToY(k);
        const bool black = theme::isBlackKey(k);
        const auto row = juce::Rectangle<float>(0.0f, y, w, v.keyHeight);

        g.setGradientFill(white);
        g.fillRect(row);
        g.setColour(juce::Colour(0xff6e747c));
        g.fillRect(row.withTop(row.getBottom() - 1.0f));

        if (black)
        {
            const auto bk = row.withWidth(blackW - 1.0f);
            g.setGradientFill(juce::ColourGradient::vertical(juce::Colour(0xff34363b), bk.getY(), juce::Colours::black,
                                                             bk.getBottom()));
            g.fillRect(bk);
            g.setColour(theme::lineStrong);
            g.fillRect(juce::Rectangle<float>(bk.getRight(), y, 1.0f, v.keyHeight));
        }

        auto shade = juce::Colours::transparentBlack;
        if (scale.type != 0 && scale.shading == 2 && ! clv::inScale(k, scale.root, scale.type))
            shade = juce::Colours::black.withAlpha(0.45f);
        if (k > clv::kMaxMidiKey)
            shade = juce::Colours::black.withAlpha(0.6f);
        if (k == playing_)
            shade = theme::selected.withAlpha(0.55f);
        if (! shade.isTransparent())
        {
            g.setColour(shade);
            g.fillRect(black ? row.withWidth(blackW) : row);
        }

        const bool isC = k % 12 == 0;
        const bool isRoot = scale.type != 0 && k % 12 == scale.root;
        if (! black && (isC || (ed_.keyLabels && v.keyHeight >= 12.0f)) && v.keyHeight >= 9.0f)
        {
            g.setColour(isC || isRoot ? juce::Colours::black : theme::line);
            g.setFont(theme::ui(std::min(8.5f, v.keyHeight - 3.0f), isC || isRoot ? theme::Weight::Bold : theme::Weight::SemiBold));
            g.drawText(clv::keyName(k), row.withTrimmedRight(5.0f), juce::Justification::centredRight, false);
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
                    const auto f = theme::ui(std::min(9.0f, v.keyHeight - 3.0f), theme::Weight::Bold);
                    const float bw = theme::textWidth(f, label) + 8.0f + theme::slant(v.keyHeight - 2.0f);
                    const auto badge = juce::Rectangle<float>(blackW - bw - 3.0f, y + 1.0f, bw, v.keyHeight - 2.0f);
                    const auto body = theme::skewedRect(badge);
                    g.setGradientFill(theme::chromeActive(badge));
                    g.fillPath(body);
                    g.setColour(juce::Colours::white);
                    g.strokePath(body, juce::PathStrokeType(1.0f));
                    g.setColour(theme::onChrome);
                    g.setFont(f);
                    g.drawText(label, badge, juce::Justification::centred, false);
                }
            }
        }
    }
    g.setColour(theme::line);
    g.fillRect(juce::Rectangle<float>(w, 0.0f, 1.0f, static_cast<float>(getHeight())));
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
