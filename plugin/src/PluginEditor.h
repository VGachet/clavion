// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "PluginProcessor.h"
#include "clavion/edit/EditOps.h"
#include "clavion/keys/Keymap.h"
#include "clavion/model/Snap.h"
#include "ui/Theme.h"
#include "ui/View.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <limits>
#include <map>
#include <memory>
#include <set>

namespace ui {
class Toolbar;
class Keyboard;
class Ruler;
class NoteGrid;
class EventLane;
class ToolPanel;
} // namespace ui

class ClavionEditor;
namespace ui {
/** Screenshot mode (Standalone + CLAVION_SCREENSHOT_DIR), see ui/Screenshots.cpp. */
void startScreenshots(ClavionEditor& editor, const juce::File& dir);
} // namespace ui

/** The piano roll window. Owns the view state and the tool state, routes
    keyboard shortcuts (QWERTY / AZERTY by position or by character) and runs
    every menu command. Child components call back into it. */
class ClavionEditor final : public juce::AudioProcessorEditor,
                            public juce::DragAndDropContainer,
                            private juce::ChangeListener,
                            private juce::Timer,
                            private juce::ScrollBar::Listener
{
public:
    explicit ClavionEditor(ClavionProcessor&);
    ~ClavionEditor() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyStateChanged(bool isKeyDown) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    juce::MouseCursor getMouseCursor() override;

    // ---- shared state ----------------------------------------------------
    ClavionProcessor& proc;
    ui::ViewState view;
    ui::Tool tool = ui::Tool::Draw;
    clv::Note brush;                                  // last touched note (PR-WIN-12)

    /** The note becomes the template of new notes: length, velocity, pan,
        release, Mod X/Y, fine pitch, repeats, colour, slide and porta
        (the toolbar colour and the Slide / Porta toggles follow). */
    void useAsBrush(const clv::Note& n);
    clv::NoteProperty laneProperty = clv::NoteProperty::Velocity;
    bool typingPiano = false;
    int pianoOctave = 0;
    bool portaToggle = false, slideToggle = false;
    std::uint8_t currentColor = 0;
    bool showEventEditor = true;
    bool resizeFromLeft = false;
    bool keyLabels = true;
    bool selectModeButton = false;                    // TB-10: acts as Ctrl held
    juce::String status;

    clv::KeyboardLayout layout() const noexcept;      // resolved (never Auto)
    clv::SnapContext snapContext() const;
    clv::Tick lineGrid() const noexcept;              // visible grid line spacing
    clv::Tick snapGridTicks() const noexcept;         // grid of the global snap (for quick tools)
    clv::Tick snapNearest(clv::Tick t, bool bypass) const;
    clv::Tick snapFloor(clv::Tick t, bool bypass) const;
    int snapKey(int key) const;                       // scale snap when enabled
    double playheadTick() const noexcept;             // -1 when stopped
    clv::Ids targets() const;                         // selection or all

    // ---- actions ---------------------------------------------------------
    void setTool(ui::Tool t);
    void setStatus(const juce::String& s);
    void runAction(clv::Action a);
    void viewChanged();                               // scroll / zoom moved
    void documentChanged();                           // repaint everything
    void select(clv::Ids ids, bool add = false);
    void audition(int key, float velocity, int ms = 250);
    void openToolPanel(clv::Action which);
    void openNoteProperties(clv::NoteId id);
    void closePanel(bool accept);
    void showMainMenu(juce::Component* target);
    void showSnapMenu(juce::Component* target);
    void showScaleMenu(juce::Component* target);
    void showColorMenu(juce::Component* target);
    void showOutputMenu(juce::Component* target);
    void showZoomMenu(juce::Component* target);
    void zoomToRange(clv::Tick t0, clv::Tick t1, int keyLo, int keyHi);
    void zoomFit();
    void importMidi();
    void exportMidi();
    void dragMidiOut();
    void cycleLaneProperty(int delta);
    void setLaneProperty(clv::NoteProperty p);

    // Screenshots (Standalone with CLAVION_SCREENSHOT_DIR): see ui/Screenshots.cpp
    void loadShowcase();
    ui::ToolPanel* panel() const noexcept { return panel_.get(); }
    std::unique_ptr<ui::ToolPanel> panel_;

private:
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
    void timerCallback() override;
    void scrollBarMoved(juce::ScrollBar*, double newRangeStart) override;
    void updateScrollBars();
    juce::PopupMenu buildMenu(int section);
    void handleMenuResult(int id);
    void copySelection(bool cut);
    void paste();
    clv::KeyEvent makeKeyEvent(const juce::KeyPress& k) const;

    theme::LookAndFeel lnf_;
    clv::Keymap keymap_;

    std::unique_ptr<ui::Toolbar> toolbar_;
    std::unique_ptr<ui::Keyboard> keyboard_;
    std::unique_ptr<ui::Ruler> ruler_;
    std::unique_ptr<ui::NoteGrid> grid_;
    std::unique_ptr<ui::EventLane> lane_;
    juce::ScrollBar hScroll_ { false }, vScroll_ { true };
    juce::ComboBox laneBox_;

    int laneHeight_ = 118;
    bool draggingSplitter_ = false;
    juce::Rectangle<int> splitter_, statusArea_, laneArea_;
    std::set<clv::PhysicalKey> pianoDown_;
    std::map<clv::PhysicalKey, int> pianoNotes_;
    double lastPlayhead_ = -1.0;
    int auditionKey_ = -1;
    juce::uint32 auditionUntil_ = 0;
    std::unique_ptr<juce::FileChooser> chooser_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClavionEditor)
};
