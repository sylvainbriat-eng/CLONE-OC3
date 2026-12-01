cmake_minimum_required(VERSION 3.22)

set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Version minimale de macOS")
# Binaire universel : marche sur Mac Apple Silicon ET Intel (les 2 ordis).
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Architectures Mac")
# Augmenter VERSION à chaque nouvelle version publiée sur pCloud (mise à jour automatique).
project(BriatOctaver VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE est téléchargé automatiquement à la première compilation.
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.16-security
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(BriatOctaver
    COMPANY_NAME               "Studio Briat"
    BUNDLE_ID                  "com.sylvainbriat.briatoctaver"
    PLUGIN_MANUFACTURER_CODE   Sylv
    # Codes inchangés depuis CLONE OC3 : Live recharge les anciens projets avec BriatOctaver.
    PLUGIN_CODE                Oc3p
    FORMATS                    VST3 AU
    PRODUCT_NAME               "BriatOctaver"
    IS_SYNTH                   FALSE
    NEEDS_MIDI_INPUT           FALSE
    NEEDS_MIDI_OUTPUT          FALSE
    IS_MIDI_EFFECT             FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD    TRUE
    VST3_CATEGORIES            Fx Pitch Shift
    AU_MAIN_TYPE               kAudioUnitType_Effect)

target_sources(BriatOctaver PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/Updater.cpp)

target_include_directories(BriatOctaver PRIVATE Source)

target_compile_definitions(BriatOctaver PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(BriatOctaver
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_cryptography
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Banc d'essai du moteur (sans JUCE) : cmake --build build --target dsp_test
add_executable(dsp_test tests/dsp_test.cpp)
target_include_directories(dsp_test PRIVATE Source)
