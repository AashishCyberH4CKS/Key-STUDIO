#include "DeviceStatus.h"

namespace KeyStudio
{

namespace DeviceClassification
{

bool isBuiltInOrNonKeyboardAudio(const juce::String& deviceName)
{
    const auto lower = deviceName.toLowerCase();
    static const char* const blockedKeywords[] = {
        "microphone array",
        "internal mic",
        "built-in mic",
        "realtek",
        "stereo mix",
        "what u hear",
        "loopback",
        "webcam",
        "camera",
        "hands-free",
        "headset",
        "bluetooth",
        "comms",
        "communications",
        "virtual cable",
        "vb-audio",
        "nvidia",
        "amd"
    };

    for (const auto* kw : blockedKeywords)
    {
        if (lower.contains(kw))
            return true;
    }

    // Generic "Microphone (...)" without Yamaha/Steinberg/USB keyboard markers
    if (lower.contains("microphone") && !isYamahaOrKeyboardDevice(deviceName))
        return true;

    return false;
}

bool isYamahaOrKeyboardDevice(const juce::String& deviceName)
{
    const auto lower = deviceName.toLowerCase();
    static const char* const keyboardKeywords[] = {
        "yamaha",
        "psr",
        "digital keyboard",
        "steinberg",
        "ymh",
        "keyboard",
        "synth",
        "piano",
        "roland",
        "korg",
        "casio"
    };

    for (const auto* kw : keyboardKeywords)
    {
        if (lower.contains(kw))
            return true;
    }

    return false;
}

ConnectionReadiness evaluateReadiness(bool midiConnected,
                                        bool audioConnected,
                                        bool requireMidiVerification)
{
    if (audioConnected && (!requireMidiVerification || midiConnected))
        return ConnectionReadiness::ReadyToRecord;

    if (midiConnected && !audioConnected)
        return ConnectionReadiness::MidiOnly;

    if (!midiConnected && audioConnected)
        return ConnectionReadiness::AudioOnly;

    return ConnectionReadiness::Disconnected;
}

juce::String readinessToString(ConnectionReadiness readiness)
{
    switch (readiness)
    {
        case ConnectionReadiness::ReadyToRecord: return "READY TO RECORD";
        case ConnectionReadiness::MidiOnly:      return "MIDI ONLY - USB AUDIO MISSING";
        case ConnectionReadiness::AudioOnly:     return "AUDIO ONLY - MIDI NOT VERIFIED";
        case ConnectionReadiness::Error:         return "DEVICE ERROR";
        case ConnectionReadiness::Disconnected:
        default:                                 return "DISCONNECTED";
    }
}

} // namespace DeviceClassification

} // namespace KeyStudio
