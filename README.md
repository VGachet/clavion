# Clavion

A free, open-source piano roll plugin for **Ableton Live** that reproduces the workflow of the FL Studio piano roll: same tools, clicks, modifiers and shortcuts (QWERTY and AZERTY keyboards), per-note velocity, pan, release, Mod X/Y and fine pitch, plus Quantize, Chop, Arpeggiate, Strum and Flip.

> **Status: pre-alpha, feature-complete for v1, not yet tested in Live by a human.** The full editor is implemented (tools, mouse gestures, event lane, menus, Quantize / Chop / Arpeggiate / Strum / Flip with live preview, AZERTY and QWERTY shortcuts, typing piano, MPE output, MIDI import/export and drag to Live). Unit tests, pluginval (strictness 10) and auval pass. The manual test plan is [docs/tests/TESTS_MANUELS.md](docs/tests/TESTS_MANUELS.md). See [PLAN.md](PLAN.md) and [SPEC_PARITE.md](SPEC_PARITE.md).

![Clavion piano roll](docs/screenshots/01-piano-roll.png)

More screenshots (each tool dialog, event lane, typing piano on AZERTY): [docs/screenshots](docs/screenshots/README.md).

Independent project, not affiliated with Image-Line (FL Studio) or Ableton (Live).

## Formats and platforms

| | macOS (11+, Apple Silicon / Intel) | Windows 10/11 |
|---|---|---|
| VST3 | yes | yes (validated later in M8) |
| AU | yes | - |
| Standalone (dev only) | yes | yes |

## Build

Requirements: CMake 3.22+, a C++20 compiler (Xcode 15+ or Visual Studio 2022), git. Ninja recommended.

```sh
cmake -S . -B build/dev -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/dev
ctest --test-dir build/dev --output-on-failure
```

JUCE and Catch2 are downloaded at configure time (pinned versions). To use a local JUCE checkout: `-DCLAVION_JUCE_DIR=/path/to/JUCE`.

On macOS the built VST3 and AU are copied to `~/Library/Audio/Plug-Ins/` (disable with `-DCLAVION_COPY_PLUGIN=OFF`).

Core-only build (no JUCE download, fast): `-DCLAVION_BUILD_PLUGIN=OFF`.

## Using it in Live

### Why two tracks

Live does not host third-party MIDI effect plugins: a VST3 or AU can only be an instrument or an audio effect. Clavion is
therefore an **instrument** that sends MIDI out instead of sound. Dropping it on a track that already has an instrument
replaces that instrument. The notes reach your sound through a second track that listens to the Clavion track
("MIDI From"). Other piano roll plugins for Live work the same way.

### First setup (once)

1. Build Clavion (see [Build](#build)) or install the VST3 / AU in `~/Library/Audio/Plug-Ins/`.
2. Live > Settings > Plug-Ins: turn on **Use VST3 Plug-In System Folders** and **Use Audio Units v2**, then **Rescan**.
   Clavion appears in the browser under Plug-Ins > Temper Lab.

### Routing, step by step

1. **Use the VST3 version.** Live does not route MIDI out of Audio Units plug-ins, only out of VST2/VST3 ones. In the
   browser, take Clavion from **Plug-Ins > VST3**, not from Audio Units. With the AU version, the "MIDI From" second
   menu only shows "Pre FX" and "Post FX", the notes never reach the sound track, and Clavion shows a red warning at the
   top of the grid.
2. **Clavion track.** Create an empty MIDI track (Cmd+Shift+T, Ctrl+Shift+T on Windows) and drag Clavion onto it.
   Drop it on an empty track or on the empty space below the tracks, never on a track that already holds an
   instrument. This track makes no sound.
3. **Sound track.** On another MIDI track, load the instrument you want to play (Drum Rack, Simpler, Drift,
   Wavetable, a third-party synth...).
4. **Show the I/O section** if the routing menus are hidden: View > In/Out, or Cmd+Option+I (Ctrl+Alt+I on Windows).
   In Session view the menus appear under the clip slots of each track; in Arrangement view they appear to the right
   of the track names. In Session view the small **I/O** button at the bottom right of the mixer also toggles them.
5. **On the sound track** (not the Clavion track):
   - **MIDI From**, first menu: the Clavion track (for example "1-MIDI");
   - **MIDI From**, second menu, just below: **Clavion** (not "Pre FX" or "Post FX"; if "Clavion" is missing, the
     Clavion track holds the AU version: see step 1);
   - **Monitor**: **In**. With "Auto" the track only listens while it is armed.
6. Start Live's transport. Clavion plays its pattern in a loop, locked to Live's tempo and bar position, and the
   sound track plays it.

Tips:
- Select both tracks and press Cmd+G (Ctrl+G) to group them: they stay together and fold into one row.
- Several sound tracks can listen to the same Clavion track (layering).
- To give each sound its own pattern, use one Clavion track per sound track.
- Notes also go through when you click the keyboard on the left of Clavion or play the typing piano (audition), so you
  can check the routing without starting the transport.
- To record the result as a Live clip, drag the **Drag MIDI** button onto a clip slot, or arm the sound track and record
  (it records what it receives from Clavion).

### Output modes (button "Out")

| Mode | What is sent | Use it with |
|---|---|---|
| **Plain** (default, channel 1 to 16) | notes, velocity, release velocity | any instrument. Pan, Mod X/Y, fine pitch, slides and porta are **not sent** |
| **Mono bend** | notes, plus slides, porta and fine pitch as channel pitch bend | any instrument that follows pitch bend: Simpler or Sampler with a one-shot (808, bass), synths without MPE. Set the **same pitch bend range** in Clavion and in the instrument. One gliding line at a time |
| **MPE** | one channel per note: per-note pitch bend (fine pitch, slides, porta), CC74 (Mod X), channel pressure (Mod Y), CC10 (pan) | MPE instruments: Live's Wavetable, Drift, Meld, Sampler with MPE on; third-party MPE synths. Enable MPE in the instrument and use the same pitch bend range (48 by default) |

**Per-note pan:** it is only sent in **MPE** mode, as CC10 on each note's channel, and only instruments that map CC10
to pan follow it. Live's own instruments and Drum Racks do not use CC10, so the pan lane has no audible effect on them
(in a Drum Rack, pan is set per pad). In FL Studio, per-note pan works because FL's own plugins read it directly; Live
has no equivalent. The other per-note properties (velocity, release, repeats) work in every mode.

Shortcuts follow FL Studio. On AZERTY, letter shortcuts follow the printed letter and the digit-row zooms and the typing piano follow the key position. Full table: [docs/tests/TESTS_MANUELS.md, appendix A](docs/tests/TESTS_MANUELS.md#annexe-a--raccourcis-de-clavion).

## Repository layout

```
core/       pure C++20 engine, no JUCE: model, rendering, scheduler, state (unit-tested)
plugin/     JUCE AudioProcessor, editor (src/ui) and native keyboard layer (src/platform)
tests/      Catch2 tests
tools/      FL Studio scripts used to capture reference fixtures
docs/       ADRs, research notes, user docs, manual test plan, screenshots
```

## License

GPL-3.0-or-later, with an **attribution requirement** (GPLv3 section 7b): forks and derivative works must keep the credit
"Based on Clavion by Temper Lab - https://github.com/VGachet/clavion" in their About box and README. See [NOTICE](NOTICE) and [LICENSE](LICENSE).

Third-party components: [THIRD_PARTY.md](THIRD_PARTY.md).
