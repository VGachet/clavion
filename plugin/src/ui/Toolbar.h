// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "View.h"

#include <juce_gui_basics/juce_gui_basics.h>

class ClavionEditor;

namespace ui {

/** Top bar: menu, tools, snap, scale, colour, porta/slide, typing piano,
    output mode, layout and MIDI drag (SPEC PR-TB). */
class Toolbar final : public juce::Component
{
public:
    explicit Toolbar(ClavionEditor& e);
    ~Toolbar() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void refresh();

private:
    class IconButton;
    class DragButton final : public juce::TextButton
    {
    public:
        DragButton() : juce::TextButton("Drag MIDI") {}
        std::function<void()> onDragOut;
        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (! started_ && e.getDistanceFromDragStart() > 4 && onDragOut)
            {
                started_ = true;
                onDragOut();
            }
        }
        void mouseUp(const juce::MouseEvent& e) override
        {
            started_ = false;
            juce::TextButton::mouseUp(e);
        }

    private:
        bool started_ = false;
    };

    ClavionEditor& ed_;
    juce::OwnedArray<IconButton> tools_;
    juce::TextButton menu_ { "Clavion" }, toolsMenu_ { "Tools" }, snap_, scale_, color_, porta_ { "Porta" },
        slide_ { "Slide" }, piano_ { "Typing piano" }, octDown_ { "-" }, octUp_ { "+" }, output_, layout_,
        undo_ { "Undo" }, redo_ { "Redo" };
    DragButton dragMidi_;
};

} // namespace ui
