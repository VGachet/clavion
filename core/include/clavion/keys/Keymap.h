// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "clavion/keys/Keys.h"

#include <optional>
#include <string>
#include <vector>

namespace clv {

/** Every keyboard-reachable command (SPEC PR-KEY, PR-MENU). */
enum class Action : std::uint16_t
{
    None,
    // tools
    ToolDraw, ToolPaint, ToolPaintDrum, ToolDelete, ToolMute, ToolSlice, ToolSelect, ToolZoom, ToolPlayback, ToolInterpolate,
    TogglePorta, ToggleSlide, NextLaneProperty, PrevLaneProperty, ToggleKeyboardView,
    ToggleGlobalSnap, ToggleEventEditor, ToggleTypingPiano, ToggleGhosts, ToggleGridHighlights, ToggleResizeFromLeft,
    // edit
    Undo, Redo, Cut, Copy, Paste, Delete, Duplicate, SelectAll, Deselect,
    ShiftLeft, ShiftRight, RotateLeft, RotateRight, TransposeUp, TransposeDown, OctaveUp, OctaveDown,
    DiscardLengths, ChangeColor, Mute, Unmute, InsertSpace, SliceInsertSpace, DeleteSpace,
    // select
    SelectOneRandom, SelectMoreRandom, SelectByColor, SelectOdd, InvertSelection, SelectTimeAroundSelection,
    SelectPrevTime, SelectNextTime,
    // group
    Group, Ungroup,
    // tools menu
    QuickQuantize, QuickQuantizeStarts, Quantize, QuickChop, Chop, Glue, Arpeggiate, Strum, Flip,
    // view / zoom
    ZoomIn, ZoomOut, QuickZoom1, QuickZoom2, QuickZoom3, ZoomOutFar, ZoomSelection, ZoomFit, CenterPlayhead,
    // file
    ImportMidi, ExportMidi,
    // markers
    AddMarker, AddAutoMarker,
    // v2 shortcuts reserved (no action in v1)
    ReservedV2,
    Escape,
    Count
};

const char* actionName(Action a) noexcept;

/** How a binding matches a key. */
enum class BindKind : std::uint8_t
{
    Char,     // the key that carries this character on the active layout
    Physical, // a key position, whatever the layout
};

struct Binding
{
    Action action = Action::None;
    BindKind kind = BindKind::Char;
    char32_t character = 0;
    PhysicalKey code = PhysicalKey::Unknown;
    Mods mods;
    bool macOnly = false;
    bool winOnly = false;
};

/** Default bindings, following FL Studio's piano roll shortcuts. */
std::vector<Binding> defaultBindings();

/** Human-readable shortcut for menus ("Cmd+Opt+Q", "Shift+Q"...). */
std::string describeBinding(const Binding& b, bool mac, KeyboardLayout layout);

class Keymap
{
public:
    explicit Keymap(std::vector<Binding> bindings = defaultBindings()) : bindings_(std::move(bindings)) {}

    /** Resolves a key event. When the typing piano is on, single-key shortcuts
        need Shift (Shift+P = Draw), as in FL Studio. */
    Action resolve(const KeyEvent& e, bool mac, bool typingPianoOn) const noexcept;

    /** First binding for an action on this platform (for menus). */
    std::optional<Binding> bindingFor(Action a, bool mac) const noexcept;

    /** Shortcuts the plugin must never capture inside a DAW (Cmd+Q, Cmd+W, Cmd+S...). */
    static bool isHostReserved(const KeyEvent& e, bool mac) noexcept;

    const std::vector<Binding>& bindings() const noexcept { return bindings_; }

private:
    std::vector<Binding> bindings_;
};

// ---------------------------------------------------------------------------
// Typing keyboard to piano (SPEC KBD-5..9): bound by physical position.
// ---------------------------------------------------------------------------
/** Semitone offset from the base note (base = 48 at octave 0), or nullopt. */
std::optional<int> typingPianoOffset(PhysicalKey k) noexcept;

/** Key for a given offset (for drawing letters on the on-screen keyboard). */
std::vector<PhysicalKey> typingPianoKeysFor(int offset);

/** Note for a key with an octave shift (-4..4), clamped to 0..127. */
std::optional<int> typingPianoNote(PhysicalKey k, int octaveShift) noexcept;

} // namespace clv
