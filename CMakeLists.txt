cmake_minimum_required(VERSION 3.22)
project(DrumSampler VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.14
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(DrumSampler
    PLUGIN_MANUFACTURER_CODE Xdrm
    PLUGIN_CODE Drm1
    FORMATS Standalone VST3
    PRODUCT_NAME "DrumSampler"
    COMPANY_NAME "YourCompany"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    # Install to the per-user VST3 folder so the post-build copy needs no admin
    # rights (the default machine-wide C:\Program Files\Common Files\VST3 does).
    VST3_COPY_DIR "$ENV{LOCALAPPDATA}/Programs/Common/VST3"
)

juce_generate_juce_header(DrumSampler)

target_sources(DrumSampler PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(DrumSampler PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(DrumSampler
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)