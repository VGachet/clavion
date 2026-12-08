// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Time.h"

#include <juce_gui_basics/juce_gui_basics.h>

class ClavionEditor;

namespace ui {

/** Bar ruler: bar numbers, pattern end, markers, playhead, time selection
    (SPEC M-13, PR-MARK). */
class Ruler final : public juce::Component
{
public:
    explicit Ruler(ClavionEditor& e) : ed_(e) {}

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    /** Time selection shown in the ruler and the grid (-1 = none). */
    clv::Tick selStart = -1, selEnd = -1;

private:
    enum class Drag { None, TimeSelect, PatternEnd };
    Drag drag_ = Drag::None;
    clv::Tick anchor_ = 0;
    ClavionEditor& ed_;
};

} // namespace ui
