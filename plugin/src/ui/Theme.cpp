// SPDX-License-Identifier: GPL-3.0-or-later
#include "Theme.h"

#include "ClavionFonts.h"

#include <atomic>

namespace theme {

namespace {

/** The embedded typefaces. Shared by every editor of the process and freed
    with the last look and feel, so nothing outlives JUCE at shutdown. */
struct FontSet
{
    FontSet()
    {
        const auto load = [](const char* data, int size) {
            return juce::Typeface::createSystemTypefaceFor(data, static_cast<size_t>(size));
        };
        medium = load(ClavionFonts::ChakraPetchMedium_ttf, ClavionFonts::ChakraPetchMedium_ttfSize);
        semi = load(ClavionFonts::ChakraPetchSemiBold_ttf, ClavionFonts::ChakraPetchSemiBold_ttfSize);
        bold = load(ClavionFonts::ChakraPetchBold_ttf, ClavionFonts::ChakraPetchBold_ttfSize);
        gothic = load(ClavionFonts::PirataOneRegular_ttf, ClavionFonts::PirataOneRegular_ttfSize);
        current().store(this);
    }
    ~FontSet() { current().store(nullptr); }

    static std::atomic<FontSet*>& current()
    {
        static std::atomic<FontSet*> p { nullptr };
        return p;
    }

    juce::Typeface::Ptr medium, semi, bold, gothic;
};

juce::Font make(const juce::Typeface::Ptr& tf, float px, float tracking)
{
    if (tf == nullptr)
        return juce::Font(juce::FontOptions().withPointHeight(px).withKerningFactor(tracking));
    return juce::Font(juce::FontOptions(tf).withPointHeight(px).withKerningFactor(tracking));
}

juce::ColourGradient vertical(juce::Rectangle<float> r, std::initializer_list<std::pair<double, juce::uint32>> stops)
{
    juce::ColourGradient g;
    g.point1 = { r.getX(), r.getY() };
    g.point2 = { r.getX(), r.getBottom() };
    g.isRadial = false;
    for (const auto& [pos, argb] : stops)
        g.addColour(pos, juce::Colour(argb));
    return g;
}

juce::ColourGradient radial(juce::Rectangle<float> box, float fx, float fy,
                            std::initializer_list<std::pair<double, juce::uint32>> stops)
{
    // CSS "circle at fx fy": radius reaches the farthest corner.
    const juce::Point<float> c { box.getX() + fx * box.getWidth(), box.getY() + fy * box.getHeight() };
    float radius = 0.0f;
    for (const auto corner : { box.getTopLeft(), box.getTopRight(), box.getBottomLeft(), box.getBottomRight() })
        radius = std::max(radius, c.getDistanceFrom(corner));
    juce::ColourGradient g;
    g.point1 = c;
    g.point2 = c.translated(radius, 0.0f);
    g.isRadial = true;
    for (const auto& [pos, argb] : stops)
        g.addColour(pos, juce::Colour(argb));
    return g;
}

} // namespace

// --- fonts -----------------------------------------------------------------
juce::Font ui(float px, Weight w, float tracking)
{
    const auto* fs = FontSet::current().load();
    if (fs == nullptr)
        return make(nullptr, px, tracking);
    return make(w == Weight::Bold ? fs->bold : (w == Weight::SemiBold ? fs->semi : fs->medium), px, tracking);
}

juce::Font gothic(float px)
{
    const auto* fs = FontSet::current().load();
    return make(fs != nullptr ? fs->gothic : nullptr, px, 0.0f);
}

float textWidth(const juce::Font& f, const juce::String& s)
{
    return juce::GlyphArrangement::getStringWidth(f, s);
}

// --- shapes and fills ------------------------------------------------------
juce::Path skewedRect(juce::Rectangle<float> r)
{
    const float o = slant(r.getHeight());
    juce::Path p;
    p.startNewSubPath(r.getX() + o, r.getY());
    p.lineTo(r.getRight(), r.getY());
    p.lineTo(r.getRight() - o, r.getBottom());
    p.lineTo(r.getX(), r.getBottom());
    p.closeSubPath();
    return p;
}

juce::ColourGradient chromeActive(juce::Rectangle<float> r)
{
    return vertical(r, { { 0.0, 0xfffdfdfe }, { 0.44, 0xffcfd3d9 }, { 0.54, 0xff8c929a }, { 1.0, 0xffe7e9ec } });
}

juce::ColourGradient chromeText(juce::Rectangle<float> r)
{
    return vertical(r, { { 0.0, 0xffffffff }, { 0.45, 0xffc9ced5 }, { 0.55, 0xff7d838c }, { 1.0, 0xfff1f3f5 } });
}

juce::ColourGradient buttonIdle(juce::Rectangle<float> r, bool hover)
{
    auto g = vertical(r, { { 0.0, 0xff1b1c20 }, { 1.0, 0xff0b0c0e } });
    if (hover)
        for (int i = 0; i < g.getNumColours(); ++i)
            g.setColour(i, g.getColour(i).brighter(0.06f).interpolatedWith(juce::Colours::white, 0.04f));
    return g;
}

juce::ColourGradient noteReflection(juce::Colour b, float top, float bottom)
{
    const auto w = juce::Colours::white, k = juce::Colours::black;
    juce::ColourGradient g(mix(b, w, 0.70f), 0.0f, top, mix(b, w, 0.45f), 0.0f, bottom, false);
    g.addColour(0.30, mix(b, w, 0.25f));
    g.addColour(0.46, b);
    g.addColour(0.54, mix(b, k, 0.40f));
    g.addColour(0.78, mix(b, k, 0.10f));
    return g;
}

juce::Path diamond(juce::Point<float> c, float size)
{
    const float h = size * 0.7071f; // half diagonal of the rotated square
    juce::Path p;
    p.addQuadrilateral(c.x, c.y - h, c.x + h, c.y, c.x, c.y + h, c.x - h, c.y);
    return p;
}

void drawSkewButton(juce::Graphics& g, juce::Rectangle<float> r, ButtonState s, juce::Colour strokeOverride)
{
    r = r.reduced(0.5f);
    const auto body = skewedRect(r);
    switch (s)
    {
        case ButtonState::Active: g.setGradientFill(chromeActive(r)); break;
        case ButtonState::Hover: g.setGradientFill(buttonIdle(r, true)); break;
        case ButtonState::Idle:
        case ButtonState::Disabled: g.setGradientFill(buttonIdle(r)); break;
    }
    g.fillPath(body);

    if (s != ButtonState::Active)
    {
        // inset 0 1px 0 rgba(255,255,255,.14)
        const float o = slant(r.getHeight());
        g.setColour(juce::Colour(0x24ffffff));
        g.fillRect(juce::Rectangle<float>(r.getX() + o, r.getY() + 0.5f, r.getWidth() - o - 1.0f, 1.0f));
    }

    juce::Colour stroke = strokeButton;
    if (s == ButtonState::Active)
        stroke = juce::Colours::white;
    else if (s == ButtonState::Hover)
        stroke = secondary;
    else if (s == ButtonState::Disabled)
        stroke = line;
    if (! strokeOverride.isTransparent() && s == ButtonState::Idle)
        stroke = strokeOverride;
    g.setColour(stroke);
    g.strokePath(body, juce::PathStrokeType(1.0f));
}

void drawTag(juce::Graphics& g, juce::Rectangle<float> r, const juce::String& s, const juce::Font& f, juce::Colour stroke,
             juce::Colour textColour)
{
    const auto body = skewedRect(r.reduced(0.5f));
    g.setColour(window);
    g.fillPath(body);
    g.setColour(stroke);
    g.strokePath(body, juce::PathStrokeType(1.0f));
    g.setColour(textColour);
    g.setFont(f);
    g.drawText(s, r, juce::Justification::centred, false);
}

void drawChevron(juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float s = std::min(r.getWidth(), r.getHeight());
    const auto b = r.withSizeKeepingCentre(s, s);
    const auto p = [&](float x, float y) { return juce::Point<float>(b.getX() + x / 24.0f * s, b.getY() + y / 24.0f * s); };
    juce::Path path;
    path.startNewSubPath(p(5.0f, 9.0f));
    path.lineTo(p(12.0f, 16.0f));
    path.lineTo(p(19.0f, 9.0f));
    g.setColour(c);
    g.strokePath(path, juce::PathStrokeType(std::max(1.2f, s * 3.0f / 24.0f)));
}

int buttonWidth(const juce::Font& f, const juce::String& textUpper, float padding, float height, const juce::Font* labelFont,
                const juce::String& label, float extra)
{
    float w = textWidth(f, textUpper) + 2.0f * padding + slant(height) * 0.2f + extra;
    if (labelFont != nullptr && label.isNotEmpty())
        w += textWidth(*labelFont, label) + 5.0f;
    return static_cast<int>(std::ceil(w)) + 1;
}

// --- look and feel ---------------------------------------------------------
LookAndFeel::LookAndFeel()
{
    // Keeps the embedded fonts alive while any editor exists.
    fonts_ = std::make_shared<juce::SharedResourcePointer<FontSet>>();

    setColourScheme({ window, panel, panel, line, text, secondary, onChrome, secondary, text });
    setColour(juce::ResizableWindow::backgroundColourId, window);
    setColour(juce::PopupMenu::backgroundColourId, panel);
    setColour(juce::PopupMenu::textColourId, text);
    setColour(juce::PopupMenu::headerTextColourId, muted);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, secondary);
    setColour(juce::PopupMenu::highlightedTextColourId, onChrome);
    setColour(juce::ComboBox::textColourId, text);
    setColour(juce::ComboBox::backgroundColourId, track);
    setColour(juce::ComboBox::outlineColourId, strokeButton);
    setColour(juce::ComboBox::arrowColourId, text);
    setColour(juce::TextButton::textColourOffId, text);
    setColour(juce::TextButton::textColourOnId, onChrome);
    setColour(juce::ToggleButton::textColourId, text);
    setColour(juce::Label::textColourId, text);
    setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour(juce::TooltipWindow::backgroundColourId, panel);
    setColour(juce::TooltipWindow::textColourId, secondary);
    setColour(juce::TooltipWindow::outlineColourId, line);
    setColour(juce::AlertWindow::backgroundColourId, panel);
    setColour(juce::AlertWindow::textColourId, text);
    setColour(juce::AlertWindow::outlineColourId, lineStrong);
    setColour(juce::TextEditor::backgroundColourId, track);
    setColour(juce::TextEditor::textColourId, text);
    setColour(juce::TextEditor::outlineColourId, line);
    setColour(juce::TextEditor::focusedOutlineColourId, secondary);
    setColour(juce::TextEditor::highlightColourId, secondary.withAlpha(0.35f));
    setColour(juce::CaretComponent::caretColourId, text);
    setColour(juce::ScrollBar::thumbColourId, secondary);
}

LookAndFeel::~LookAndFeel() = default;

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont(const juce::Font& f)
{
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        if (const auto* fs = FontSet::current().load(); fs != nullptr)
            return f.isBold() ? fs->bold : fs->medium;
    return LookAndFeel_V4::getTypefaceForFont(f);
}

// Buttons ---------------------------------------------------------------------
namespace {

ButtonState stateOf(const juce::Button& b, bool over, bool down)
{
    if (! b.isEnabled())
        return ButtonState::Disabled;
    if (b.getToggleState() || static_cast<bool>(b.getProperties()[prop::chrome]))
        return ButtonState::Active;
    return over || down ? ButtonState::Hover : ButtonState::Idle;
}

} // namespace

void LookAndFeel::drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    const bool logo = b.getProperties()[prop::logo];
    drawSkewButton(g, b.getLocalBounds().toFloat(), stateOf(b, over, down), logo ? strokeTag : juce::Colour());
}

juce::Font LookAndFeel::getTextButtonFont(juce::TextButton& b, int)
{
    return static_cast<bool>(b.getProperties()[prop::dialog]) ? ui(11.0f, Weight::SemiBold, 0.08f)
                                                               : ui(10.0f, Weight::SemiBold, 0.05f);
}

void LookAndFeel::drawButtonText(juce::Graphics& g, juce::TextButton& b, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat();
    const float o = slant(r.getHeight());
    r = r.withTrimmedLeft(o * 0.5f).withTrimmedRight(o * 0.5f);

    if (b.getProperties()[prop::logo])
    {
        g.setGradientFill(chromeText(r.reduced(0.0f, r.getHeight() * 0.18f)));
        g.setFont(gothic(24.0f));
        g.drawText(b.getButtonText(), r, juce::Justification::centred, false);
        return;
    }

    const auto state = stateOf(b, over, down);
    juce::Colour fg = text, labelColour = muted;
    if (state == ButtonState::Active)
    {
        fg = onChrome;
        labelColour = line;
    }
    else if (state == ButtonState::Disabled)
        fg = labelColour = disabled;
    else if (state == ButtonState::Hover)
        fg = juce::Colours::white;

    const auto f = getTextButtonFont(b, b.getHeight());
    const auto value = b.getButtonText().toUpperCase();
    const auto label = b.getProperties()[prop::label].toString().toUpperCase();
    const auto& swatchVar = b.getProperties()[prop::swatch];
    const bool hasSwatch = ! swatchVar.isVoid();

    float total = textWidth(f, value);
    if (label.isNotEmpty())
        total += textWidth(f, label) + 5.0f;
    if (hasSwatch)
        total += 9.0f + 5.0f;
    float x = r.getCentreX() - total * 0.5f;
    const float cy = r.getCentreY();

    if (hasSwatch)
    {
        const auto c = juce::Colour(static_cast<juce::uint32>(static_cast<juce::int64>(swatchVar)));
        const auto d = diamond({ x + 4.5f, cy }, 9.0f);
        g.setGradientFill(noteReflection(c, cy - 6.0f, cy + 6.0f));
        g.fillPath(d);
        g.setColour(juce::Colours::white);
        g.strokePath(d, juce::PathStrokeType(1.0f));
        x += 14.0f;
    }
    g.setFont(f);
    if (label.isNotEmpty())
    {
        const float lw = textWidth(f, label);
        g.setColour(labelColour);
        g.drawText(label, juce::Rectangle<float>(x, r.getY(), lw + 2.0f, r.getHeight()), juce::Justification::centredLeft, false);
        x += lw + 5.0f;
    }
    g.setColour(fg);
    g.drawText(value, juce::Rectangle<float>(x, r.getY(), r.getRight() - x + 4.0f, r.getHeight()),
               juce::Justification::centredLeft, false);
}

void LookAndFeel::drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    const float h = static_cast<float>(b.getHeight());
    const auto box = juce::Rectangle<float>(0.5f, (h - 16.0f) * 0.5f + 0.5f, 15.0f, 15.0f);
    const bool on = b.getToggleState();
    const bool enabled = b.isEnabled();
    g.setGradientFill(on ? chromeActive(box) : buttonIdle(box, over));
    g.fillRect(box);
    g.setColour(! enabled ? line : (on ? juce::Colours::white : (over ? secondary : strokeButton)));
    g.drawRect(box, 1.0f);
    if (on)
    {
        juce::Path tick;
        tick.startNewSubPath(box.getX() + 3.5f, box.getCentreY());
        tick.lineTo(box.getX() + 6.5f, box.getBottom() - 4.0f);
        tick.lineTo(box.getRight() - 3.5f, box.getY() + 4.0f);
        g.setColour(onChrome);
        g.strokePath(tick, juce::PathStrokeType(2.0f));
    }
    g.setColour(enabled ? text : disabled);
    g.setFont(ui(10.0f, Weight::SemiBold, 0.06f));
    g.drawText(b.getButtonText().toUpperCase(), b.getLocalBounds().toFloat().withTrimmedLeft(24.0f),
               juce::Justification::centredLeft, true);
}

// Combo boxes -----------------------------------------------------------------
void LookAndFeel::drawComboBox(juce::Graphics& g, int w, int h, bool down, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(w), static_cast<float>(h));
    const bool over = box.isMouseOver(true);
    const auto state = ! box.isEnabled() ? ButtonState::Disabled : (over || down ? ButtonState::Hover : ButtonState::Idle);
    drawSkewButton(g, r, state);
    const bool compact = box.getProperties()[prop::compact];
    const float size = compact ? 9.0f : 10.0f;
    const float pad = compact ? 6.0f : 14.0f;
    const float inset = compact ? slant(r.getHeight()) * 0.5f + 5.0f : slant(r.getHeight()) + pad;
    const auto chevron = juce::Rectangle<float>(r.getRight() - inset - size, r.getCentreY() - size * 0.5f,
                                                size, size);
    drawChevron(g, chevron, state == ButtonState::Disabled ? disabled : (state == ButtonState::Hover ? juce::Colours::white : text));
}

juce::Font LookAndFeel::getComboBoxFont(juce::ComboBox& box)
{
    return static_cast<bool>(box.getProperties()[prop::compact]) ? ui(9.0f, Weight::SemiBold, 0.02f)
                                                                  : ui(11.0f, Weight::SemiBold, 0.08f);
}

void LookAndFeel::positionComboBoxText(juce::ComboBox& box, juce::Label& label)
{
    const bool compact = box.getProperties()[prop::compact];
    const float o = slant(static_cast<float>(box.getHeight()));
    const int pad = compact ? 6 : 14;
    const int chevron = compact ? 9 : 10;
    const int left = compact ? pad : pad + static_cast<int>(o * 0.5f);
    const int right = compact ? chevron + 11 : pad + chevron + static_cast<int>(o) + 4;
    label.setBounds(left, 0, std::max(0, box.getWidth() - left - right), box.getHeight());
    label.setFont(getComboBoxFont(box));
}

void LookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    if (auto* box = dynamic_cast<juce::ComboBox*>(label.getParentComponent()); box != nullptr && ! label.isBeingEdited())
    {
        g.setColour(box->isEnabled() ? (box->isMouseOver(true) ? juce::Colours::white : text) : disabled);
        g.setFont(label.getFont());
        g.drawText(label.getText().toUpperCase(), label.getLocalBounds(), juce::Justification::centredLeft, true);
        return;
    }
    LookAndFeel_V4::drawLabel(g, label);
}

// Popup menus -----------------------------------------------------------------
juce::Font LookAndFeel::getPopupMenuFont()
{
    return ui(13.0f, Weight::Medium);
}

void LookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int w, int h)
{
    g.fillAll(panel);
    g.setColour(line);
    g.drawRect(0, 0, w, h, 1);
}

// Knob ------------------------------------------------------------------------
void LookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle, float endAngle,
                                   juce::Slider& slider)
{
    const auto area = juce::Rectangle<int>(x, y, w, h).toFloat();
    // 60 px knob, 6 px below the top so the value tag fits above it.
    const float d = std::min({ 60.0f, area.getWidth() - 4.0f, area.getHeight() - 6.0f });
    const auto knob = juce::Rectangle<float>(area.getCentreX() - d * 0.5f, area.getY() + 6.0f, d, d);
    const auto c = knob.getCentre();
    const float k = d / 60.0f;
    const bool enabled = slider.isEnabled();

    // 1. value ring (4 px)
    const float ringR = d * 0.5f - 2.0f * k;
    const auto arc = [&](float from, float to, juce::Colour col) {
        juce::Path p;
        p.addCentredArc(c.x, c.y, ringR, ringR, 0.0f, from, to, true);
        g.setColour(col);
        g.strokePath(p, juce::PathStrokeType(4.0f * k, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));
    };
    arc(startAngle, endAngle, juce::Colour(0xff24262a));
    const double lo = slider.getMinimum(), hi = slider.getMaximum();
    const bool bipolar = static_cast<bool>(slider.getProperties()[prop::bipolar]) || (lo < 0.0 && hi > 0.0);
    const float valueAngle = startAngle + pos * (endAngle - startAngle);
    const float fromAngle = bipolar ? (startAngle + endAngle) * 0.5f : startAngle;
    if (std::abs(valueAngle - fromAngle) > 0.001f)
        arc(std::min(fromAngle, valueAngle), std::max(fromAngle, valueAngle),
            enabled ? juce::Colour(0xfff4f6f8) : disabled);

    // 2. mask disc
    g.setColour(juce::Colour(0xff060607));
    g.fillEllipse(knob.reduced(4.0f * k));

    // 3. chrome disc with its shadow and inner line
    const auto disc = knob.reduced(8.0f * k);
    {
        juce::Path p;
        p.addEllipse(disc);
        juce::DropShadow(juce::Colours::black, static_cast<int>(6.0f * k), { 0, static_cast<int>(2.0f * k) }).drawForPath(g, p);
    }
    g.setGradientFill(radial(disc, 0.34f, 0.28f, { { 0.0, 0xffffffff }, { 0.28, 0xffd4d8dd }, { 0.62, 0xff7a8088 }, { 1.0, 0xff23252a } }));
    g.fillEllipse(disc);
    g.setColour(juce::Colour(0x59ffffff));
    g.drawEllipse(disc.reduced(0.5f), 1.0f);

    // 4. hub
    const auto hub = knob.reduced(21.0f * k);
    g.setGradientFill(radial(hub, 0.40f, 0.35f, { { 0.0, 0xff3a3d42 }, { 1.0, 0xff050506 } }));
    g.fillEllipse(hub);

    // 5. needle, 2 x 14 px, from 7 to 21 px from the centre
    juce::Path needle;
    needle.addRectangle(-1.0f * k, -21.0f * k, 2.0f * k, 14.0f * k);
    g.setColour(onChrome);
    g.fillPath(needle, juce::AffineTransform::rotation(valueAngle).translated(c));

    if (! enabled)
    {
        g.setColour(window.withAlpha(0.5f));
        g.fillEllipse(knob);
    }

    // 6. value tag, top right
    const auto f = ui(9.0f, Weight::Bold);
    const auto value = slider.getTextFromValue(slider.getValue());
    const float tw = textWidth(f, value) + 10.0f + slant(14.0f) + 2.0f;
    auto tag = juce::Rectangle<float>(knob.getRight() + 16.0f * k - tw, knob.getY() - 6.0f * k, tw, 14.0f);
    if (tag.getRight() > area.getRight())
        tag.setX(area.getRight() - tw);
    drawTag(g, tag, value, f);
}

// Scrollbars ------------------------------------------------------------------
void LookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                                int thumbSize, bool, bool)
{
    const auto r = juce::Rectangle<int>(x, y, w, h).toFloat();
    g.setColour(track);
    g.fillRect(r);
    g.setColour(lineSoft);
    g.drawRect(r, 1.0f);
    if (thumbSize <= 0)
        return;
    auto thumb = vertical ? juce::Rectangle<float>(r.getX() + 1.5f, static_cast<float>(thumbStart) + 1.0f, r.getWidth() - 3.0f,
                                                   static_cast<float>(thumbSize) - 2.0f)
                          : juce::Rectangle<float>(static_cast<float>(thumbStart) + 1.0f, r.getY() + 1.5f,
                                                   static_cast<float>(thumbSize) - 2.0f, r.getHeight() - 3.0f);
    juce::ColourGradient grad(juce::Colour(0xfffdfdfe), thumb.getX(), thumb.getY(), juce::Colour(0xff9aa0a8),
                              vertical ? thumb.getRight() : thumb.getX(), vertical ? thumb.getY() : thumb.getBottom(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(thumb, 1.0f);
}

// Tooltips --------------------------------------------------------------------
juce::Rectangle<int> LookAndFeel::getTooltipBounds(const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    const int w = static_cast<int>(std::ceil(textWidth(ui(11.0f, Weight::Medium), tip))) + 18;
    const int h = 22;
    return juce::Rectangle<int>(pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 24,
                                pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h)
        .constrainedWithin(parent);
}

void LookAndFeel::drawTooltip(juce::Graphics& g, const juce::String& tip, int w, int h)
{
    g.fillAll(panel);
    g.setColour(line);
    g.drawRect(0, 0, w, h, 1);
    g.setColour(secondary);
    g.setFont(ui(11.0f, Weight::Medium));
    g.drawText(tip, juce::Rectangle<int>(0, 0, w, h).reduced(9, 0), juce::Justification::centredLeft, true);
}

} // namespace theme
