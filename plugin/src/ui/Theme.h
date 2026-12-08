// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/model/Time.h"

#include <juce_gui_basics/juce_gui_basics.h>

#include <cmath>

/** Clavion's own look, "Temper chrome" style: near-black surfaces, chrome
    gradients, -14 degree slanted tags, Chakra Petch for text and Pirata One
    for titles (both SIL OFL, embedded). No FL Studio artwork is used. */
namespace theme {

// --- colour tokens --------------------------------------------------------
inline const juce::Colour window { 0xff050506 };
inline const juce::Colour panel { 0xff08090a };
inline const juce::Colour lane { 0xff0a0a0c };
inline const juce::Colour track { 0xff0b0c0e };

inline const juce::Colour rowWhite { 0xff141518 };
inline const juce::Colour rowBlack { 0xff0c0d0f };
inline const juce::Colour rowOutOfScale { 0xff070809 };
inline const juce::Colour rowLine { 0x80000000 };
inline const juce::Colour rowLineC { 0x29ffffff };
inline const juce::Colour gridStep { 0x09ffffff };
inline const juce::Colour gridBeat { 0x1cffffff };
inline const juce::Colour gridBar { 0x6bc9ced5 };
inline const juce::Colour outOfLoop { 0x8c000000 };

inline const juce::Colour lineStrong { 0xff8d939b };
inline const juce::Colour line { 0xff3a3d42 };
inline const juce::Colour lineSoft { 0xff2a2c30 };
inline const juce::Colour strokeButton { 0xff7f858d };
inline const juce::Colour strokeTag { 0xffc9ced5 };

inline const juce::Colour text { 0xffe8eaed };
inline const juce::Colour bright { 0xfff1f3f5 };
inline const juce::Colour secondary { 0xffc9ced5 };
inline const juce::Colour muted { 0xff8d939b };
inline const juce::Colour faint { 0xff7d838c };
inline const juce::Colour disabled { 0xff5c6168 };
inline const juce::Colour onChrome { 0xff050506 };

inline const juce::Colour selected { 0xfff06a6a };
inline const juce::Colour playhead { 0xfff1f3f5 };
inline const juce::Colour marker { 0xff5fcfc4 };

/** 16 note colours: hue wheel starting at green. */
inline juce::Colour noteColour(int index)
{
    const float hue = std::fmod(0.36f + static_cast<float>(index & 15) / 16.0f, 1.0f);
    return juce::Colour::fromHSV(hue, 0.56f, 0.84f, 1.0f);
}

inline bool isBlackKey(int key)
{
    const int pc = ((key % 12) + 12) % 12;
    return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10;
}

/** Linear RGB mix of `b` towards `x` (weight t). */
inline juce::Colour mix(juce::Colour b, juce::Colour x, float t)
{
    return b.interpolatedWith(x, t);
}

// --- fonts -----------------------------------------------------------------
enum class Weight { Medium, SemiBold, Bold };

/** Chakra Petch, size in CSS pixels, tracking in em. */
juce::Font ui(float px, Weight w = Weight::SemiBold, float tracking = 0.0f);
/** Pirata One: titles only, never data. */
juce::Font gothic(float px);
/** Former helper kept for call sites that only need a size. */
inline juce::Font font(float px, bool bold = false) { return ui(px, bold ? Weight::Bold : Weight::Medium); }

float textWidth(const juce::Font& f, const juce::String& s);

// --- shapes and fills ------------------------------------------------------
/** Horizontal offset of a -14 degree slant for a given height. */
inline float slant(float height) { return height * 0.2493f; } // tan(14 deg)

/** Parallelogram leaning right (/ /) that fits inside `r`. */
juce::Path skewedRect(juce::Rectangle<float> r);

/** Vertical gradients from the style sheet. */
juce::ColourGradient chromeActive(juce::Rectangle<float> r);
juce::ColourGradient chromeText(juce::Rectangle<float> r);
juce::ColourGradient buttonIdle(juce::Rectangle<float> r, bool hover = false);

/** Chrome reflection of a note colour (6 stops). */
juce::ColourGradient noteReflection(juce::Colour base, float top, float bottom);

/** 45 degree square of side `size` centred on `c`. */
juce::Path diamond(juce::Point<float> c, float size);

enum class ButtonState { Idle, Hover, Active, Disabled };

/** Slanted button body: fill, stroke and the 1 px top highlight. */
void drawSkewButton(juce::Graphics& g, juce::Rectangle<float> r, ButtonState s, juce::Colour strokeOverride = {});

/** Slanted tag (black fill, light stroke) with upright text. */
void drawTag(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& s, const juce::Font& f,
             juce::Colour stroke = strokeTag, juce::Colour textColour = bright);

/** Down chevron of side `size`, 3/24 stroke. */
void drawChevron(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c);

/** Width a slanted text button needs. */
int buttonWidth(const juce::Font& f, const juce::String& textUpper, float padding, float height,
                const juce::Font* labelFont = nullptr, const juce::String& label = {}, float extra = 0.0f);

/** Component properties read by the look and feel. */
namespace prop {
inline const juce::Identifier chrome { "clvChrome" };   // bool: always chrome (Accept)
inline const juce::Identifier dialog { "clvDialog" };   // bool: dialog button text
inline const juce::Identifier label { "clvLabel" };     // String: muted prefix ("SNAP")
inline const juce::Identifier swatch { "clvSwatch" };   // int ARGB: colour diamond
inline const juce::Identifier logo { "clvLogo" };       // bool: gothic chrome logo
inline const juce::Identifier compact { "clvCompact" }; // bool: compact combo (lane selector)
inline const juce::Identifier bipolar { "clvBipolar" }; // bool: knob ring from the top
} // namespace prop

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    ~LookAndFeel() override;

    juce::Typeface::Ptr getTypefaceForFont(const juce::Font&) override;

    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getTextButtonFont(juce::TextButton&, int) override;

    void drawToggleButton(juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;

    void drawComboBox(juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override;
    void positionComboBoxText(juce::ComboBox&, juce::Label&) override;
    void drawLabel(juce::Graphics&, juce::Label&) override;

    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground(juce::Graphics&, int w, int h) override;

    void drawRotarySlider(juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end,
                          juce::Slider&) override;

    bool areScrollbarButtonsVisible() override { return false; }
    int getMinimumScrollbarThumbSize(juce::ScrollBar&) override { return 16; }
    int getScrollbarButtonSize(juce::ScrollBar&) override { return 0; }
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                       int thumbSize, bool over, bool down) override;

    void drawTooltip(juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds(const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;

private:
    std::shared_ptr<void> fonts_;
};

} // namespace theme
