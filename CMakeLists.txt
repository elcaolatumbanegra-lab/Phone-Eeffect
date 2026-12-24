cmake_minimum_required(VERSION 3.22)
project(CPhoneEffect VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estático: el usuario final no necesita instalar Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                     GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(CPhoneEffect
    PRODUCT_NAME "C Phone Effect"
    COMPANY_NAME "C Audio"
    PLUGIN_MANUFACTURER_CODE Caud
    PLUGIN_CODE Cphn
    FORMATS VST3
    VST3_CATEGORIES Fx Filter
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(CPhoneEffect PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(CPhoneEffect PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
if(MSVC)
    target_compile_options(CPhoneEffect PUBLIC /utf-8)
endif()
target_link_libraries(CPhoneEffect
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

enable_testing()
add_executable(dsp_tests Tests/dsp_tests.cpp)
if(MSVC)
    target_compile_options(dsp_tests PRIVATE /utf-8)
endif()
add_test(NAME dsp COMMAND dsp_tests)
