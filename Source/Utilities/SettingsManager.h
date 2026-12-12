#pragma once

#include <juce_core/juce_core.h>

namespace KeyStudio
{

struct AppSettings
{
    juce::String preferredDriverType { "Windows Audio" };
    juce::String lastMidiDeviceName;
    juce::String lastAudioDeviceName;
    double sampleRate { 44100.0 };
    int bitDepth { 24 };
    int bufferSize { 512 };
    bool requireMidiVerification { true };
    juce::String defaultExportFolder;
    int lastMp3BitrateKbps { 320 };
    int recordingCounter { 1 };
};

class SettingsManager
{
public:
    explicit SettingsManager(const juce::File& settingsFile = getDefaultSettingsFile());

    bool load();
    bool save();

    AppSettings& getSettings() { return settings_; }
    const AppSettings& getSettings() const { return settings_; }

    juce::File getSessionDirectory() const;
    juce::File getDefaultExportDirectory() const;
    juce::String getNextDefaultRecordingName() const;
    void incrementRecordingCounter();

    static juce::File getDefaultSettingsFile();

private:
    juce::File settingsFile_;
    AppSettings settings_;
};

} // namespace KeyStudio
