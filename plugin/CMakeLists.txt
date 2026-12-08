# SPDX-License-Identifier: GPL-3.0-or-later

set(CLAVION_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND CLAVION_FORMATS AU)
endif()

juce_add_plugin(Clavion
    PRODUCT_NAME                "Clavion"
    COMPANY_NAME                "Temper Lab"
    COMPANY_WEBSITE             "${CLAVION_REPO_URL}"
    BUNDLE_ID                   "com.temperlab.clavion"
    PLUGIN_MANUFACTURER_CODE    Tmpl
    PLUGIN_CODE                 Clv1
    FORMATS                     ${CLAVION_FORMATS}
    VERSION                     ${PROJECT_VERSION}

    # Live does not host VST MIDI effects: the plugin is an instrument on its
    # own MIDI track; other tracks receive its notes through "MIDI From".
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    VST3_CATEGORIES             Instrument Generator

    COPY_PLUGIN_AFTER_BUILD     ${CLAVION_COPY_PLUGIN}
)

# Embedded fonts (SIL Open Font License 1.1, see resources/fonts/OFL-*.txt)
juce_add_binary_data(ClavionFonts
    HEADER_NAME ClavionFonts.h
    NAMESPACE   ClavionFonts
    SOURCES
        resources/fonts/ChakraPetch-Medium.ttf
        resources/fonts/ChakraPetch-SemiBold.ttf
        resources/fonts/ChakraPetch-Bold.ttf
        resources/fonts/PirataOne-Regular.ttf
)
set_target_properties(ClavionFonts PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_sources(Clavion PRIVATE
    src/PluginProcessor.cpp
    src/PluginProcessor.h
    src/PluginEditor.cpp
    src/PluginEditor.h
    src/ui/Theme.h
    src/ui/Theme.cpp
    src/ui/View.h
    src/ui/Toolbar.cpp
    src/ui/Keyboard.cpp
    src/ui/Ruler.cpp
    src/ui/NoteGrid.cpp
    src/ui/EventLane.cpp
    src/ui/Panels.cpp
    src/ui/Screenshots.cpp
    src/platform/NativeKeys.h
    src/platform/NativeKeys_win.cpp
    src/platform/NativeKeys_other.cpp
)

if(APPLE)
    target_sources(Clavion PRIVATE src/platform/NativeKeys_mac.mm)
    target_link_libraries(Clavion PRIVATE "-framework Carbon" "-framework AppKit")
endif()

target_compile_definitions(Clavion PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    CLAVION_AUTHOR="${CLAVION_AUTHOR}"
    CLAVION_REPO_URL="${CLAVION_REPO_URL}"
    CLAVION_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(Clavion
    PRIVATE
        clavion_core
        ClavionFonts
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
