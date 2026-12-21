cmake_minimum_required(VERSION 3.22)
project(UltimateVocalEngine VERSION 0.2.0)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(UVE_DSP_SOURCES
    Source/DSP/Compressor.cpp
    Source/DSP/DeEsser.cpp
    Source/DSP/NoiseGate.cpp
    Source/DSP/Saturation.cpp
    Source/DSP/TempoDelay.cpp
    Source/DSP/StereoReverb.cpp
    Source/DSP/MicrophoneModel.cpp
    Source/DSP/PlosiveReducer.cpp
)

juce_add_plugin(UltimateVocalEngine
    COMPANY_NAME             "SeuEstudio"
    PLUGIN_MANUFACTURER_CODE Seun
    PLUGIN_CODE              UVE1
    FORMATS                  VST3 Standalone
    PRODUCT_NAME             "Ultimate Vocal Engine"
    IS_SYNTH                 FALSE
    NEEDS_MIDI_INPUT         FALSE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    PLUGIN_NAME              "Ultimate Vocal Engine"
    VST3_CATEGORIES          "Fx" "Dynamics" "EQ"
    COPY_PLUGIN_AFTER_BUILD  FALSE
)

file(WRITE "${CMAKE_BINARY_DIR}/uve_moduleinfo.json" [=[
{
  "Name": "Ultimate Vocal Engine",
  "Version": "0.2.0",
  "Factory Info": {
    "Vendor": "SeuEstudio",
    "URL": "",
    "E-Mail": "",
    "Flags": {
      "Unicode": true,
      "Classes Discardable": false,
      "Component Non Discardable": false
    }
  },
  "Classes": [
    {
      "CID": "ABCDEF019182FAEB5365756E55564531",
      "Category": "Audio Module Class",
      "Name": "Ultimate Vocal Engine",
      "Vendor": "SeuEstudio",
      "Version": "0.2.0",
      "SDKVersion": "VST 3.7.12",
      "Sub Categories": ["Fx", "Dynamics", "EQ"],
      "Class Flags": 0,
      "Cardinality": 2147483647,
      "Snapshots": []
    },
    {
      "CID": "ABCDEF011234ABCD5365756E55564531",
      "Category": "Component Controller Class",
      "Name": "Ultimate Vocal Engine",
      "Vendor": "SeuEstudio",
      "Version": "0.2.0",
      "SDKVersion": "VST 3.7.12",
      "Sub Categories": ["Fx", "Dynamics", "EQ"],
      "Class Flags": 0,
      "Cardinality": 2147483647,
      "Snapshots": []
    },
    {
      "CID": "ABCDEF01C0DEF00D5365756E55564531",
      "Category": "Plugin Compatibility Class",
      "Name": "Ultimate Vocal Engine",
      "Vendor": "SeuEstudio",
      "Version": "0.2.0",
      "SDKVersion": "VST 3.7.12",
      "Class Flags": 0,
      "Cardinality": 2147483647,
      "Snapshots": []
    }
  ]
}
]=])

add_custom_command(TARGET UltimateVocalEngine_VST3 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
        "${CMAKE_BINARY_DIR}/uve_moduleinfo.json"
        "$<TARGET_FILE_DIR:UltimateVocalEngine_VST3>/../Resources/moduleinfo.json"
    VERBATIM)

target_sources(UltimateVocalEngine PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Parameters/ParameterLayout.cpp
    Source/Presets/PresetLibrary.cpp
    Source/UI/ModulePanel.cpp
    Source/DSP/ParametricEQ.cpp
    ${UVE_DSP_SOURCES}
)

target_compile_definitions(UltimateVocalEngine PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(UltimateVocalEngine PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_audio_processors
    juce::juce_gui_extra
)

target_compile_features(UltimateVocalEngine PRIVATE cxx_std_17)

option(UVE_BUILD_TESTS "Build DSP unit tests" ON)
if(UVE_BUILD_TESTS)
    juce_add_console_app(UVETests PRODUCT_NAME "UVE DSP Tests")
    target_sources(UVETests PRIVATE tests/DSPTests.cpp ${UVE_DSP_SOURCES})
    target_include_directories(UVETests PRIVATE Source)
    target_link_libraries(UVETests PRIVATE
        juce::juce_core
        juce::juce_audio_basics
        juce::juce_dsp
    )
    target_compile_features(UVETests PRIVATE cxx_std_17)
    target_compile_definitions(UVETests PRIVATE JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
endif()
