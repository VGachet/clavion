// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class ClavionEditor;

namespace ui {

/** Preview keyboard on the left (SPEC PR-WIN-3, M-7, M-13). */
class Keyboard final : public juce::Component
{
public:
    explicit Keyboard(ClavionEditor& e) : ed_(e) {}

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    ClavionEditor& ed_;
    int playing_ = -1;
    int rangeStart_ = -1;
    bool zooming_ = false;
    float zoomStartHeight_ = 0.0f;
    int zoomKey_ = 0;
};

} // namespace ui
