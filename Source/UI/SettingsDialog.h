#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Devices/DeviceManager.h"
#include "../Utilities/SettingsManager.h"

namespace KeyStudio
{

class SettingsDialog : public juce::Component
{
public:
    SettingsDialog(DeviceManager& deviceManager,
                   SettingsManager& settingsManager,
                   std::function<void()> onApplied,
                   std::function<void()> onCloseRequested);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void applySettings();

    DeviceManager& deviceManager_;
    SettingsManager& settingsManager_;
    std::function<void()> onApplied_;
    std::function<void()> onCloseRequested_;

    juce::Label titleLabel_ { {}, "Audio & Device Settings" };
    juce::Label driverLabel_ { {}, "Audio Driver API:" };
    juce::ComboBox driverCombo_;

    juce::Label sampleRateLabel_ { {}, "Sample Rate:" };
    juce::ComboBox sampleRateCombo_;

    juce::Label bitDepthLabel_ { {}, "Default WAV Bit Depth:" };
    juce::ComboBox bitDepthCombo_;

    juce::Label bufferSizeLabel_ { {}, "Buffer Size:" };
    juce::ComboBox bufferSizeCombo_;

    juce::ToggleButton requireMidiToggle_ { "Require USB MIDI verification before recording (Recommended)" };

    juce::TextButton applyButton_ { "Apply & Close" };
    juce::TextButton cancelButton_ { "Cancel" };
};

} // namespace KeyStudio
