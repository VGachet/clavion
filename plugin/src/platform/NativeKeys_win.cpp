// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeKeys.h"

#ifdef _WIN32

#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>

#include <array>
#include <utility>

namespace clv::native {

namespace {

using K = PhysicalKey;

// Set 1 scan codes are positions: they do not depend on the layout.
// Extended keys carry 0xE000.
constexpr std::pair<UINT, PhysicalKey> kScanCodes[] = {
    { 0x1E, K::KeyA }, { 0x30, K::KeyB }, { 0x2E, K::KeyC }, { 0x20, K::KeyD }, { 0x12, K::KeyE },
    { 0x21, K::KeyF }, { 0x22, K::KeyG }, { 0x23, K::KeyH }, { 0x17, K::KeyI }, { 0x24, K::KeyJ },
    { 0x25, K::KeyK }, { 0x26, K::KeyL }, { 0x32, K::KeyM }, { 0x31, K::KeyN }, { 0x18, K::KeyO },
    { 0x19, K::KeyP }, { 0x10, K::KeyQ }, { 0x13, K::KeyR }, { 0x1F, K::KeyS }, { 0x14, K::KeyT },
    { 0x16, K::KeyU }, { 0x2F, K::KeyV }, { 0x11, K::KeyW }, { 0x2D, K::KeyX }, { 0x15, K::KeyY },
    { 0x2C, K::KeyZ },
    { 0x0B, K::Digit0 }, { 0x02, K::Digit1 }, { 0x03, K::Digit2 }, { 0x04, K::Digit3 }, { 0x05, K::Digit4 },
    { 0x06, K::Digit5 }, { 0x07, K::Digit6 }, { 0x08, K::Digit7 }, { 0x09, K::Digit8 }, { 0x0A, K::Digit9 },
    { 0x29, K::Backquote }, { 0x0C, K::Minus }, { 0x0D, K::Equal }, { 0x1A, K::BracketLeft },
    { 0x1B, K::BracketRight }, { 0x2B, K::Backslash }, { 0x27, K::Semicolon }, { 0x28, K::Quote },
    { 0x33, K::Comma }, { 0x34, K::Period }, { 0x35, K::Slash }, { 0x56, K::IntlBackslash },
    { 0x39, K::Space }, { 0x1C, K::Enter }, { 0x0F, K::Tab }, { 0x0E, K::Backspace }, { 0x01, K::Escape },
    { 0xE053, K::Delete }, { 0xE052, K::Insert }, { 0xE047, K::Home }, { 0xE04F, K::End },
    { 0xE049, K::PageUp }, { 0xE051, K::PageDown },
    { 0xE04B, K::ArrowLeft }, { 0xE04D, K::ArrowRight }, { 0xE048, K::ArrowUp }, { 0xE050, K::ArrowDown },
    { 0x52, K::Numpad0 }, { 0x4F, K::Numpad1 }, { 0x50, K::Numpad2 }, { 0x51, K::Numpad3 },
    { 0x4B, K::Numpad4 }, { 0x4C, K::Numpad5 }, { 0x4D, K::Numpad6 }, { 0x47, K::Numpad7 },
    { 0x48, K::Numpad8 }, { 0x49, K::Numpad9 }, { 0xE01C, K::NumpadEnter },
};

int gRefs = 0;
std::array<bool, static_cast<std::size_t>(PhysicalKey::Count)> gWasDown {};
PhysicalKey gLast = PhysicalKey::Unknown;

UINT vkForScan(UINT scan)
{
    return MapVirtualKeyExW(scan, MAPVK_VSC_TO_VK_EX, GetKeyboardLayout(0));
}

bool scanDown(UINT scan)
{
    const UINT vk = vkForScan(scan);
    return vk != 0 && (GetAsyncKeyState(static_cast<int>(vk)) & 0x8000) != 0;
}

/** Finds the key that went down since the last poll (keyPressed calls this). */
void poll()
{
    for (const auto& [scan, key] : kScanCodes)
    {
        const bool down = scanDown(scan);
        auto& was = gWasDown[static_cast<std::size_t>(key)];
        if (down && ! was)
            gLast = key;
        was = down;
    }
}

} // namespace

void acquire() { ++gRefs; }
void release() { if (gRefs > 0) --gRefs; }

PhysicalKey lastKeyDown() noexcept
{
    poll();
    return gLast;
}

bool isKeyDown(PhysicalKey k) noexcept
{
    for (const auto& [scan, key] : kScanCodes)
        if (key == k)
            return scanDown(scan);
    return false;
}

bool isRightShiftDown() noexcept { return (GetAsyncKeyState(VK_RSHIFT) & 0x8000) != 0; }
bool isLeftShiftDown() noexcept { return (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0; }

KeyboardLayout detectLayout() noexcept
{
    const HKL hkl = GetKeyboardLayout(0);
    const UINT atQ = MapVirtualKeyExW(0x10, MAPVK_VSC_TO_VK, hkl);
    const UINT atY = MapVirtualKeyExW(0x15, MAPVK_VSC_TO_VK, hkl);
    if (atQ == 'A')
        return KeyboardLayout::AzertyWindows;
    if (atY == 'Z')
        return KeyboardLayout::Qwertz;
    return KeyboardLayout::Qwerty;
}

} // namespace clv::native

#endif
