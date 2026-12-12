#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Devices/DeviceManager.h"

namespace KeyStudio
{

class DevicePanel : public juce::Component
{
public:
    explicit DevicePanel(DeviceManager& deviceManager);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void refreshDisplay(const SystemDeviceStatus& status, bool midiActivity);
    void setControlsEnabled(bool enabled);

private:
    void populateDeviceLists();

    DeviceManager& deviceManager_;
    SystemDeviceStatus currentStatus_;
    bool midiActivityActive_ { false };
    bool updatingCombos_ { false };

    juce::ComboBox midiSelector_;
    juce::ComboBox audioSelector_;
    juce::TextButton refreshButton_ { "Refresh Devices" };

    std::vector<juce::MidiDeviceInfo> midiDevices_;
    std::vector<AudioInputCandidate> audioCandidates_;
};

} // namespace KeyStudio
