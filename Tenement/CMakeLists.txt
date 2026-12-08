cmake_minimum_required(VERSION 3.22)
project(Tenement VERSION 0.6.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(JUCE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/../DspLab/Lab2/deps/juce/JUCE-8.0.6" CACHE PATH "JUCE root")
add_subdirectory("${JUCE_PATH}" juce)
add_compile_options(/utf-8 /bigobj)
add_compile_definitions(JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_MODAL_LOOPS_PERMITTED=1)
juce_add_plugin(Tenement COMPANY_NAME "KillingCNS" PLUGIN_MANUFACTURER_CODE KiCN PLUGIN_CODE TnMt FORMATS VST3 PRODUCT_NAME "Tenement" VST3_CATEGORIES Fx Dynamics COPY_PLUGIN_AFTER_BUILD FALSE VST3_AUTO_MANIFEST FALSE)
target_sources(Tenement PRIVATE Source/Plugin.cpp)
target_link_libraries(Tenement PRIVATE juce::juce_audio_processors)



