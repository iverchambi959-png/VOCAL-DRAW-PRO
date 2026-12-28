cmake_minimum_required(VERSION 3.22)
project(VocalDrawPro VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# Use -DJUCE_PATH=<folder> for a local JUCE copy; otherwise it is downloaded.
if(JUCE_PATH)
  add_subdirectory(${JUCE_PATH} JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(VocalDrawPro
  PRODUCT_NAME "VOCAL DRAW PRO"
  COMPANY_NAME "PRO BY IVER CHAMBI"
  PLUGIN_MANUFACTURER_CODE Ivch
  PLUGIN_CODE Vdpr
  FORMATS VST3 Standalone
  VST3_CATEGORIES Fx
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

set(VDP_SOURCES
  Source/Params.cpp
  Source/DSP/DelayProcessor.cpp Source/DSP/ReverseProcessor.cpp Source/DSP/StutterProcessor.cpp
  Source/DSP/TapeStopProcessor.cpp Source/DSP/PitchFormantProcessor.cpp Source/DSP/DoublerProcessor.cpp
  Source/DSP/PhoneFilterProcessor.cpp Source/DSP/GlobalFXProcessor.cpp Source/DSP/EffectProcessor.cpp
  Source/Engine/AudioCaptureEngine.cpp Source/Engine/SelectionEngine.cpp Source/Engine/AudioBufferManager.cpp
  Source/Engine/UndoRedoManager.cpp Source/Engine/PresetManager.cpp
  Source/UI/LookAndFeel.cpp Source/UI/WaveformEditor.cpp
  Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_sources(VocalDrawPro PRIVATE ${VDP_SOURCES})
target_include_directories(VocalDrawPro PUBLIC Source)
target_compile_definitions(VocalDrawPro PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_MODAL_LOOPS_PERMITTED=0)
if(MSVC)
  target_compile_options(VocalDrawPro PUBLIC /utf-8)
endif()
target_link_libraries(VocalDrawPro
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(VDP_TESTS "Build the test runner" ON)
if(VDP_TESTS)
  add_executable(VdpTests Tests/Tests.cpp)
  target_link_libraries(VdpTests PRIVATE VocalDrawPro)
  target_include_directories(VdpTests PRIVATE Source
    $<TARGET_PROPERTY:VocalDrawPro,INCLUDE_DIRECTORIES>)
  target_compile_definitions(VdpTests PRIVATE $<TARGET_PROPERTY:VocalDrawPro,COMPILE_DEFINITIONS>)
  enable_testing()
  add_test(NAME vdp COMMAND VdpTests)
endif()
