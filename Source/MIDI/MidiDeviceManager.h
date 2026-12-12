#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include "../Devices/DeviceStatus.h"
#include <atomic>
#include <functional>
#include <vector>

namespace KeyStudio
{

class MidiDeviceManager : private juce::MidiInputCallback
{
public:
    MidiDeviceManager();
    ~MidiDeviceManager() override;

    void refreshDevices();
    std::vector<juce::MidiDeviceInfo> getAvailableDevices() const;

    bool connectToDevice(const juce::String& identifier);
    bool connectToBestKeyboardDevice(const juce::String& preferredName = {});
    void disconnect();

    bool isConnected() const;
    bool verifyCurrentDeviceStillPresent();

    MidiDeviceState getState() const;
    bool hasRecentActivity(juce::int64 windowMs = 250) const;

    using StateCallback = std::function<void()>;
    void setStateCallback(StateCallback cb);

private:
    void handleIncomingMidiMessage(juce::MidiInput* source,
                                   const juce::MidiMessage& message) override;

    mutable juce::CriticalSection lock_;
    std::vector<juce::MidiDeviceInfo> availableDevices_;
    std::unique_ptr<juce::MidiInput> activeInput_;
    juce::MidiDeviceInfo activeDeviceInfo_;
    std::atomic<juce::int64> lastMidiActivityMs_ { 0 };
    StateCallback stateCallback_;
};

} // namespace KeyStudio
