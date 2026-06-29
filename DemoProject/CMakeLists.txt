cmake_minimum_required(VERSION 3.25)
project(DemoProject VERSION 1.0.0 LANGUAGES C CXX)

# Force modern C++ standard required by JUCE
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Include JUCE framework from your local subdirectory
add_subdirectory(JUCE)

# Create the Audio Plugin target
juce_add_plugin(DemoProject
    COMPANY_NAME "MyCompany"
    BUNDLE_ID "com.mycompany.demoproject"
    PLUGIN_MANUFACTURER_CODE "MyCo"
    PLUGIN_CODE "DmPr"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "DemoProject"
)

juce_generate_juce_header(DemoProject)

# Add your C++ source files
target_sources(DemoProject PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(DemoProject PRIVATE
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# Link the standard JUCE modules you intend to use
target_link_libraries(DemoProject PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
)

target_link_libraries(DemoProject PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
