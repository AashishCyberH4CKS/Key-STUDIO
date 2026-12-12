#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include "DeviceStatus.h"
#include "../MIDI/MidiDeviceManager.h"
#include "../Utilities/SettingsManager.h"
#include <functional>
#include <vector>

namespace KeyStudio
{

struct AudioInputCandidate
{
    juce::String name;
    juce::String driverType;
    bool isKeyboardDevice { false };
    bool isBlockedBuiltIn { false };
};

class DeviceManager : private juce::ChangeListener
{
public:
    DeviceManager(SettingsManager& settingsManager);
    ~DeviceManager() override;

    void initialise();
    void shutdown();

    void refreshDevices(bool autoConnectKeyboard = true);

    std::vector<juce::String> getAvailableDriverTypes() const;
    juce::String getCurrentDriverType() const;
    bool setDriverType(const juce::String& driverTypeName);

    std::vector<AudioInputCandidate> getAvailableAudioInputs() const;
    std::vector<juce::MidiDeviceInfo> getAvailableMidiInputs() const;

    bool selectAudioInputDevice(const juce::String& deviceName,
                                double preferredSampleRate = 44100.0,
                                int preferredBufferSize = 512);
    void disconnectAudioInput();

    bool selectMidiInputDevice(const juce::String& identifier);
    void disconnectMidiInput();

    bool setSampleRate(double sampleRate);
    std::vector<double> getSupportedSampleRates() const;

    // Periodic health check (call from UI timer ~1 Hz) to detect USB unplug
    void pollDeviceHealth();

    SystemDeviceStatus getStatus() const;
    bool isReadyToRecord() const;
    bool hasMidiActivity(juce::int64 windowMs = 250) const;

    juce::AudioDeviceManager& getJuceAudioDeviceManager() { return juceAudioManager_; }
    const juce::AudioDeviceManager& getJuceAudioDeviceManager() const { return juceAudioManager_; }
    MidiDeviceManager& getMidiDeviceManager() { return midiManager_; }

    using StatusChangedCallback = std::function<void(const SystemDeviceStatus&)>;
    using DisconnectionCallback = std::function<void(const juce::String& reason)>;

    void setStatusChangedCallback(StatusChangedCallback cb);
    void setDisconnectionCallback(DisconnectionCallback cb);

private:
    void changeListenerCallback(juce::ChangeBroadcaster* source) override;
    void updateStatusAndNotify();
    bool isAudioDevicePresentInSystem(const juce::String& deviceName) const;

    SettingsManager& settingsManager_;
    mutable juce::AudioDeviceManager juceAudioManager_;
    MidiDeviceManager midiManager_;

    mutable juce::CriticalSection lock_;
    SystemDeviceStatus currentStatus_;
    bool audioConnected_ { false };
    juce::String connectedAudioDeviceName_;

    StatusChangedCallback statusChangedCallback_;
    DisconnectionCallback disconnectionCallback_;
};

} // namespace KeyStudio
