cmake_minimum_required(VERSION 3.22)

# Static MSVC runtime: the .vst3 runs on any Windows PC without the VC++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Y2KWorkstationSynth VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Y2KWorkstationSynth
    COMPANY_NAME                "Y2K Labs"
    PRODUCT_NAME                "Y2KWorkstationSynth"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    PLUGIN_MANUFACTURER_CODE    Y2kL
    PLUGIN_CODE                 Wk2Y
    FORMATS                     VST3
    VST3_CATEGORIES             Instrument Synth
)

target_sources(Y2KWorkstationSynth PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/LcdScreen.cpp
    Source/LcdScreen.h
    Source/Y2KLookAndFeel.h
    Source/Parameters.h
    Source/SynthParams.h
    Source/Dsp.h
    Source/Wavetables.cpp
    Source/Wavetables.h
    Source/SynthEngine.h
    Source/Arpeggiator.h
    Source/Effects.h
    Source/Presets.cpp
    Source/Presets.h
)

target_compile_definitions(Y2KWorkstationSynth PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(Y2KWorkstationSynth
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)
