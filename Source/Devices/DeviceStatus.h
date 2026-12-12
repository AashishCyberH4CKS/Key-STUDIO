#pragma once

#include <juce_core/juce_core.h>
#include <vector>

namespace KeyStudio
{

enum class ConnectionReadiness
{
    Disconnected,
    MidiOnly,
    AudioOnly,
    ReadyToRecord,
    Error
};

struct MidiDeviceState
{
    bool connected { false };
    bool available { false };
    juce::String deviceName { "None" };
    juce::String identifier;
    bool isYamahaDevice { false };
    juce::int64 lastActivityMs { 0 };
};

struct AudioDeviceState
{
    bool connected { false };
    bool available { false };
    juce::String deviceName { "None" };
    juce::String driverType { "Windows Audio" };
    int inputChannels { 0 };
    double sampleRate { 0.0 };
    int bitDepth { 0 };
    juce::String formatDescription { "N/A" };
    bool isYamahaOrKeyboardDevice { false };
    bool isNonKeyboardWarning { false };
};

struct SystemDeviceStatus
{
    MidiDeviceState midi;
    AudioDeviceState audio;
    ConnectionReadiness readiness { ConnectionReadiness::Disconnected };
    juce::String statusText { "DISCONNECTED" };
    juce::String detailMessage;
};

namespace DeviceClassification
{
    bool isBuiltInOrNonKeyboardAudio(const juce::String& deviceName);
    bool isYamahaOrKeyboardDevice(const juce::String& deviceName);
    ConnectionReadiness evaluateReadiness(bool midiConnected,
                                            bool audioConnected,
                                            bool requireMidiVerification);
    juce::String readinessToString(ConnectionReadiness readiness);
}

} // namespace KeyStudio
