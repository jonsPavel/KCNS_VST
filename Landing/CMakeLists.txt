cmake_minimum_required(VERSION 3.22)
project(Landing VERSION 0.2.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../DspLab/Lab2/deps/juce/JUCE-8.0.6" CACHE PATH "JUCE 8.0.6")
add_subdirectory("${JUCE_PATH}" juce)
juce_add_plugin(Landing COMPANY_NAME "KillingCNS" PLUGIN_MANUFACTURER_CODE KiCN PLUGIN_CODE LdNg
 FORMATS VST3 PRODUCT_NAME "Landing" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
 IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE VST3_CATEGORIES Instrument Synth
 COPY_PLUGIN_AFTER_BUILD FALSE VST3_AUTO_MANIFEST FALSE)
target_sources(Landing PRIVATE Source/Plugin.cpp)
target_compile_definitions(Landing PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Landing PRIVATE juce::juce_audio_processors)
if(MSVC)
  target_compile_options(Landing PRIVATE /utf-8 /bigobj /fp:precise)
endif()




