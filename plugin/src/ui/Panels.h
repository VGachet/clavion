// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/edit/EditOps.h"
#include "clavion/tools/Tools.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

class ClavionEditor;

namespace ui {

/** Floating tool dialog inside the editor, with live preview: every change
    re-runs the tool on the document as it was when the dialog opened
    (SPEC Q-1, C-1, A-1, SR-1, FL-1, PROP-8). Accept = one undo step. */
class ToolPanel : public juce::Component
{
public:
    ToolPanel(ClavionEditor& e, juce::String title);
    ~ToolPanel() override;

    /** Opens the gesture and runs the first preview. */
    void start();
    void accept();
    void cancel();

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;

    const juce::String title;

protected:
    /** Applies the tool to `p` (a copy of the document at open time). */
    virtual clv::Ids run(clv::Pattern& p, const clv::Ids& targets) = 0;
    virtual void resetParams() {}
    virtual bool showsTargetCount() const { return true; }
    /** Called after the change was committed. */
    virtual void accepted() {}

    void preview();
    void addKnob(const juce::String& name, double min, double max, double step, float& value,
                 std::function<juce::String(double)> format = {}, bool bipolar = false);
    void addIntKnob(const juce::String& name, int min, int max, int& value, std::function<juce::String(double)> format = {});
    void addCombo(const juce::String& name, const juce::StringArray& items, int& index, int width = 170);
    void addToggle(const juce::String& name, bool& value);
    void addSection(const juce::String& name);
    void syncControls();

    ClavionEditor& ed_;
    clv::Ids targets_;
    clv::Ids result_;

private:
    struct Item
    {
        std::unique_ptr<juce::Component> control;
        std::unique_ptr<juce::Label> label;
        int width = 70, height = 86;
        bool lineBreak = false;
        int kind = 0; // 0 section, 1 knob, 2 combo, 3 toggle
        std::function<void()> sync;
    };
    std::vector<Item> items_;
    juce::TextButton accept_ { "Accept" }, reset_ { "Reset" }, cancel_ { "Cancel" };
    juce::ComponentDragger dragger_;
    bool started_ = false, finished_ = false;
};

std::unique_ptr<ToolPanel> makeQuantizePanel(ClavionEditor&);
std::unique_ptr<ToolPanel> makeChopPanel(ClavionEditor&);
std::unique_ptr<ToolPanel> makeArpPanel(ClavionEditor&);
std::unique_ptr<ToolPanel> makeStrumPanel(ClavionEditor&);
std::unique_ptr<ToolPanel> makeFlipPanel(ClavionEditor&);
std::unique_ptr<ToolPanel> makeNotePropsPanel(ClavionEditor&, clv::NoteId id);

} // namespace ui
