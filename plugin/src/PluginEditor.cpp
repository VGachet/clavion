// SPDX-License-Identifier: GPL-3.0-or-later
#include "PluginEditor.h"

namespace {

const juce::Colour kBackground { 0xff1e2327 };
const juce::Colour kPanel { 0xff272d32 };
const juce::Colour kText { 0xffd8dee4 };
const juce::Colour kDim { 0xff8a96a0 };
const juce::Colour kAccent { 0xff7fd18b };

} // namespace

ClavionEditor::ClavionEditor(ClavionProcessor& p)
    : AudioProcessorEditor(p), processor_(p)
{
    demoButton_.onClick = [this] {
        processor_.setPattern(clv::makeDemoPattern());
        refreshFromProcessor();
    };
    clearButton_.onClick = [this] {
        auto pattern = processor_.copyState().pattern;
        pattern.clear();
        processor_.setPattern(std::move(pattern));
        refreshFromProcessor();
    };

    for (int ch = 1; ch <= 16; ++ch)
        channelBox_.addItem(juce::String(ch), ch);
    channelBox_.onChange = [this] { processor_.setMidiChannel(channelBox_.getSelectedId() - 1); };

    channelLabel_.setColour(juce::Label::textColourId, kDim);

    addAndMakeVisible(demoButton_);
    addAndMakeVisible(clearButton_);
    addAndMakeVisible(channelBox_);
    addAndMakeVisible(channelLabel_);

    setWantsKeyboardFocus(true);
    demoButton_.setWantsKeyboardFocus(false);
    clearButton_.setWantsKeyboardFocus(false);
    channelBox_.setWantsKeyboardFocus(false);

    refreshFromProcessor();
    setResizable(true, true);
    setResizeLimits(520, 420, 2400, 1600);
    setSize(680, 460);
    startTimerHz(15);
}

ClavionEditor::~ClavionEditor()
{
    stopTimer();
}

void ClavionEditor::refreshFromProcessor()
{
    const auto state = processor_.copyState();
    noteCount_ = state.pattern.size();
    channelBox_.setSelectedId(state.midiChannel + 1, juce::dontSendNotification);
    repaint();
}

void ClavionEditor::timerCallback()
{
    repaint();
}

void ClavionEditor::paint(juce::Graphics& g)
{
    g.fillAll(kBackground);

    auto area = getLocalBounds().reduced(16);

    g.setColour(kText);
    g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
    g.drawText("Clavion", area.removeFromTop(30), juce::Justification::centredLeft);

    g.setColour(kDim);
    g.setFont(juce::FontOptions(13.0f));
    g.drawText("v" CLAVION_VERSION "  -  M0 routing test build", area.removeFromTop(20),
               juce::Justification::centredLeft);

    area.removeFromTop(64); // controls row (see resized)

    auto panel = area.removeFromTop(110);
    g.setColour(kPanel);
    g.fillRoundedRectangle(panel.toFloat(), 6.0f);
    panel.reduce(12, 8);

    const bool playing = processor_.stats.playing.load();
    const double ppq = processor_.stats.ppq.load();
    const double bpm = processor_.stats.bpm.load();
    const auto sent = processor_.stats.notesSent.load();
    const auto blocks = processor_.stats.blocks.load();

    const auto bar = static_cast<int>(std::floor(ppq / 4.0)) + 1;
    const auto beat = static_cast<int>(std::floor(std::fmod(ppq, 4.0))) + 1;

    g.setFont(juce::FontOptions(14.0f));
    const auto line = [&](const juce::String& text, juce::Colour c) {
        g.setColour(c);
        g.drawText(text, panel.removeFromTop(22), juce::Justification::centredLeft);
    };

    line(playing ? "Transport: PLAYING" : (blocks > 0 ? "Transport: stopped" : "Transport: no audio callback yet"),
         playing ? kAccent : kDim);
    line("Position: bar " + juce::String(bar) + "  beat " + juce::String(beat)
             + "   (" + juce::String(ppq, 2) + " ppq)   " + juce::String(bpm, 1) + " BPM",
         kText);
    line("Pattern: " + juce::String(static_cast<int>(noteCount_)) + " notes   |   note-ons sent: "
             + juce::String(sent),
         kText);
    line("Route in Live: other MIDI/instrument track > MIDI From > this track > Clavion", kDim);

    area.removeFromTop(10);
    auto keys = area.withTrimmedBottom(40);
    g.setColour(kPanel);
    g.fillRoundedRectangle(keys.toFloat(), 6.0f);
    keys.reduce(12, 8);
    g.setColour(hasKeyboardFocus(false) ? kAccent : kDim);
    g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
    g.drawText(hasKeyboardFocus(false) ? "Keyboard audit: focused - press keys / shortcuts"
                                       : "Keyboard audit: click here to focus, then press keys",
               keys.removeFromTop(20), juce::Justification::centredLeft);
    g.setColour(kText);
    g.setFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
    for (const auto& entry : keyLog_)
    {
        if (keys.getHeight() < 16)
            break;
        g.drawText(entry, keys.removeFromTop(16), juce::Justification::centredLeft);
    }

    g.setColour(kDim);
    g.setFont(juce::FontOptions(11.0f));
    auto footer = getLocalBounds().reduced(16).removeFromBottom(34);
    g.drawFittedText(juce::String("(c) 2026 ") + CLAVION_AUTHOR + "  -  GPL-3.0-or-later  -  " + CLAVION_REPO_URL
                         + "\nIndependent project, not affiliated with Image-Line or Ableton.",
                     footer, juce::Justification::bottomLeft, 2);
}

bool ClavionEditor::keyPressed(const juce::KeyPress& key)
{
    const auto mods = key.getModifiers();
    juce::String text;
    if (mods.isCommandDown()) text << (juce::SystemStats::getOperatingSystemType() & juce::SystemStats::MacOSX ? "Cmd+" : "Ctrl+");
    if (mods.isCtrlDown() && (juce::SystemStats::getOperatingSystemType() & juce::SystemStats::MacOSX)) text << "Ctrl+";
    if (mods.isAltDown()) text << "Alt+";
    if (mods.isShiftDown()) text << "Shift+";

    const auto ch = key.getTextCharacter();
    text << key.getTextDescription()
         << "   keyCode=" << key.getKeyCode()
         << "   char=" << (ch >= 32 ? juce::String::charToString(ch) : juce::String("-"))
         << " (U+" << juce::String::toHexString(static_cast<int>(ch)).paddedLeft('0', 4) << ")";

    keyLog_.insert(0, text);
    while (keyLog_.size() > 12)
        keyLog_.remove(keyLog_.size() - 1);

    DBG("key: " << text);
    repaint();
    return true; // M0: swallow everything so we can see what Live lets through
}

void ClavionEditor::mouseDown(const juce::MouseEvent&)
{
    grabKeyboardFocus();
    repaint();
}

void ClavionEditor::resized()
{
    auto area = getLocalBounds().reduced(16);
    area.removeFromTop(50 + 14);
    auto row = area.removeFromTop(30);

    demoButton_.setBounds(row.removeFromLeft(150));
    row.removeFromLeft(8);
    clearButton_.setBounds(row.removeFromLeft(80));
    row.removeFromLeft(24);
    channelLabel_.setBounds(row.removeFromLeft(120));
    channelBox_.setBounds(row.removeFromLeft(70));
}
