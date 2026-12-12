cmake_minimum_required(VERSION 3.20)

project(KeyStudio VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Optional ASIO SDK support (user-supplied Steinberg ASIO SDK path)
set(KEYSTUDIO_ASIO_SDK_DIR "" CACHE PATH "Optional path to Steinberg ASIO SDK")
set(KEYSTUDIO_USE_ASIO OFF)
if(KEYSTUDIO_ASIO_SDK_DIR AND EXISTS "${KEYSTUDIO_ASIO_SDK_DIR}/common/asio.h")
    set(KEYSTUDIO_USE_ASIO ON)
    message(STATUS "KeyStudio: ASIO SDK enabled at ${KEYSTUDIO_ASIO_SDK_DIR}")
else()
    message(STATUS "KeyStudio: Building with Windows WASAPI & DirectSound (ASIO SDK not configured)")
endif()

# JUCE 7.0.12
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/JUCE/CMakeLists.txt")
    message(FATAL_ERROR "JUCE not found in ThirdParty/JUCE. Run scripts/setup.ps1 first.")
endif()
add_subdirectory(ThirdParty/JUCE)

# LAME 3.100 (shared library for LGPL compliance)
include(cmake/BuildLame.cmake)

# Core library (shared between KeyStudio GUI app and KeyStudioTests)
add_library(KeyStudioCore STATIC
    Source/Utilities/Logger.cpp
    Source/Utilities/Logger.h
    Source/Utilities/SettingsManager.cpp
    Source/Utilities/SettingsManager.h
    Source/Devices/DeviceStatus.cpp
    Source/Devices/DeviceStatus.h
    Source/Devices/DeviceManager.cpp
    Source/Devices/DeviceManager.h
    Source/MIDI/MidiDeviceManager.cpp
    Source/MIDI/MidiDeviceManager.h
    Source/Audio/AudioMonitor.cpp
    Source/Audio/AudioMonitor.h
    Source/Audio/AudioWriter.cpp
    Source/Audio/AudioWriter.h
    Source/Audio/AudioRecorder.cpp
    Source/Audio/AudioRecorder.h
    Source/Audio/AudioEngine.cpp
    Source/Audio/AudioEngine.h
    Source/Export/WavExporter.cpp
    Source/Export/WavExporter.h
    Source/Export/Mp3Exporter.cpp
    Source/Export/Mp3Exporter.h
    Source/Export/ExportManager.cpp
    Source/Export/ExportManager.h
)

target_include_directories(KeyStudioCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Source"
)

if(KEYSTUDIO_USE_ASIO)
    target_include_directories(KeyStudioCore PUBLIC "${KEYSTUDIO_ASIO_SDK_DIR}/common")
endif()

target_compile_definitions(KeyStudioCore
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_WASAPI=1
        JUCE_DIRECTSOUND=1
        JUCE_ASIO=$<BOOL:${KEYSTUDIO_USE_ASIO}>
        JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:KeyStudio,JUCE_PRODUCT_NAME>"
        JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:KeyStudio,JUCE_VERSION>"
        NOMINMAX
        WIN32_LEAN_AND_MEAN
)

target_link_libraries(KeyStudioCore
    PUBLIC
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        mp3lame
)

if(MSVC)
    target_compile_options(KeyStudioCore PUBLIC /utf-8 PRIVATE /W4 /MP)
endif()

# Main Windows Desktop Application
juce_add_gui_app(KeyStudio
    PRODUCT_NAME "KeyStudio"
    COMPANY_NAME "KeyStudio Audio"
    BUNDLE_ID "com.keystudio.recorder"
    VERSION 1.0.0
    ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/keystudio_icon.png"
    ICON_SMALL "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Icons/keystudio_icon.png"
)

juce_add_binary_data(KeyStudioAssets
    SOURCES
        Resources/Icons/keystudio_logo.jpg
        Resources/Icons/keystudio_icon.png
)

target_sources(KeyStudio
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.cpp
        Source/MainComponent.h
        Source/UI/KeyStudioLookAndFeel.cpp
        Source/UI/KeyStudioLookAndFeel.h
        Source/UI/HeaderComponent.cpp
        Source/UI/HeaderComponent.h
        Source/UI/DevicePanel.cpp
        Source/UI/DevicePanel.h
        Source/UI/WaveformComponent.cpp
        Source/UI/WaveformComponent.h
        Source/UI/RecordingControls.cpp
        Source/UI/RecordingControls.h
        Source/UI/ExportDialog.cpp
        Source/UI/ExportDialog.h
        Source/UI/SettingsDialog.cpp
        Source/UI/SettingsDialog.h
)

target_link_libraries(KeyStudio
    PRIVATE
        KeyStudioCore
        KeyStudioAssets
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Copy mp3lame.dll next to KeyStudio.exe
add_custom_command(TARGET KeyStudio POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:mp3lame>
        $<TARGET_FILE_DIR:KeyStudio>
)

# Automated Test Suite
enable_testing()

add_executable(KeyStudioTests
    Tests/TestMain.cpp
    Tests/DeviceTests.cpp
    Tests/AudioEngineTests.cpp
    Tests/RecordingTests.cpp
    Tests/ExportTests.cpp
)

target_link_libraries(KeyStudioTests
    PRIVATE
        KeyStudioCore
)

add_custom_command(TARGET KeyStudioTests POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_FILE:mp3lame>
        $<TARGET_FILE_DIR:KeyStudioTests>
)

add_test(NAME KeyStudioUnitAndIntegrationTests COMMAND KeyStudioTests)
