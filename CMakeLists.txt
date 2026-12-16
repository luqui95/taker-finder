cmake_minimum_required(VERSION 3.22)

project(TakerFinder VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

# JUCE 8.0.12 - compatible con licencia gratuita JUCE Starter
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.12
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(TakerFinder
    COMPANY_NAME "TakerAudio"
    PLUGIN_MANUFACTURER_CODE TkFn
    PLUGIN_CODE TkF1
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS VST3 Standalone
    PRODUCT_NAME "TAKER FINDER"
    BUNDLE_ID "com.takeraudio.takerfinder"
    VST3_CATEGORIES "Instrument"
)

target_sources(TakerFinder
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/Core/SampleItem.h
        Source/Core/SearchFilter.h
        Source/Core/SampleSource.h
        Source/Core/SampleMetadataHelper.h
        Source/Core/SourceCredentials.cpp
        Source/Core/SourceCredentials.h
        Source/Core/LocalCacheSource.cpp
        Source/Core/LocalCacheSource.h
        Source/Core/OpenverseSource.cpp
        Source/Core/OpenverseSource.h
        Source/Core/WikimediaCommonsSource.cpp
        Source/Core/WikimediaCommonsSource.h
        Source/Core/InternetArchiveSource.cpp
        Source/Core/InternetArchiveSource.h
        Source/Core/FreesoundSource.cpp
        Source/Core/FreesoundSource.h
        Source/Core/LoopermanSource.cpp
        Source/Core/LoopermanSource.h
        Source/Net/HttpClient.cpp
        Source/Net/HttpClient.h
        Source/Audio/AudioAnalyzer.h
        Source/Audio/PreviewPlayer.cpp
        Source/Audio/PreviewPlayer.h
        Source/UI/TakerLookAndFeel.cpp
        Source/UI/TakerLookAndFeel.h
        Source/UI/CredentialsDialogComponent.cpp
        Source/UI/CredentialsDialogComponent.h
        Source/UI/FilterBarComponent.cpp
        Source/UI/FilterBarComponent.h
        Source/UI/SampleRowComponent.cpp
        Source/UI/SampleRowComponent.h
        Source/UI/TransportFooterComponent.cpp
        Source/UI/TransportFooterComponent.h
)

target_include_directories(TakerFinder
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(TakerFinder
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(TakerFinder
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_gui_extra
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
