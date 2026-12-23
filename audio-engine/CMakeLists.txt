cmake_minimum_required(VERSION 3.22)
project(SONIVEXAudioEngine VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(SONIVEX_Studio
    COMPANY_NAME "SONIVEX"
    PLUGIN_MANUFACTURER_CODE Soni
    PLUGIN_CODE SvSt
    PRODUCT_NAME "SONIVEX Virtual Studio"
    BUNDLE_ID com.sonivex.virtualstudio
    FORMATS VST3
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(SONIVEX_Studio)

target_sources(SONIVEX_Studio PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/modules/SonivexSynthProcessor.cpp
    Source/modules/SonivexSynthProcessor.h
    Source/modules/SonivexInstrumentRackProcessor.cpp
    Source/modules/SonivexInstrumentRackProcessor.h
    Source/modules/SonivexSfzParser.cpp
    Source/modules/SonivexSfzParser.h
    Source/modules/SonivexSamplePlayer.cpp
    Source/modules/SonivexSamplePlayer.h
)

add_library(mixaura_engine STATIC Source/modules/mixaura/TuneEngine.cpp)
target_include_directories(mixaura_engine PUBLIC Source/modules/mixaura)
set_target_properties(mixaura_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
if(MSVC)
    target_compile_options(mixaura_engine PRIVATE /O2)
else()
    target_compile_options(mixaura_engine PRIVATE -O3)
endif()

target_include_directories(SONIVEX_Studio PRIVATE Source Source/modules)
target_compile_definitions(SONIVEX_Studio PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(SONIVEX_Studio
    PRIVATE juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp mixaura_engine
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags
)

option(SONIVEX_BUILD_TESTS "Build SONIVEX audio-engine tests" ON)
if(SONIVEX_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(SONIVEX_AudioEngineTests PRODUCT_NAME "SONIVEX Audio Engine Tests")
    juce_generate_juce_header(SONIVEX_AudioEngineTests)
    target_sources(SONIVEX_AudioEngineTests PRIVATE
        Tests/AudioEngineTests.cpp
        Source/modules/SonivexSynthProcessor.cpp
        Source/modules/SonivexSynthProcessor.h
        Source/modules/SonivexInstrumentRackProcessor.cpp
        Source/modules/SonivexInstrumentRackProcessor.h
        Source/modules/SonivexSfzParser.cpp
        Source/modules/SonivexSfzParser.h
        Source/modules/SonivexSamplePlayer.cpp
        Source/modules/SonivexSamplePlayer.h
    )
    target_include_directories(SONIVEX_AudioEngineTests PRIVATE Source Source/modules)
    target_compile_definitions(SONIVEX_AudioEngineTests PRIVATE JUCE_UNIT_TESTS=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(SONIVEX_AudioEngineTests PRIVATE
        juce::juce_audio_utils juce::juce_audio_formats juce::juce_dsp mixaura_engine
        juce::juce_recommended_config_flags juce::juce_recommended_warning_flags
    )
    add_test(NAME SONIVEX_AudioEngineTests COMMAND $<TARGET_FILE:SONIVEX_AudioEngineTests>)
endif()
