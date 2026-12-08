// SPDX-License-Identifier: GPL-3.0-or-later
#include "NativeKeys.h"

#import <AppKit/AppKit.h>
#import <Carbon/Carbon.h>

#include <array>
#include <atomic>

namespace clv::native {

namespace {

id gMonitor = nil;
int gRefs = 0;
std::atomic<PhysicalKey> gLast { PhysicalKey::Unknown };
std::array<std::atomic<bool>, static_cast<std::size_t>(PhysicalKey::Count)> gDown {};
std::atomic<bool> gLeftShift { false }, gRightShift { false };

// Device-dependent modifier bits (IOKit NX_DEVICE*KEYMASK).
constexpr NSUInteger kLeftShiftBit = 0x02;
constexpr NSUInteger kRightShiftBit = 0x04;

bool isIsoKeyboard()
{
    return KBGetLayoutType(LMGetKbdType()) == kKeyboardISO;
}

PhysicalKey fromKeyCode(unsigned short code)
{
    using K = PhysicalKey;
    switch (code)
    {
        case kVK_ANSI_A: return K::KeyA;
        case kVK_ANSI_B: return K::KeyB;
        case kVK_ANSI_C: return K::KeyC;
        case kVK_ANSI_D: return K::KeyD;
        case kVK_ANSI_E: return K::KeyE;
        case kVK_ANSI_F: return K::KeyF;
        case kVK_ANSI_G: return K::KeyG;
        case kVK_ANSI_H: return K::KeyH;
        case kVK_ANSI_I: return K::KeyI;
        case kVK_ANSI_J: return K::KeyJ;
        case kVK_ANSI_K: return K::KeyK;
        case kVK_ANSI_L: return K::KeyL;
        case kVK_ANSI_M: return K::KeyM;
        case kVK_ANSI_N: return K::KeyN;
        case kVK_ANSI_O: return K::KeyO;
        case kVK_ANSI_P: return K::KeyP;
        case kVK_ANSI_Q: return K::KeyQ;
        case kVK_ANSI_R: return K::KeyR;
        case kVK_ANSI_S: return K::KeyS;
        case kVK_ANSI_T: return K::KeyT;
        case kVK_ANSI_U: return K::KeyU;
        case kVK_ANSI_V: return K::KeyV;
        case kVK_ANSI_W: return K::KeyW;
        case kVK_ANSI_X: return K::KeyX;
        case kVK_ANSI_Y: return K::KeyY;
        case kVK_ANSI_Z: return K::KeyZ;
        case kVK_ANSI_0: return K::Digit0;
        case kVK_ANSI_1: return K::Digit1;
        case kVK_ANSI_2: return K::Digit2;
        case kVK_ANSI_3: return K::Digit3;
        case kVK_ANSI_4: return K::Digit4;
        case kVK_ANSI_5: return K::Digit5;
        case kVK_ANSI_6: return K::Digit6;
        case kVK_ANSI_7: return K::Digit7;
        case kVK_ANSI_8: return K::Digit8;
        case kVK_ANSI_9: return K::Digit9;
        case kVK_ANSI_Minus: return K::Minus;
        case kVK_ANSI_Equal: return K::Equal;
        case kVK_ANSI_LeftBracket: return K::BracketLeft;
        case kVK_ANSI_RightBracket: return K::BracketRight;
        case kVK_ANSI_Backslash: return K::Backslash;
        case kVK_ANSI_Semicolon: return K::Semicolon;
        case kVK_ANSI_Quote: return K::Quote;
        case kVK_ANSI_Comma: return K::Comma;
        case kVK_ANSI_Period: return K::Period;
        case kVK_ANSI_Slash: return K::Slash;
        // Apple ISO keyboards swap these two codes.
        case kVK_ANSI_Grave: return isIsoKeyboard() ? K::IntlBackslash : K::Backquote;
        case kVK_ISO_Section: return isIsoKeyboard() ? K::Backquote : K::IntlBackslash;
        case kVK_Space: return K::Space;
        case kVK_Return: return K::Enter;
        case kVK_Tab: return K::Tab;
        case kVK_Delete: return K::Backspace;
        case kVK_ForwardDelete: return K::Delete;
        case kVK_Help: return K::Insert;
        case kVK_Home: return K::Home;
        case kVK_End: return K::End;
        case kVK_PageUp: return K::PageUp;
        case kVK_PageDown: return K::PageDown;
        case kVK_Escape: return K::Escape;
        case kVK_LeftArrow: return K::ArrowLeft;
        case kVK_RightArrow: return K::ArrowRight;
        case kVK_UpArrow: return K::ArrowUp;
        case kVK_DownArrow: return K::ArrowDown;
        case kVK_ANSI_Keypad0: return K::Numpad0;
        case kVK_ANSI_Keypad1: return K::Numpad1;
        case kVK_ANSI_Keypad2: return K::Numpad2;
        case kVK_ANSI_Keypad3: return K::Numpad3;
        case kVK_ANSI_Keypad4: return K::Numpad4;
        case kVK_ANSI_Keypad5: return K::Numpad5;
        case kVK_ANSI_Keypad6: return K::Numpad6;
        case kVK_ANSI_Keypad7: return K::Numpad7;
        case kVK_ANSI_Keypad8: return K::Numpad8;
        case kVK_ANSI_Keypad9: return K::Numpad9;
        case kVK_ANSI_KeypadEnter: return K::NumpadEnter;
        default: return K::Unknown;
    }
}

void setDown(PhysicalKey k, bool down)
{
    if (k != PhysicalKey::Unknown)
        gDown[static_cast<std::size_t>(k)].store(down, std::memory_order_relaxed);
}

} // namespace

void acquire()
{
    if (gRefs++ > 0)
        return;

    const NSEventMask mask = NSEventMaskKeyDown | NSEventMaskKeyUp | NSEventMaskFlagsChanged;
    gMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask
                                                     handler:^NSEvent*(NSEvent* event) {
        switch (event.type)
        {
            case NSEventTypeKeyDown:
            {
                const auto k = fromKeyCode(event.keyCode);
                gLast.store(k, std::memory_order_relaxed);
                setDown(k, true);
                break;
            }
            case NSEventTypeKeyUp:
                setDown(fromKeyCode(event.keyCode), false);
                break;
            case NSEventTypeFlagsChanged:
            {
                const NSUInteger flags = event.modifierFlags;
                gLeftShift.store((flags & kLeftShiftBit) != 0, std::memory_order_relaxed);
                gRightShift.store((flags & kRightShiftBit) != 0, std::memory_order_relaxed);
                break;
            }
            default:
                break;
        }
        return event; // never swallow: the host keeps every key
    }];
}

void release()
{
    if (gRefs == 0 || --gRefs > 0)
        return;

    if (gMonitor != nil)
        [NSEvent removeMonitor:gMonitor];
    gMonitor = nil;
    for (auto& d : gDown)
        d.store(false);
}

PhysicalKey lastKeyDown() noexcept { return gLast.load(std::memory_order_relaxed); }

bool isKeyDown(PhysicalKey k) noexcept
{
    return k != PhysicalKey::Unknown && gDown[static_cast<std::size_t>(k)].load(std::memory_order_relaxed);
}

bool isRightShiftDown() noexcept { return gRightShift.load(std::memory_order_relaxed); }
bool isLeftShiftDown() noexcept { return gLeftShift.load(std::memory_order_relaxed); }

KeyboardLayout detectLayout() noexcept
{
    KeyboardLayout result = KeyboardLayout::Qwerty;
    TISInputSourceRef source = TISCopyCurrentKeyboardLayoutInputSource();
    if (source == nullptr)
        return result;

    const auto data = static_cast<CFDataRef>(TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData));
    if (data != nullptr)
    {
        const auto* layout = reinterpret_cast<const UCKeyboardLayout*>(CFDataGetBytePtr(data));
        const auto charFor = [layout](UInt16 code) -> UniChar {
            UInt32 dead = 0;
            UniChar chars[4] = {};
            UniCharCount len = 0;
            if (UCKeyTranslate(layout, code, kUCKeyActionDisplay, 0, LMGetKbdType(), kUCKeyTranslateNoDeadKeysBit,
                               &dead, 4, &len, chars) != noErr || len == 0)
                return 0;
            return chars[0];
        };

        const auto q = charFor(kVK_ANSI_Q);
        const auto y = charFor(kVK_ANSI_Y);
        if (q == 'a' || q == 'A')
            result = KeyboardLayout::AzertyMac;
        else if (y == 'z' || y == 'Z')
            result = KeyboardLayout::Qwertz;
    }
    CFRelease(source);
    return result;
}

} // namespace clv::native
