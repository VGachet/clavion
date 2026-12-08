# SPDX-License-Identifier: GPL-3.0-or-later
include(Catch)

add_executable(clavion_tests
    core/PatternTests.cpp
    core/RenderListTests.cpp
    core/SchedulerTests.cpp
    core/StateCodecTests.cpp
    core/RcuBoxTests.cpp
    core/EditTests.cpp
    core/ToolsTests.cpp
    core/KeysTests.cpp
    core/MidiFileTests.cpp
)

target_link_libraries(clavion_tests PRIVATE clavion_core clavion_warnings Catch2::Catch2WithMain)

catch_discover_tests(clavion_tests)
