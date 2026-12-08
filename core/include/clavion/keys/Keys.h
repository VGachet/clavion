// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace clv {

/** Physical key positions, named after the US QWERTY key at that position
    (same idea as the W3C UI Events `code` values). Layout-independent. */
enum class PhysicalKey : std::uint8_t
{
    Unknown,
    KeyA, KeyB, KeyC, KeyD, KeyE, KeyF, KeyG, KeyH, KeyI, KeyJ, KeyK, KeyL, KeyM,
    KeyN, KeyO, KeyP, KeyQ, KeyR, KeyS, KeyT, KeyU, KeyV, KeyW, KeyX, KeyY, KeyZ,
    Digit0, Digit1, Digit2, Digit3, Digit4, Digit5, Digit6, Digit7, Digit8, Digit9,
    Backquote, Minus, Equal, BracketLeft, BracketRight, Backslash, Semicolon, Quote,
    Comma, Period, Slash, IntlBackslash,
    Space, Enter, Tab, Backspace, Delete, Insert, Home, End, PageUp, PageDown, Escape,
    ArrowLeft, ArrowRight, ArrowUp, ArrowDown,
    Numpad0, Numpad1, Numpad2, Numpad3, Numpad4, Numpad5, Numpad6, Numpad7, Numpad8, Numpad9,
    NumpadEnter,
    Count
};

const char* physicalKeyName(PhysicalKey k) noexcept;

// ---------------------------------------------------------------------------
// Keyboard layouts
// ---------------------------------------------------------------------------
enum class KeyboardLayout : std::uint8_t
{
    Auto = 0,       // detected by the platform layer
    Qwerty,         // US
    AzertyMac,      // macOS "French"
    AzertyWindows,  // Windows "French (France)"
    Qwertz,         // German
};

const char* layoutName(KeyboardLayout l) noexcept;

/** Character printed on the key (unshifted, lowercase), or 0 if not a character key. */
char32_t layoutChar(KeyboardLayout layout, PhysicalKey key) noexcept;
/** Shifted character (for digits on AZERTY this is the digit). */
char32_t layoutShiftedChar(KeyboardLayout layout, PhysicalKey key) noexcept;
/** Physical key that produces `ch` without Shift on this layout, if any. */
PhysicalKey keyForChar(KeyboardLayout layout, char32_t ch) noexcept;

std::string toUtf8(char32_t c);

// ---------------------------------------------------------------------------
// Modifiers and events
// ---------------------------------------------------------------------------
struct Mods
{
    bool primary = false; // Cmd on macOS, Ctrl on Windows (FL "Ctrl")
    bool alt = false;     // Option on macOS
    bool shift = false;
    bool rightShift = false; // native layer only
    bool rightAlt = false;

    bool none() const noexcept { return ! primary && ! alt && ! shift; }
    bool operator==(const Mods& o) const noexcept { return primary == o.primary && alt == o.alt && shift == o.shift; }
};

struct KeyEvent
{
    PhysicalKey code = PhysicalKey::Unknown;
    char32_t character = 0; // unshifted character of the active layout (lowercase)
    Mods mods;
};

} // namespace clv
