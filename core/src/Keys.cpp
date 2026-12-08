// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/keys/Keys.h"

#include <array>

namespace clv {

namespace {

using K = PhysicalKey;

struct Entry
{
    PhysicalKey key;
    char32_t normal;
    char32_t shifted;
};

// Letters A..Z at QWERTY positions.
constexpr Entry kQwerty[] = {
    { K::KeyA, U'a', U'A' }, { K::KeyB, U'b', U'B' }, { K::KeyC, U'c', U'C' }, { K::KeyD, U'd', U'D' },
    { K::KeyE, U'e', U'E' }, { K::KeyF, U'f', U'F' }, { K::KeyG, U'g', U'G' }, { K::KeyH, U'h', U'H' },
    { K::KeyI, U'i', U'I' }, { K::KeyJ, U'j', U'J' }, { K::KeyK, U'k', U'K' }, { K::KeyL, U'l', U'L' },
    { K::KeyM, U'm', U'M' }, { K::KeyN, U'n', U'N' }, { K::KeyO, U'o', U'O' }, { K::KeyP, U'p', U'P' },
    { K::KeyQ, U'q', U'Q' }, { K::KeyR, U'r', U'R' }, { K::KeyS, U's', U'S' }, { K::KeyT, U't', U'T' },
    { K::KeyU, U'u', U'U' }, { K::KeyV, U'v', U'V' }, { K::KeyW, U'w', U'W' }, { K::KeyX, U'x', U'X' },
    { K::KeyY, U'y', U'Y' }, { K::KeyZ, U'z', U'Z' },
    { K::Digit1, U'1', U'!' }, { K::Digit2, U'2', U'@' }, { K::Digit3, U'3', U'#' }, { K::Digit4, U'4', U'$' },
    { K::Digit5, U'5', U'%' }, { K::Digit6, U'6', U'^' }, { K::Digit7, U'7', U'&' }, { K::Digit8, U'8', U'*' },
    { K::Digit9, U'9', U'(' }, { K::Digit0, U'0', U')' },
    { K::Backquote, U'`', U'~' }, { K::Minus, U'-', U'_' }, { K::Equal, U'=', U'+' },
    { K::BracketLeft, U'[', U'{' }, { K::BracketRight, U']', U'}' }, { K::Backslash, U'\\', U'|' },
    { K::Semicolon, U';', U':' }, { K::Quote, U'\'', U'"' }, { K::Comma, U',', U'<' },
    { K::Period, U'.', U'>' }, { K::Slash, U'/', U'?' }, { K::IntlBackslash, U'\\', U'|' },
};

// Differences from QWERTY. Unlisted keys fall back to the QWERTY table.
constexpr Entry kAzertyCommon[] = {
    { K::KeyQ, U'a', U'A' }, { K::KeyW, U'z', U'Z' }, { K::KeyA, U'q', U'Q' }, { K::KeyZ, U'w', U'W' },
    { K::Semicolon, U'm', U'M' }, { K::KeyM, U',', U'?' }, { K::Comma, U';', U'.' }, { K::Period, U':', U'/' },
    { K::Quote, U'ù', U'%' }, { K::BracketLeft, U'^', U'¨' }, { K::IntlBackslash, U'<', U'>' },
    { K::Digit1, U'&', U'1' }, { K::Digit2, U'é', U'2' }, { K::Digit3, U'"', U'3' }, { K::Digit4, U'\'', U'4' },
    { K::Digit5, U'(', U'5' }, { K::Digit7, U'è', U'7' }, { K::Digit9, U'ç', U'9' }, { K::Digit0, U'à', U'0' },
    { K::Minus, U')', U'°' },
};

constexpr Entry kAzertyMac[] = {
    { K::Digit6, U'§', U'6' }, { K::Digit8, U'!', U'8' }, { K::Equal, U'-', U'_' },
    { K::BracketRight, U'$', U'*' }, { K::Backslash, U'`', U'£' }, { K::Slash, U'=', U'+' },
    { K::Backquote, U'@', U'#' },
};

constexpr Entry kAzertyWindows[] = {
    { K::Digit6, U'-', U'6' }, { K::Digit8, U'_', U'8' }, { K::Equal, U'=', U'+' },
    { K::BracketRight, U'$', U'£' }, { K::Backslash, U'*', U'µ' }, { K::Slash, U'!', U'§' },
    { K::Backquote, U'²', 0 },
};

constexpr Entry kQwertz[] = {
    { K::KeyY, U'z', U'Z' }, { K::KeyZ, U'y', U'Y' },
    { K::Minus, U'ß', U'?' }, { K::Equal, U'´', U'`' }, { K::BracketLeft, U'ü', U'Ü' },
    { K::BracketRight, U'+', U'*' }, { K::Semicolon, U'ö', U'Ö' }, { K::Quote, U'ä', U'Ä' },
    { K::Backslash, U'#', U'\'' }, { K::Backquote, U'^', U'°' }, { K::Slash, U'-', U'_' },
    { K::Comma, U',', U';' }, { K::Period, U'.', U':' }, { K::IntlBackslash, U'<', U'>' },
    { K::Digit2, U'2', U'"' }, { K::Digit3, U'3', U'§' }, { K::Digit6, U'6', U'&' },
    { K::Digit7, U'7', U'/' }, { K::Digit8, U'8', U'(' }, { K::Digit9, U'9', U')' }, { K::Digit0, U'0', U'=' },
};

template <std::size_t N>
const Entry* findIn(const Entry (&table)[N], PhysicalKey k) noexcept
{
    for (const auto& e : table)
        if (e.key == k)
            return &e;
    return nullptr;
}

const Entry* lookup(KeyboardLayout layout, PhysicalKey k) noexcept
{
    const Entry* e = nullptr;
    switch (layout)
    {
        case KeyboardLayout::AzertyMac:
            e = findIn(kAzertyMac, k);
            if (e == nullptr) e = findIn(kAzertyCommon, k);
            break;
        case KeyboardLayout::AzertyWindows:
            e = findIn(kAzertyWindows, k);
            if (e == nullptr) e = findIn(kAzertyCommon, k);
            break;
        case KeyboardLayout::Qwertz:
            e = findIn(kQwertz, k);
            break;
        default:
            break;
    }
    return e != nullptr ? e : findIn(kQwerty, k);
}

} // namespace

const char* physicalKeyName(PhysicalKey k) noexcept
{
    static constexpr std::array<const char*, static_cast<std::size_t>(PhysicalKey::Count)> names {
        "Unknown",
        "KeyA", "KeyB", "KeyC", "KeyD", "KeyE", "KeyF", "KeyG", "KeyH", "KeyI", "KeyJ", "KeyK", "KeyL", "KeyM",
        "KeyN", "KeyO", "KeyP", "KeyQ", "KeyR", "KeyS", "KeyT", "KeyU", "KeyV", "KeyW", "KeyX", "KeyY", "KeyZ",
        "Digit0", "Digit1", "Digit2", "Digit3", "Digit4", "Digit5", "Digit6", "Digit7", "Digit8", "Digit9",
        "Backquote", "Minus", "Equal", "BracketLeft", "BracketRight", "Backslash", "Semicolon", "Quote",
        "Comma", "Period", "Slash", "IntlBackslash",
        "Space", "Enter", "Tab", "Backspace", "Delete", "Insert", "Home", "End", "PageUp", "PageDown", "Escape",
        "ArrowLeft", "ArrowRight", "ArrowUp", "ArrowDown",
        "Numpad0", "Numpad1", "Numpad2", "Numpad3", "Numpad4", "Numpad5", "Numpad6", "Numpad7", "Numpad8", "Numpad9",
        "NumpadEnter",
    };
    const auto i = static_cast<std::size_t>(k);
    return i < names.size() ? names[i] : "Unknown";
}

const char* layoutName(KeyboardLayout l) noexcept
{
    switch (l)
    {
        case KeyboardLayout::Auto:          return "Auto";
        case KeyboardLayout::Qwerty:        return "QWERTY";
        case KeyboardLayout::AzertyMac:     return "AZERTY (Mac)";
        case KeyboardLayout::AzertyWindows: return "AZERTY (Windows)";
        case KeyboardLayout::Qwertz:        return "QWERTZ";
    }
    return "";
}

char32_t layoutChar(KeyboardLayout layout, PhysicalKey key) noexcept
{
    const auto* e = lookup(layout, key);
    return e != nullptr ? e->normal : 0;
}

char32_t layoutShiftedChar(KeyboardLayout layout, PhysicalKey key) noexcept
{
    const auto* e = lookup(layout, key);
    return e != nullptr ? e->shifted : 0;
}

PhysicalKey keyForChar(KeyboardLayout layout, char32_t ch) noexcept
{
    if (ch >= U'A' && ch <= U'Z')
        ch = ch - U'A' + U'a';
    for (int i = 1; i < static_cast<int>(PhysicalKey::Count); ++i)
    {
        const auto k = static_cast<PhysicalKey>(i);
        if (layoutChar(layout, k) == ch)
            return k;
    }
    return PhysicalKey::Unknown;
}

std::string toUtf8(char32_t c)
{
    std::string s;
    if (c < 0x80)
        s += static_cast<char>(c);
    else if (c < 0x800)
    {
        s += static_cast<char>(0xC0 | (c >> 6));
        s += static_cast<char>(0x80 | (c & 0x3F));
    }
    else
    {
        s += static_cast<char>(0xE0 | (c >> 12));
        s += static_cast<char>(0x80 | ((c >> 6) & 0x3F));
        s += static_cast<char>(0x80 | (c & 0x3F));
    }
    return s;
}

} // namespace clv
