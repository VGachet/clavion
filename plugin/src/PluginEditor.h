// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "PluginProcessor.h"

#include <juce_gui_basics/juce_gui_basics.h>

/** M0 editor: transport status, routing test controls and credits.
    The real piano roll UI starts in M2. */
class ClavionEditor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ClavionEditor(ClavionProcessor&);
    ~ClavionEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void mouseDown(const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void refreshFromProcessor();

    ClavionProcessor& processor_;

    juce::TextButton demoButton_ { "Load test pattern" };
    juce::TextButton clearButton_ { "Clear" };
    juce::ComboBox channelBox_;
    juce::Label channelLabel_ { {}, "MIDI out channel" };

    std::size_t noteCount_ = 0;

    // M0 keyboard audit: which keys actually reach the plugin inside Live.
    juce::StringArray keyLog_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ClavionEditor)
};
