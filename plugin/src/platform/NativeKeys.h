// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/keys/Keys.h"

/** Platform keyboard layer (SPEC PR-KBD).

    JUCE only reports the character of a key. FL-style shortcuts also need the
    physical key position (digit row on AZERTY, typing piano), the side of
    Shift (Right-Shift slicing) and key releases (typing piano note-offs).

    macOS: an NSEvent local monitor inside the host process (Live) records the
    virtual key codes; events are always passed on unchanged.
    Windows: scan codes through MapVirtualKeyEx and GetAsyncKeyState. */
namespace clv::native {

/** Installs the monitor (ref-counted, message thread). */
void acquire();
void release();

/** Physical key of the most recent key-down, or Unknown. */
PhysicalKey lastKeyDown() noexcept;

bool isKeyDown(PhysicalKey k) noexcept;
bool isRightShiftDown() noexcept;
bool isLeftShiftDown() noexcept;

/** Detected layout of the active input source (never Auto). */
KeyboardLayout detectLayout() noexcept;

} // namespace clv::native
