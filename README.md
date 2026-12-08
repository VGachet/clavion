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

Put Clavion on a MIDI track. On the track with your instrument, set "MIDI From" to the Clavion track (output "Clavion") and Monitor to "In". Details: [docs/user/live-routing.md](docs/user/live-routing.md).

Output modes:
- **Plain MIDI** on one channel. Slides are silent.
- **Mono bend**: slides and porta become channel pitch bend. Works with any instrument that follows pitch bend, such as Simpler with a one-shot or a synth without MPE. Set the same pitch bend range in Clavion and in the instrument. One gliding line at a time.
- **MPE**: per-note pan, fine pitch, Mod X/Y and slides, for MPE synths such as Wavetable.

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
