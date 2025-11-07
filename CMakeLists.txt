cmake_minimum_required(VERSION 3.15)
project(MoogVST VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)

# Find GTK3 and WebKit2 for JUCE
find_package(PkgConfig REQUIRED)
pkg_check_modules(GTK3 REQUIRED gtk+-3.0)
pkg_check_modules(WEBKIT2 REQUIRED webkit2gtk-4.1)

# Add JUCE
add_subdirectory(JUCE)

# Create the plugin target
juce_add_plugin(MoogVST
    COMPANY_NAME "YourCompany"
    PLUGIN_MANUFACTURER_CODE Manu
    PLUGIN_CODE Moog
    FORMATS VST3 Standalone
    PRODUCT_NAME "Moog Synth"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    VST3_CATEGORIES Instrument Synth
    VST3_AUTO_MANIFEST FALSE
)

# Source files
target_sources(MoogVST
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/SynthVoice.cpp
        Source/SynthSound.cpp
        Source/CustomLookAndFeel.h
        Source/MoogLadderFilter.h
)

# Link libraries
target_link_libraries(MoogVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_gui_basics
        juce::juce_dsp
        ${GTK3_LIBRARIES}
        ${WEBKIT2_LIBRARIES}
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Add GTK and WebKit include directories
target_include_directories(MoogVST PRIVATE ${GTK3_INCLUDE_DIRS} ${WEBKIT2_INCLUDE_DIRS})
target_compile_options(MoogVST PRIVATE ${GTK3_CFLAGS_OTHER} ${WEBKIT2_CFLAGS_OTHER})

# Suppress VST3 parameter ID warning (we're not building VST2)
target_compile_definitions(MoogVST PUBLIC 
    JucePlugin_Build_VST=0
    JUCE_IGNORE_VST3_MISMATCHED_PARAMETER_ID_WARNING=1
)
