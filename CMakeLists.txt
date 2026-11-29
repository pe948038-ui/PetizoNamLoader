cmake_minimum_required(VERSION 3.22)
project(PetizoNamLoader VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# 1. Descargar JUCE automáticamente en la nube
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(JUCE)

# 2. Descargar el motor DSP oficial de Neural Amp Modeler
FetchContent_Declare(
    NAMCore
    GIT_REPOSITORY https://github.com/sdatkinson/NeuralAmpModelerCore.git
    GIT_TAG main
)
FetchContent_MakeAvailable(NAMCore)

# 3. Configurar el Plugin VST3 y Standalone
juce_add_plugin(PetizoNamLoader
    COMPANY_NAME "Petizo Orejudo"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Ptzo
    PLUGIN_CODE Pnam
    FORMATS VST3 Standalone
    PRODUCT_NAME "Petizo NAM Loader"
)

target_sources(PetizoNamLoader PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_definitions(PetizoNamLoader PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PetizoNamLoader PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    NeuralAmpModelerCore
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
