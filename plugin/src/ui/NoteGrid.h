// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/edit/EditOps.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <set>

class ClavionEditor;

namespace ui {

/** The note area: every tool, click and modifier of SPEC §2 and §5. */
class NoteGrid final : public juce::Component
{
public:
    explicit NoteGrid(ClavionEditor& e) : ed_(e) {}

    void paint(juce::Graphics&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify(const juce::MouseEvent&, float scaleFactor) override;

    /** Cancels the gesture in progress (Escape). */
    bool cancelGesture();

    /** Hit test: topmost note under a point (selected notes first). */
    const clv::Note* noteAt(juce::Point<float> p) const;

private:
    enum class Gesture
    {
        None, Move, Clone, Resize, ResizeLeft, StretchSelection, NewNote, NewNoteStretch,
        Paint, PaintDrum, Delete, Mute, SliceLine, RectSelect, ZoomRect, Pan, Audition, Scrub
    };

    juce::Rectangle<float> noteRect(const clv::Note& n) const;
    bool nearRightEdge(const clv::Note& n, juce::Point<float> p) const;
    bool nearLeftEdge(const clv::Note& n, juce::Point<float> p) const;
    void startMoveLike(Gesture g, const clv::Note& anchor, const juce::MouseEvent& e);
    void updateGesture(const juce::MouseEvent& e);
    void collectUnder(juce::Point<float> p);
    void paintStep(const juce::MouseEvent& e);
    void updateScrub(double tick);
    void stopAudition();

    ClavionEditor& ed_;
    Gesture gesture_ = Gesture::None;
    juce::Point<float> downPos_;
    double downTick_ = 0.0;
    int downKey_ = 0;
    clv::Note anchor_;
    clv::Ids ids_;                           // notes the gesture acts on
    std::vector<clv::Note> baseNotes_;       // their state at mouse-down
    std::set<clv::NoteId> collected_;        // delete / mute sweeps
    std::vector<std::pair<clv::Tick, int>> painted_;
    std::vector<clv::NoteId> rectBase_;      // selection before a rectangle
    bool rectToggle_ = false;
    bool rightButton_ = false;
    int lastAuditionKey_ = -1;
    std::set<int> scrubKeys_;
    double panStartTick_ = 0.0;
    float panStartKey_ = 0.0f;
    clv::NoteId newId_ = clv::kInvalidNoteId;
};

} // namespace ui
