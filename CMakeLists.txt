cmake_minimum_required(VERSION 3.25)

project(GhostInBirk VERSION 0.0.1)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Add JUCE
add_subdirectory(JUCE)

# Create the plugin
juce_add_plugin(GhostInBirk
    COMPANY_NAME "Pamplejuce Company"
    PLUGIN_MANUFACTURER_CODE Pamp
    PLUGIN_CODE P001
    FORMATS Standalone VST3
    PRODUCT_NAME "Ghost In The Cell"
    BUNDLE_ID "com.pamplejuce.pamplejuce"
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/packaging/icon.png"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
)

# Add source files
file(GLOB_RECURSE SourceFiles CONFIGURE_DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp" 
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.h"
)

target_sources(GhostInBirk PRIVATE ${SourceFiles})

# Compile definitions
target_compile_definitions(GhostInBirk
    PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# Link JUCE modules
# Create BinaryData target for assets
file(GLOB_RECURSE AssetFiles CONFIGURE_DEPENDS 
    "${CMAKE_CURRENT_SOURCE_DIR}/assets/*"
)

juce_add_binary_data(Assets SOURCES ${AssetFiles})

target_link_libraries(GhostInBirk
    PRIVATE
    Assets
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_gui_basics
    juce::juce_gui_extra
    PUBLIC
    juce::juce_recommended_config_flags
    # juce::juce_recommended_lto_flags  # DISABLED - too slow for development
    juce::juce_recommended_warning_flags
)

# Copy presets to build directory
add_custom_command(TARGET GhostInBirk POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:GhostInBirk>/Presets"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/Presets"
        "$<TARGET_FILE_DIR:GhostInBirk>/Presets"
    COMMENT "Copying presets to build directory"
)
