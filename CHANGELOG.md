# Changelog

Format: [Keep a Changelog](https://keepachangelog.com/). Versions follow [SemVer](https://semver.org/).

## [Unreleased]

### Changed
- Clicking a note makes it the exact template of the next notes, colour included: the toolbar colour and the Slide / Porta toggles follow the note. Accepting the Note properties dialog does the same.
- New "Temper chrome" look: near-black surfaces, chrome gradients, slanted buttons and tags, chrome-reflection notes, diamond event-lane heads, chamfered dialogs with chrome knobs (value ring, needle, value tag). Layout metrics follow the style spec (toolbar 44 px, rows 13 px, 17 px steps by default).
- Embedded fonts: Chakra Petch for all text, Pirata One for titles only (both SIL OFL 1.1, see THIRD_PARTY.md).

### Added
- Full piano roll editor: Draw, Paint, Paint drum, Delete, Mute, Slice, Select, Zoom and Playback tools with FL-style clicks and modifiers (Alt = no snap, Shift = clone, right-Shift = slice/stretch, middle drag = pan...).
- Event lane for velocity, pan, release, Mod X, Mod Y, fine pitch and repeats (freehand, line, constant, reset), Alt+wheel editing, note properties dialog.
- Quantize, Chop, Arpeggiate, Strum and Flip dialogs with live preview; Quick quantize, Quick chop, Glue. Original groove, chop and arp presets.
- Edit, Select, Group, View, Snap and Zoom menus; undo/redo history (diff-based); clipboard shared between instances; markers; pattern length.
- Snap modes (Main, Line, Cell, steps, beats, bar, events, markers) and scales (16 types, shading, snap, detection).
- Keyboard: QWERTY / AZERTY (Mac and Windows) / QWERTZ with auto-detection, shortcuts by character or physical position, left/right Shift, typing keyboard to piano, host-reserved keys left to Live.
- Mono bend output: slides, porta and fine pitch sent as channel pitch bend on one channel, for any instrument that follows pitch bend (Simpler with one-shots, synths without MPE). Chained slides continue from the pitch reached. Recentres the channel on stop and on mode change.
- MPE output (per-note pitch bend, CC74, CC10, pressure, slides, portamento) with MPE configuration messages; MIDI thru; audition of notes.
- Standard MIDI file import/export and drag of the pattern to Live or the desktop.
- State format v2 (output mode, scale, snap, layout, markers) with v1 migration.
- Screenshot mode of the Standalone build (`CLAVION_SCREENSHOT_DIR`), screenshots in docs/screenshots, manual test plan in docs/tests.
- 69 unit tests (about 2,000 assertions), also clean under ASan/UBSan.
- M0 foundations: CMake project (JUCE 8.0.15, Catch2), VST3 / AU / Standalone targets.
- Core engine: note model with FL-compatible properties, sorted pattern, plain-MIDI render list, host-synced loop scheduler (real-time safe), RCU publication, versioned binary state.
- M0 editor: transport status, test pattern, MIDI output channel, keyboard audit log.
- GPLv3 license with attribution term, NOTICE, third-party list, contributing rules.
- CI for macOS and Windows (build, tests, pluginval) and sanitizer runs.
- FL Studio fixture scripts and research protocols.
