cmake_minimum_required(VERSION 3.22)
project(AiLab VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
add_subdirectory(../../Lab2/deps/juce/JUCE-8.0.6 juce)
juce_add_plugin(AiLab COMPANY_NAME AiVST PLUGIN_MANUFACTURER_CODE AiVs PLUGIN_CODE DlbX
 FORMATS VST3 PRODUCT_NAME AiLab COPY_PLUGIN_AFTER_BUILD FALSE VST3_AUTO_MANIFEST FALSE)
target_sources(AiLab PRIVATE Plugin.cpp kernels.cpp)
target_compile_definitions(AiLab PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
set_source_files_properties(kernels.cpp PROPERTIES COMPILE_OPTIONS "/arch:AVX2;/fp:precise")
target_link_libraries(AiLab PRIVATE juce::juce_audio_processors "${CMAKE_CURRENT_SOURCE_DIR}/rustkernels.lib" userenv ws2_32 ntdll bcrypt synchronization)

