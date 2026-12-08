# SPDX-License-Identifier: GPL-3.0-or-later
# Pure C++ core: no JUCE, no platform code. Everything here is unit-tested.

add_library(clavion_core STATIC
    src/Pattern.cpp
    src/RenderList.cpp
    src/StateCodec.cpp
    src/History.cpp
    src/Snap.cpp
    src/Scale.cpp
    src/EditOps.cpp
    src/Template.cpp
    src/Tools.cpp
    src/Keys.cpp
    src/Keymap.cpp
    src/MidiFile.cpp
)

target_include_directories(clavion_core PUBLIC include)
target_compile_features(clavion_core PUBLIC cxx_std_20)
target_link_libraries(clavion_core PRIVATE clavion_warnings)
set_target_properties(clavion_core PROPERTIES POSITION_INDEPENDENT_CODE ON)
