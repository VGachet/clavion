// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/edit/EditOps.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <map>

class ClavionEditor;

namespace ui {

/** Event Editor lane for per-note properties (SPEC PROP-1..9, EV-1, EV-3). */
class EventLane final : public juce::Component
{
public:
    explicit EventLane(ClavionEditor& e) : ed_(e) {}

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    float valueAt(float y) const;
    float yFor(float value) const;
    std::vector<const clv::Note*> editableBetween(float x0, float x1) const;
    void apply();

    enum class Mode { None, Freehand, Constant, Line, Reset };
    ClavionEditor& ed_;
    Mode mode_ = Mode::None;
    juce::Point<float> down_, last_;
    float constant_ = 0.0f;
    std::map<clv::NoteId, float> values_;
};

} // namespace ui
