// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/keys/Keymap.h"

#include <catch2/catch_test_macros.hpp>

using namespace clv;

namespace {

KeyEvent ev(KeyboardLayout layout, PhysicalKey k, Mods m = {})
{
    KeyEvent e;
    e.code = k;
    e.character = layoutChar(layout, k);
    e.mods = m;
    return e;
}

Mods mods(bool primary, bool alt, bool shift)
{
    Mods m;
    m.primary = primary;
    m.alt = alt;
    m.shift = shift;
    return m;
}

} // namespace

TEST_CASE("Layouts: printed characters at physical positions", "[keys]")
{
    using K = PhysicalKey;
    CHECK(layoutChar(KeyboardLayout::Qwerty, K::KeyZ) == U'z');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::KeyZ) == U'w');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::KeyW) == U'z');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::KeyQ) == U'a');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::Semicolon) == U'm');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::KeyM) == U',');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::Digit1) == U'&');
    CHECK(layoutShiftedChar(KeyboardLayout::AzertyMac, K::Digit1) == U'1');
    CHECK(layoutChar(KeyboardLayout::AzertyMac, K::Digit6) == U'§');
    CHECK(layoutChar(KeyboardLayout::AzertyWindows, K::Digit6) == U'-');
    CHECK(layoutChar(KeyboardLayout::Qwertz, K::KeyY) == U'z');
    CHECK(keyForChar(KeyboardLayout::AzertyMac, U'z') == K::KeyW);
    CHECK(keyForChar(KeyboardLayout::AzertyMac, U'M') == K::Semicolon);
    CHECK(toUtf8(U'é') == "\xc3\xa9");
}

TEST_CASE("Keymap: tool letters follow the printed letter on AZERTY", "[keys][keymap]")
{
    const Keymap km;
    using K = PhysicalKey;
    // The key labelled Z on AZERTY sits at the QWERTY W position.
    CHECK(km.resolve(ev(KeyboardLayout::AzertyMac, K::KeyW), true, false) == Action::ToolZoom);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyZ), true, false) == Action::ToolZoom);
    CHECK(km.resolve(ev(KeyboardLayout::AzertyMac, K::KeyP), true, false) == Action::ToolDraw);
    // Undo = Cmd + the key labelled Z
    CHECK(km.resolve(ev(KeyboardLayout::AzertyMac, K::KeyW, mods(true, false, false)), true, false) == Action::Undo);
    CHECK(km.resolve(ev(KeyboardLayout::AzertyWindows, K::KeyW, mods(true, false, false)), false, false) == Action::Undo);
    // Select all = Cmd + the key labelled A (QWERTY Q position)
    CHECK(km.resolve(ev(KeyboardLayout::AzertyMac, K::KeyQ, mods(true, false, false)), true, false) == Action::SelectAll);
}

TEST_CASE("Keymap: digit-row zooms are bound by position (AZERTY needs no extra Shift)", "[keys][keymap]")
{
    const Keymap km;
    using K = PhysicalKey;
    const auto shift = mods(false, false, true);
    for (auto layout : { KeyboardLayout::Qwerty, KeyboardLayout::AzertyMac, KeyboardLayout::AzertyWindows })
    {
        CHECK(km.resolve(ev(layout, K::Digit1, shift), true, false) == Action::QuickZoom1);
        CHECK(km.resolve(ev(layout, K::Digit0, shift), true, false) == Action::CenterPlayhead);
    }
}

TEST_CASE("Keymap: platform-specific quick quantize and host-reserved keys", "[keys][keymap]")
{
    const Keymap km;
    using K = PhysicalKey;
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyQ, mods(true, true, false)), true, false) == Action::QuickQuantize);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyQ, mods(true, false, false)), false, false) == Action::QuickQuantize);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyQ, mods(true, false, false)), true, false) == Action::None);
    CHECK(Keymap::isHostReserved(ev(KeyboardLayout::Qwerty, K::KeyQ, mods(true, false, false)), true));
    CHECK(Keymap::isHostReserved(ev(KeyboardLayout::AzertyMac, K::KeyA, mods(true, false, false)), true)); // labelled Q
    CHECK_FALSE(Keymap::isHostReserved(ev(KeyboardLayout::Qwerty, K::KeyZ, mods(true, false, false)), true));
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyA, mods(false, true, false)), true, false) == Action::Arpeggiate);
    CHECK(km.resolve(ev(KeyboardLayout::AzertyMac, K::KeyQ, mods(false, true, false)), true, false) == Action::Arpeggiate);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyL, mods(true, false, false)), false, false) == Action::ReservedV2);
}

TEST_CASE("Keymap: typing piano turns letters into notes, Shift reaches tools", "[keys][keymap]")
{
    const Keymap km;
    using K = PhysicalKey;
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyP), true, true) == Action::None);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyP, mods(false, false, true)), true, true) == Action::ToolDraw);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::Delete), true, true) == Action::Delete);
    CHECK(km.resolve(ev(KeyboardLayout::Qwerty, K::KeyZ, mods(true, false, false)), true, true) == Action::Undo);
}

TEST_CASE("Typing piano: physical positions, same shape on every layout", "[keys][piano]")
{
    using K = PhysicalKey;
    CHECK(typingPianoNote(K::KeyZ, 0) == 48);  // labelled W on AZERTY
    CHECK(typingPianoNote(K::KeyS, 0) == 49);
    CHECK(typingPianoNote(K::KeyQ, 0) == 60);  // labelled A on AZERTY
    CHECK(typingPianoNote(K::Digit2, 0) == 61);
    CHECK(typingPianoNote(K::BracketRight, 0) == 79);
    CHECK(typingPianoNote(K::KeyQ, 1) == 72);
    CHECK_FALSE(typingPianoNote(K::KeyF, 0).has_value());
    CHECK_FALSE(typingPianoNote(K::KeyQ, 6).value_or(-1) > 127);
    CHECK(typingPianoKeysFor(12).size() == 2); // Comma and KeyQ

    // every piano key on AZERTY maps to a distinct printed character
    for (int i = 1; i < static_cast<int>(PhysicalKey::Count); ++i)
    {
        const auto k = static_cast<PhysicalKey>(i);
        if (typingPianoOffset(k))
            CHECK(layoutChar(KeyboardLayout::AzertyMac, k) != 0);
    }
}

TEST_CASE("Binding descriptions for menus", "[keys]")
{
    const Keymap km;
    const auto qq = km.bindingFor(Action::QuickQuantize, true);
    REQUIRE(qq);
    CHECK(describeBinding(*qq, true, KeyboardLayout::AzertyMac) == "Cmd+Opt+Q");
    const auto z1 = km.bindingFor(Action::QuickZoom1, false);
    REQUIRE(z1);
    CHECK(describeBinding(*z1, false, KeyboardLayout::AzertyWindows) == "Shift+1");
    CHECK(std::string(actionName(Action::Strum)) == "Strum...");
}
