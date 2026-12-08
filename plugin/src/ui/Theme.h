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

    /** Knob: dark body with a pointer line, and a ring around it that fills
        with the value (from the left end, or from the centre when the range
        crosses zero). */
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height, float pos, float startAngle,
                          float endAngle, juce::Slider& slider) override
    {
        const auto area = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(2.0f);
        const float size = std::min(area.getWidth(), area.getHeight());
        const auto centre = area.getCentre();
        const float ringWidth = std::max(2.5f, size * 0.07f);
        const float ringRadius = size * 0.5f - ringWidth * 0.5f;
        const float bodyRadius = ringRadius - ringWidth * 0.5f - std::max(2.0f, size * 0.06f);
        const bool enabled = slider.isEnabled();
        const auto fill = (enabled ? accent : dim).withAlpha(enabled ? 1.0f : 0.5f);

        const auto arc = [&](float from, float to, juce::Colour c) {
            juce::Path p;
            p.addCentredArc(centre.x, centre.y, ringRadius, ringRadius, 0.0f, from, to, true);
            g.setColour(c);
            g.strokePath(p, juce::PathStrokeType(ringWidth, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
        };

        // ring: track, then the filled part
        arc(startAngle, endAngle, juce::Colour(0xff15191c));
        const float valueAngle = startAngle + pos * (endAngle - startAngle);
        const double lo = slider.getMinimum(), hi = slider.getMaximum();
        const float fromAngle = (lo < 0.0 && hi > 0.0)
                                  ? startAngle + static_cast<float>(-lo / (hi - lo)) * (endAngle - startAngle)
                                  : startAngle;
        if (std::abs(valueAngle - fromAngle) > 0.001f)
            arc(std::min(fromAngle, valueAngle), std::max(fromAngle, valueAngle), fill);

        // small marks at both ends of the range
        for (const float a : { startAngle, endAngle })
        {
            const auto p = centre.getPointOnCircumference(ringRadius + ringWidth * 0.5f + 3.0f, a);
            g.setColour(border.brighter(0.2f));
            g.fillEllipse(juce::Rectangle<float>(2.4f, 2.4f).withCentre(p));
        }

        // body
        const auto body = juce::Rectangle<float>(bodyRadius * 2.0f, bodyRadius * 2.0f).withCentre(centre);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xff3a4249), centre.x, body.getY(),
                                               juce::Colour(0xff1c2024), centre.x, body.getBottom(), false));
        g.fillEllipse(body);
        g.setColour(juce::Colour(0xff0e1113));
        g.drawEllipse(body, 1.0f);
        g.setColour(juce::Colours::white.withAlpha(0.06f));
        g.drawEllipse(body.reduced(1.0f), 1.0f);

        // pointer line
        juce::Path pointer;
        pointer.startNewSubPath(centre.getPointOnCircumference(bodyRadius * 0.25f, valueAngle));
        pointer.lineTo(centre.getPointOnCircumference(bodyRadius * 0.86f, valueAngle));
        g.setColour(enabled ? fill.brighter(0.35f) : dim);
        g.strokePath(pointer, juce::PathStrokeType(std::max(2.0f, size * 0.05f), juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox(slider);
        l->setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        l->setColour(juce::Label::textColourId, text);
        l->setFont(font(11.0f));
        return l;
    }
};

} // namespace theme
