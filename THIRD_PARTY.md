# Third-party software

| Component | Use | License | How it is obtained |
|---|---|---|---|
| [JUCE](https://juce.com) 8.0.15 | plugin framework (VST3, AU, Standalone) | **AGPLv3** (used under this option) or commercial JUCE license | CMake FetchContent, pinned tag |
| VST3 SDK (bundled in JUCE) | VST3 format | GPLv3 option / Steinberg license (see JUCE `modules/juce_audio_processors/format_types/VST3_SDK/LICENSE.txt`) | inside JUCE |
| [Catch2](https://github.com/catchorg/Catch2) v3.16.1 | unit tests only (not shipped) | BSL-1.0 | CMake FetchContent, pinned tag |
| [Chakra Petch](https://github.com/m4rc1e/Chakra-Petch) (Medium, SemiBold, Bold) | interface text, embedded in the plugin | SIL OFL 1.1 ([text](plugin/resources/fonts/OFL-ChakraPetch.txt)) | TTF files from google/fonts, unmodified |
| [Pirata One](https://fonts.google.com/specimen/Pirata+One) | titles only (logo, dialog titles, lane tab), embedded in the plugin | SIL OFL 1.1, Reserved Font Name "Pirata" ([text](plugin/resources/fonts/OFL-PirataOne.txt)) | TTF file from google/fonts, unmodified |

## License compatibility

- Clavion's own code is **GPL-3.0-or-later**.
- JUCE is used under **AGPLv3**. GPLv3 section 13 explicitly allows combining GPLv3 code with AGPLv3 code; the JUCE part keeps its AGPLv3 terms in the combined binary.
- Anyone who forks Clavion must respect the JUCE license too (AGPLv3, or their own JUCE license).
- No VST logo is used (Steinberg's logo requires a separate agreement).

## Ideas and data credited

- [xxnoodl/advanced_pianoroll](https://github.com/xxnoodl/advanced_pianoroll) (MIT): ideas only so far (typing-keyboard reference counting, scheduler test approach). If code or data tables are ever copied, add its MIT copyright notice here.

## FL Studio

FL Studio is used only as a **black-box reference** on the developer's machine: its manual, its documented scripting API, and observation of its behaviour. No FL Studio binary, code, artwork, preset, groove template or score file is included in this repository or in any release.
