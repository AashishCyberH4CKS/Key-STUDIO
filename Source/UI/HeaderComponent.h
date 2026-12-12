#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Devices/DeviceStatus.h"
#include "../Audio/AudioRecorder.h"
#include <functional>

namespace KeyStudio
{

class HeaderComponent : public juce::Component
{
public:
    HeaderComponent();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void updateStatus(const SystemDeviceStatus& deviceStatus, RecordingState recordingState);

    std::function<void()> onSettingsClicked;

private:
    juce::TextButton settingsButton_ { "Settings" };
    juce::Image logoImage_;
    juce::String statusLabelText_ { "DISCONNECTED" };
    juce::String formatBadgeText_ { "44.1 kHz  •  STEREO" };
    juce::Colour statusColour_ { 0xFFEF4444 };
};

} // namespace KeyStudio
