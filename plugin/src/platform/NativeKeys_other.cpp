// SPDX-License-Identifier: GPL-3.0-or-later
// Fallback for platforms without a native layer (Linux builds of the core UI).
#include "NativeKeys.h"

#if ! defined(_WIN32) && ! defined(__APPLE__)

namespace clv::native {

void acquire() {}
void release() {}
PhysicalKey lastKeyDown() noexcept { return PhysicalKey::Unknown; }
bool isKeyDown(PhysicalKey) noexcept { return false; }
bool isRightShiftDown() noexcept { return false; }
bool isLeftShiftDown() noexcept { return false; }
KeyboardLayout detectLayout() noexcept { return KeyboardLayout::Qwerty; }

} // namespace clv::native

#endif
