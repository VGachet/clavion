// SPDX-License-Identifier: GPL-3.0-or-later
// Screenshot mode of the Standalone build, used to generate docs/screenshots:
//   CLAVION_SCREENSHOT_DIR=docs/screenshots Clavion.app/Contents/MacOS/Clavion
// Each step sets up a scene, waits for the UI to settle, writes a PNG, and the
// app quits at the end. Never active inside a DAW (Standalone only).
#include "../PluginEditor.h"
#include "Panels.h"

namespace ui {

namespace {

class ScreenshotRunner final : private juce::Timer
{
public:
    ScreenshotRunner(ClavionEditor& e, juce::File dir) : ed_(e), dir_(std::move(dir))
    {
        dir_.createDirectory();
        steps_ = buildSteps();
        startTimer(700);
    }

private:
    using Step = std::function<void(ClavionEditor&)>;

    void selectColour(std::uint8_t colour)
    {
        ed_.select(clv::selectByColor(ed_.proc.doc().pattern, colour));
    }

    void timerCallback() override
    {
        if (pendingShot_.isNotEmpty())
        {
            shoot(pendingShot_);
            pendingShot_.clear();
            return;
        }
        if (step_ >= steps_.size())
        {
            stopTimer();
            ed_.closePanel(false);
            juce::JUCEApplicationBase::quit();
            delete this;
            return;
        }
        const auto& [name, setup] = steps_[step_++];
        ed_.closePanel(false);
        setup(ed_);
        ed_.documentChanged();
        pendingShot_ = name;
    }

    void shoot(const juce::String& name)
    {
        const auto img = ed_.createComponentSnapshot(ed_.getLocalBounds(), true, 2.0f);
        const auto file = dir_.getChildFile(name + ".png");
        file.deleteFile();
        juce::FileOutputStream out(file);
        juce::PNGImageFormat png;
        if (out.openedOk())
            png.writeImageToStream(img, out);
        DBG("screenshot " << file.getFullPathName());
    }

    std::vector<std::pair<juce::String, Step>> buildSteps()
    {
        return {
            { "01-piano-roll", [](ClavionEditor& e) {
                  e.loadShowcase();
                  e.setTool(Tool::Draw);
                  e.setLaneProperty(clv::NoteProperty::Velocity);
                  e.setStatus("Draw tool: click to add, drag to move, right click to delete");
              } },
            { "02-selection-pan-lane", [this](ClavionEditor& e) {
                  selectColour(9);
                  e.setLaneProperty(clv::NoteProperty::Pan);
                  e.setTool(Tool::Select);
                  e.setStatus("Panning - selected notes are edited in the event lane");
              } },
            { "03-quantize", [](ClavionEditor& e) {
                  e.select({});
                  e.openToolPanel(clv::Action::Quantize);
              } },
            { "04-chop", [this](ClavionEditor& e) {
                  selectColour(2);
                  e.openToolPanel(clv::Action::Chop);
              } },
            { "05-arpeggiator", [this](ClavionEditor& e) {
                  selectColour(2);
                  e.openToolPanel(clv::Action::Arpeggiate);
              } },
            { "06-strum", [this](ClavionEditor& e) {
                  selectColour(2);
                  e.openToolPanel(clv::Action::Strum);
              } },
            { "07-flip", [this](ClavionEditor& e) {
                  selectColour(9);
                  e.openToolPanel(clv::Action::Flip);
              } },
            { "08-note-properties", [](ClavionEditor& e) {
                  e.select({});
                  for (const auto& n : e.proc.doc().pattern.notes())
                      if (n.color == 9 && n.start == clv::kPPQ * 3)
                      {
                          e.openNoteProperties(n.id);
                          break;
                      }
              } },
            { "09-typing-piano-azerty", [](ClavionEditor& e) {
                  e.select({});
                  e.proc.changeSettings([](clv::PluginState& s) { s.keyboardLayout = clv::KeyboardLayout::AzertyMac; });
                  e.typingPiano = true;
                  e.pianoOctave = 0;
                  e.view.keyHeight = 16.0f;
                  e.view.topKey = 81.0f;
                  e.viewChanged();
                  e.setStatus("Typing piano on (AZERTY): W S X D C ... and A Z E R T ... play notes");
              } },
            { "10-scale-mpe-finepitch", [](ClavionEditor& e) {
                  e.typingPiano = false;
                  e.proc.changeSettings([](clv::PluginState& s) {
                      s.keyboardLayout = clv::KeyboardLayout::Auto;
                      s.scale.root = 0;
                      s.scale.type = 1;
                      s.scale.shading = 2;
                      s.scale.snapNotes = true;
                      s.outputMode = clv::OutputMode::Mpe;
                  });
                  e.setLaneProperty(clv::NoteProperty::FineTune);
                  e.zoomFit();
                  e.setStatus("C major shading, MPE output: fine pitch, pan and Mod X/Y are sent per note");
              } },
        };
    }

    ClavionEditor& ed_;
    juce::File dir_;
    std::vector<std::pair<juce::String, Step>> steps_;
    std::size_t step_ = 0;
    juce::String pendingShot_;
};

} // namespace

void startScreenshots(ClavionEditor& editor, const juce::File& dir)
{
    new ScreenshotRunner(editor, dir); // deletes itself after the last shot
}

} // namespace ui
