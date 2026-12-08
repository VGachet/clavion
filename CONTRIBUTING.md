# Contributing

Thanks for your interest. A few rules keep the project healthy and legal.

## Clean-room rule (important)

Clavion reproduces the **behaviour** of the FL Studio piano roll, never its code or assets.

- Allowed sources: the public FL Studio manual, the documented piano roll scripting API, and observing FL Studio as a black box (input, action, output).
- **Not allowed:** decompiled or disassembled FL Studio code, copied artwork/icons, FL presets, groove templates or `.fsc` files shipped with FL Studio, or text copied from the manual.
- Record every observation in `docs/research/` (date, FL version, procedure, result).

## Code

- C++20. `core/` must stay free of JUCE and platform code, and every change there needs tests.
- Nothing on the audio thread may allocate, lock, throw or wait.
- New source files start with `// SPDX-License-Identifier: GPL-3.0-or-later`.
- Link each feature to its ID in `SPEC_PARITE.md` and update its status.
- Before a pull request: `cmake --build build/dev && ctest --test-dir build/dev`.

## License of contributions

By contributing you agree that your contribution is licensed under GPL-3.0-or-later with the additional attribution term in `NOTICE`.
