# Clavion

A free, open-source piano roll plugin for **Ableton Live** that reproduces the workflow of the FL Studio piano roll: same tools, clicks, modifiers and shortcuts (QWERTY and AZERTY keyboards), per-note velocity, pan, release, Mod X/Y and fine pitch, plus Quantize, Chop, Arpeggiate, Strum and Flip.

> **Status: M0 (foundations).** The plugin loads in Live, follows the transport and sends a test pattern as MIDI. The piano roll editor itself starts in M2. See [PLAN.md](PLAN.md) and [SPEC_PARITE.md](SPEC_PARITE.md).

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

## Using it in Live (M0 test)

See [docs/user/live-routing.md](docs/user/live-routing.md).

## Repository layout

```
core/       pure C++20 engine, no JUCE: model, rendering, scheduler, state (unit-tested)
plugin/     JUCE AudioProcessor and editor
platform/   native keyboard code (macOS / Windows), from M2
tests/      Catch2 tests
tools/      FL Studio scripts used to capture reference fixtures
docs/       ADRs, research notes, user docs
```

## License

GPL-3.0-or-later, with an **attribution requirement** (GPLv3 section 7b): forks and derivative works must keep the credit
"Based on Clavion by Temper Lab - https://github.com/VGachet/clavion" in their About box and README. See [NOTICE](NOTICE) and [LICENSE](LICENSE).

Third-party components: [THIRD_PARTY.md](THIRD_PARTY.md).
