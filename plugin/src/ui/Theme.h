// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Time.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

/** Clavion's own look: original palette and vector icons (no FL artwork). */
namespace theme {

inline const juce::Colour background { 0xff1b1f23 };
inline const juce::Colour panel { 0xff252b31 };
inline const juce::Colour panelLight { 0xff2f363d };
inline const juce::Colour border { 0xff3a434b };
inline const juce::Colour text { 0xffd8dee4 };
inline const juce::Colour dim { 0xff8a96a0 };
inline const juce::Colour accent { 0xff7fd18b };
inline const juce::Colour accent2 { 0xffe8b45a };
inline const juce::Colour selection { 0xffff6b6b };
inline const juce::Colour playhead { 0xffb6f2c0 };

inline const juce::Colour gridWhiteRow { 0xff2a3036 };
inline const juce::Colour gridBlackRow { 0xff23282d };
inline const juce::Colour gridOutOfScale { 0xff1e2226 };
inline const juce::Colour gridLine { 0xff323a41 };
inline const juce::Colour gridBeat { 0xff3d464e };
inline const juce::Colour gridBar { 0xff56616b };
inline const juce::Colour pastEnd { 0x50000000 };

/** 16 note colours: hue wheel starting at Clavion green. */
inline juce::Colour noteColour(int index)
{
    const float hue = std::fmod(0.36f + static_cast<float>(index & 15) / 16.0f, 1.0f);
    return juce::Colour::fromHSV(hue, 0.52f, 0.86f, 1.0f);
}

inline bool isBlackKey(int key)
{
    const int pc = ((key % 12) + 12) % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

inline juce::FontOptions font(float size, bool bold = false)
{
    return juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain);
}

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColourScheme({ panel, background, panelLight, border, text, accent, juce::Colours::black, background, text });
        setColour(juce::ComboBox::backgroundColourId, panelLight);
        setColour(juce::ComboBox::outlineColourId, border);
        setColour(juce::PopupMenu::backgroundColourId, panel);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, accent.withAlpha(0.35f));
        setColour(juce::TextButton::buttonColourId, panelLight);
        setColour(juce::TextButton::buttonOnColourId, accent.darker(0.4f));
        setColour(juce::Slider::thumbColourId, accent);
        setColour(juce::Slider::rotarySliderFillColourId, accent);
        setColour(juce::Slider::rotarySliderOutlineColourId, border);
        setColour(juce::Slider::trackColourId, accent.withAlpha(0.6f));
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::ToggleButton::tickColourId, accent);
        setColour(juce::Label::textColourId, text);
    }

    juce::Font getComboBoxFont(juce::ComboBox& box) override
    {
        return juce::Font(font(std::min(13.0f, static_cast<float>(box.getHeight()) * 0.6f)));
    }
};

} // namespace theme
