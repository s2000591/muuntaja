cmake_minimum_required(VERSION 3.22)
project(Muuntaja VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
if(MSVC)
    add_compile_options(/utf-8 /bigobj)
endif()
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(Muuntaja COMPANY_NAME "s2000591" BUNDLE_ID fi.s2000591.muuntaja
    PLUGIN_MANUFACTURER_CODE S2k5 PLUGIN_CODE Mntj
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE FORMATS Standalone VST3 PRODUCT_NAME "Muuntaja")
target_sources(Muuntaja PRIVATE Source/Plugin.cpp)
target_compile_definitions(Muuntaja PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Muuntaja PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
enable_testing()
add_executable(RenderTest tests/Render.cpp)
target_include_directories(RenderTest PRIVATE $<TARGET_PROPERTY:Muuntaja,INCLUDE_DIRECTORIES>)
target_compile_definitions(RenderTest PRIVATE $<TARGET_PROPERTY:Muuntaja,COMPILE_DEFINITIONS>)
target_link_libraries(RenderTest PRIVATE Muuntaja)
add_test(NAME render COMMAND RenderTest)
