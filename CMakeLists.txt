cmake_minimum_required(VERSION 3.22)
project(EvasionConvoVerb VERSION 0.5.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_executable(evasion_tests tests/test.cpp)
target_include_directories(evasion_tests PRIVATE src)
if(MSVC)
 target_compile_options(evasion_tests PRIVATE /UNDEBUG)
else()
 target_compile_options(evasion_tests PRIVATE -UNDEBUG)
endif()
enable_testing()
add_test(NAME evasion_core COMMAND evasion_tests)
option(EVASION_BUILD_PLUGIN "Build native JUCE plugin" ON)
if(EVASION_BUILD_PLUGIN)
 include(FetchContent)
 FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
 FetchContent_MakeAvailable(JUCE)
 set(formats VST3)
 if(APPLE)
  list(APPEND formats AU)
 endif()
 juce_add_plugin(EvasionConvoVerb
  COMPANY_NAME "Liberty Music Software"
  BUNDLE_ID com.libertymusicsoftware.evasionconvoverb
  PLUGIN_MANUFACTURER_CODE Lbms
  PLUGIN_CODE EvCv
  FORMATS ${formats}
  PRODUCT_NAME "Evasion ConvoVerb"
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)
 target_sources(EvasionConvoVerb PRIVATE plugin/Processor.cpp plugin/Editor.cpp)
 target_include_directories(EvasionConvoVerb PRIVATE src plugin)
 target_compile_definitions(EvasionConvoVerb PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
 target_link_libraries(EvasionConvoVerb PRIVATE juce::juce_audio_utils juce::juce_dsp PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
endif()
