// SPDX-License-Identifier: GPL-3.0-or-later
#include "clavion/keys/Keymap.h"

#include <algorithm>
#include <array>

namespace clv {

const char* actionName(Action a) noexcept
{
    switch (a)
    {
        case Action::None: return "None";
        case Action::ToolDraw: return "Draw";
        case Action::ToolPaint: return "Paint";
        case Action::ToolPaintDrum: return "Paint drum";
        case Action::ToolDelete: return "Delete tool";
        case Action::ToolMute: return "Mute tool";
        case Action::ToolSlice: return "Slice";
        case Action::ToolSelect: return "Select";
        case Action::ToolZoom: return "Zoom";
        case Action::ToolPlayback: return "Playback";
        case Action::ToolInterpolate: return "Interpolate";
        case Action::TogglePorta: return "Portamento";
        case Action::ToggleSlide: return "Slide";
        case Action::NextLaneProperty: return "Next property";
        case Action::PrevLaneProperty: return "Previous property";
        case Action::ToggleKeyboardView: return "Keyboard view";
        case Action::ToggleGlobalSnap: return "Toggle snap";
        case Action::ToggleEventEditor: return "Show event editor";
        case Action::ToggleTypingPiano: return "Typing keyboard to piano";
        case Action::ToggleGhosts: return "Ghost channels";
        case Action::ToggleGridHighlights: return "Note grid highlights";
        case Action::ToggleResizeFromLeft: return "Allow resizing from left";
        case Action::Undo: return "Undo";
        case Action::Redo: return "Redo";
        case Action::Cut: return "Cut";
        case Action::Copy: return "Copy";
        case Action::Paste: return "Paste";
        case Action::Delete: return "Delete";
        case Action::Duplicate: return "Duplicate";
        case Action::SelectAll: return "Select all";
        case Action::Deselect: return "Deselect";
        case Action::ShiftLeft: return "Shift left";
        case Action::ShiftRight: return "Shift right";
        case Action::RotateLeft: return "Rotate left";
        case Action::RotateRight: return "Rotate right";
        case Action::TransposeUp: return "Transpose up";
        case Action::TransposeDown: return "Transpose down";
        case Action::OctaveUp: return "Transpose one octave up";
        case Action::OctaveDown: return "Transpose one octave down";
        case Action::DiscardLengths: return "Discard lengths";
        case Action::ChangeColor: return "Change color";
        case Action::Mute: return "Mute";
        case Action::Unmute: return "Unmute";
        case Action::InsertSpace: return "Insert space";
        case Action::SliceInsertSpace: return "Slice & insert space";
        case Action::DeleteSpace: return "Delete space";
        case Action::SelectOneRandom: return "Select one at random";
        case Action::SelectMoreRandom: return "Select more at random";
        case Action::SelectByColor: return "Select by color";
        case Action::SelectOdd: return "Select odd";
        case Action::InvertSelection: return "Invert selection";
        case Action::SelectTimeAroundSelection: return "Select time around selection";
        case Action::SelectPrevTime: return "Select previous time";
        case Action::SelectNextTime: return "Select next time";
        case Action::Group: return "Group";
        case Action::Ungroup: return "Ungroup";
        case Action::QuickQuantize: return "Quick quantize";
        case Action::QuickQuantizeStarts: return "Quick quantize start times";
        case Action::Quantize: return "Quantize...";
        case Action::QuickChop: return "Quick chop";
        case Action::Chop: return "Chop...";
        case Action::Glue: return "Glue";
        case Action::Arpeggiate: return "Arpeggiate...";
        case Action::Strum: return "Strum...";
        case Action::Flip: return "Flip...";
        case Action::ZoomIn: return "Zoom in";
        case Action::ZoomOut: return "Zoom out";
        case Action::QuickZoom1: return "Quick zoom 1";
        case Action::QuickZoom2: return "Quick zoom 2";
        case Action::QuickZoom3: return "Quick zoom 3";
        case Action::ZoomOutFar: return "Zoom out far";
        case Action::ZoomSelection: return "Zoom on selection";
        case Action::ZoomFit: return "Fit notes";
        case Action::CenterPlayhead: return "Center";
        case Action::ImportMidi: return "Import MIDI file...";
        case Action::ExportMidi: return "Export as MIDI file...";
        case Action::AddMarker: return "Add marker";
        case Action::AddAutoMarker: return "Add auto marker";
        case Action::ReservedV2: return "(v2)";
        case Action::Escape: return "Escape";
        case Action::Count: break;
    }
    return "";
}

namespace {

Mods m(bool primary, bool alt, bool shift)
{
    Mods x;
    x.primary = primary;
    x.alt = alt;
    x.shift = shift;
    return x;
}

Binding ch(Action a, char32_t c, Mods mods = {})
{
    Binding b;
    b.action = a;
    b.kind = BindKind::Char;
    b.character = c;
    b.mods = mods;
    return b;
}

Binding key(Action a, PhysicalKey k, Mods mods = {})
{
    Binding b;
    b.action = a;
    b.kind = BindKind::Physical;
    b.code = k;
    b.mods = mods;
    return b;
}

Binding macOnly(Binding b) { b.macOnly = true; return b; }
Binding winOnly(Binding b) { b.winOnly = true; return b; }

using K = PhysicalKey;

} // namespace

std::vector<Binding> defaultBindings()
{
    const Mods P = m(true, false, false), A = m(false, true, false), S = m(false, false, true);
    const Mods PS = m(true, false, true), PA = m(true, true, false), AS = m(false, true, true);

    return {
        // single-key tools (by character: follows the letters printed on the keys)
        ch(Action::ToolDraw, U'p'), ch(Action::ToolPaint, U'b'), ch(Action::ToolPaintDrum, U'n'),
        ch(Action::ToolDelete, U'd'), ch(Action::ToolMute, U't'), ch(Action::ToolSlice, U'c'),
        ch(Action::ToolSelect, U'e'), ch(Action::ToolZoom, U'z'), ch(Action::ToolPlayback, U'y'),
        ch(Action::ToolInterpolate, U'i'),
        ch(Action::TogglePorta, U'o'), ch(Action::ToggleSlide, U's'),
        ch(Action::NextLaneProperty, U'f'), ch(Action::PrevLaneProperty, U'f', S),
        ch(Action::ToggleKeyboardView, U'm'),
        key(Action::ToggleGlobalSnap, K::Backspace), key(Action::Delete, K::Delete),
        key(Action::ToggleEventEditor, K::Enter, S),
        key(Action::Escape, K::Escape),

        // edit
        ch(Action::Undo, U'z', P), ch(Action::Redo, U'z', PS), ch(Action::Redo, U'y', P),
        ch(Action::Cut, U'x', P), ch(Action::Copy, U'c', P), ch(Action::Paste, U'v', P),
        ch(Action::Duplicate, U'b', P), ch(Action::SelectAll, U'a', P), ch(Action::Deselect, U'd', P),
        key(Action::ShiftLeft, K::ArrowLeft, S), key(Action::ShiftRight, K::ArrowRight, S),
        key(Action::RotateLeft, K::ArrowLeft, PS), key(Action::RotateRight, K::ArrowRight, PS),
        key(Action::TransposeUp, K::ArrowUp, S), key(Action::TransposeDown, K::ArrowDown, S),
        key(Action::OctaveUp, K::ArrowUp, P), key(Action::OctaveDown, K::ArrowDown, P),
        ch(Action::DiscardLengths, U'd', S), ch(Action::ChangeColor, U'c', A),
        ch(Action::Mute, U'm', A), ch(Action::Unmute, U'm', AS),
        key(Action::InsertSpace, K::Insert, P), key(Action::SliceInsertSpace, K::Insert, PA),
        key(Action::DeleteSpace, K::Delete, P),
        key(Action::ToggleResizeFromLeft, K::Home, PA),

        // select
        ch(Action::SelectOneRandom, U'r', S), ch(Action::SelectMoreRandom, U'm', S),
        ch(Action::SelectByColor, U'c', S), ch(Action::SelectOdd, U'o', S), ch(Action::InvertSelection, U'i', S),
        key(Action::SelectTimeAroundSelection, K::Enter, P),
        key(Action::SelectPrevTime, K::ArrowLeft, P), key(Action::SelectNextTime, K::ArrowRight, P),

        // group
        ch(Action::Group, U'g', S), ch(Action::Ungroup, U'g', A),

        // tools menu (v1)
        winOnly(ch(Action::QuickQuantize, U'q', P)), macOnly(ch(Action::QuickQuantize, U'q', PA)),
        ch(Action::QuickQuantizeStarts, U'q', S), ch(Action::Quantize, U'q', A),
        ch(Action::QuickChop, U'u', P), ch(Action::Chop, U'u', A), ch(Action::Glue, U'g', P),
        ch(Action::Arpeggiate, U'a', A), ch(Action::Strum, U's', A), ch(Action::Flip, U'y', A),

        // tools menu (v2: reserved, no action)
        ch(Action::ReservedV2, U'l', P), ch(Action::ReservedV2, U'l', A), ch(Action::ReservedV2, U'e', A),
        ch(Action::ReservedV2, U'p', A), ch(Action::ReservedV2, U'f', A), ch(Action::ReservedV2, U'w', A),
        ch(Action::ReservedV2, U'k', A), ch(Action::ReservedV2, U'r', A), ch(Action::ReservedV2, U'x', A),
        ch(Action::ReservedV2, U'o', A),

        // view / zoom (digit row by position: AZERTY needs Shift for digits)
        key(Action::ZoomIn, K::PageUp), key(Action::ZoomOut, K::PageDown),
        key(Action::QuickZoom1, K::Digit1, S), key(Action::QuickZoom2, K::Digit2, S),
        key(Action::QuickZoom3, K::Digit3, S), key(Action::ZoomOutFar, K::Digit4, S),
        key(Action::ZoomSelection, K::Digit5, S), key(Action::ZoomFit, K::Digit6, S),
        key(Action::CenterPlayhead, K::Digit0, S),
        ch(Action::ToggleGhosts, U'v', A), ch(Action::ToggleGridHighlights, U'b', A),

        // typing piano, files, markers
        ch(Action::ToggleTypingPiano, U't', P),
        ch(Action::ImportMidi, U'm', P), ch(Action::ExportMidi, U'm', PS),
        ch(Action::AddMarker, U't', A), ch(Action::AddAutoMarker, U't', PA),
    };
}

std::string describeBinding(const Binding& b, bool mac, KeyboardLayout layout)
{
    std::string s;
    if (b.mods.primary) s += mac ? "Cmd+" : "Ctrl+";
    if (b.mods.alt) s += mac ? "Opt+" : "Alt+";
    if (b.mods.shift) s += "Shift+";

    if (b.kind == BindKind::Char)
    {
        char32_t c = b.character;
        if (c >= U'a' && c <= U'z')
            c = c - U'a' + U'A';
        s += toUtf8(c);
    }
    else
    {
        switch (b.code)
        {
            case PhysicalKey::ArrowLeft: s += "Left"; break;
            case PhysicalKey::ArrowRight: s += "Right"; break;
            case PhysicalKey::ArrowUp: s += "Up"; break;
            case PhysicalKey::ArrowDown: s += "Down"; break;
            case PhysicalKey::PageUp: s += "PgUp"; break;
            case PhysicalKey::PageDown: s += "PgDn"; break;
            case PhysicalKey::Backspace: s += "Backspace"; break;
            case PhysicalKey::Delete: s += "Del"; break;
            case PhysicalKey::Insert: s += "Ins"; break;
            case PhysicalKey::Enter: s += "Enter"; break;
            case PhysicalKey::Home: s += "Home"; break;
            case PhysicalKey::Escape: s += "Esc"; break;
            default:
                if (b.code >= PhysicalKey::Digit0 && b.code <= PhysicalKey::Digit9)
                    s += static_cast<char>('0' + (static_cast<int>(b.code) - static_cast<int>(PhysicalKey::Digit0)));
                else
                    s += toUtf8(layoutChar(layout, b.code));
        }
    }
    return s;
}

Action Keymap::resolve(const KeyEvent& e, bool mac, bool typingPianoOn) const noexcept
{
    Mods mods = e.mods;
    const bool singleKeyWithShift = typingPianoOn && mods.shift && ! mods.primary && ! mods.alt;

    auto matches = [&](const Binding& b, const Mods& want) {
        if ((b.macOnly && ! mac) || (b.winOnly && mac))
            return false;
        if (! (b.mods == want))
            return false;
        if (b.kind == BindKind::Physical)
            return b.code == e.code;
        char32_t c = e.character;
        if (c >= U'A' && c <= U'Z')
            c = c - U'A' + U'a';
        return c != 0 && c == b.character;
    };

    if (typingPianoOn && mods.none() && typingPianoOffset(e.code))
        return Action::None; // the key plays a note

    for (const auto& b : bindings_)
    {
        if (singleKeyWithShift && b.mods.none() && matches(b, Mods {}))
            return b.action; // Shift+P = Draw while the typing piano is on
        if (matches(b, mods))
        {
            if (typingPianoOn && b.mods.none() && b.kind == BindKind::Char)
                continue; // letters are notes now
            return b.action;
        }
    }
    return Action::None;
}

std::optional<Binding> Keymap::bindingFor(Action a, bool mac) const noexcept
{
    for (const auto& b : bindings_)
        if (b.action == a && ! (b.macOnly && ! mac) && ! (b.winOnly && mac))
            return b;
    return std::nullopt;
}

bool Keymap::isHostReserved(const KeyEvent& e, bool mac) noexcept
{
    if (! mac || ! e.mods.primary || e.mods.alt)
        return false;
    char32_t c = e.character;
    if (c >= U'A' && c <= U'Z')
        c = c - U'A' + U'a';
    return c == U'q' || c == U'w' || c == U's' || c == U'h' || c == U',';
}

std::optional<int> typingPianoOffset(PhysicalKey k) noexcept
{
    using P = PhysicalKey;
    switch (k)
    {
        // lower octave: bottom row = white keys, home row = black keys
        case P::KeyZ: return 0;   case P::KeyS: return 1;  case P::KeyX: return 2;   case P::KeyD: return 3;
        case P::KeyC: return 4;   case P::KeyV: return 5;  case P::KeyG: return 6;   case P::KeyB: return 7;
        case P::KeyH: return 8;   case P::KeyN: return 9;  case P::KeyJ: return 10;  case P::KeyM: return 11;
        case P::Comma: return 12; case P::KeyL: return 13; case P::Period: return 14; case P::Semicolon: return 15;
        case P::Slash: return 16;
        // upper octave: top row = white keys, digit row = black keys
        case P::KeyQ: return 12;  case P::Digit2: return 13; case P::KeyW: return 14; case P::Digit3: return 15;
        case P::KeyE: return 16;  case P::KeyR: return 17;   case P::Digit5: return 18; case P::KeyT: return 19;
        case P::Digit6: return 20; case P::KeyY: return 21;  case P::Digit7: return 22; case P::KeyU: return 23;
        case P::KeyI: return 24;  case P::Digit9: return 25; case P::KeyO: return 26; case P::Digit0: return 27;
        case P::KeyP: return 28;  case P::BracketLeft: return 29; case P::Equal: return 30; case P::BracketRight: return 31;
        default: return std::nullopt;
    }
}

std::vector<PhysicalKey> typingPianoKeysFor(int offset)
{
    std::vector<PhysicalKey> keys;
    for (int i = 1; i < static_cast<int>(PhysicalKey::Count); ++i)
    {
        const auto k = static_cast<PhysicalKey>(i);
        if (const auto o = typingPianoOffset(k); o && *o == offset)
            keys.push_back(k);
    }
    return keys;
}

std::optional<int> typingPianoNote(PhysicalKey k, int octaveShift) noexcept
{
    const auto o = typingPianoOffset(k);
    if (! o)
        return std::nullopt;
    const int note = 48 + *o + 12 * std::clamp(octaveShift, -4, 4);
    if (note < 0 || note > 127)
        return std::nullopt;
    return note;
}

} // namespace clv
