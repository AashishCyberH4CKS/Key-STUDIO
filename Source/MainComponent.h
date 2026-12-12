#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Utilities/SettingsManager.h"
#include "Devices/DeviceManager.h"
#include "Audio/AudioEngine.h"
#include "UI/KeyStudioLookAndFeel.h"
#include "UI/HeaderComponent.h"
#include "UI/DevicePanel.h"
#include "UI/WaveformComponent.h"
#include "UI/RecordingControls.h"

namespace KeyStudio
{

class MainComponent : public juce::Component,
                      private juce::Timer
{
public:
    MainComponent();
    ~MainComponent() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    bool hasActiveRecording() const;
    void finalizeRecordingBeforeExit();

private:
    void timerCallback() override;
    void refreshUIState();
    void checkCrashRecovery();
    void openExportDialog(const juce::File& overrideSessionFile = {}, double overrideSampleRate = 0.0);
    void openSettingsDialog();

    KeyStudioLookAndFeel lookAndFeel_;
    SettingsManager settingsManager_;
    DeviceManager deviceManager_;
    AudioEngine audioEngine_;

    HeaderComponent header_;
    DevicePanel devicePanel_;
    WaveformComponent waveform_;
    RecordingControls controls_;

    juce::String transientError_;
    int healthPollTickCounter_ { 0 };
    std::unique_ptr<juce::DialogWindow> activeModalWindow_;
    juce::TooltipWindow tooltipWindow_ { this, 500 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainComponent)
};

} // namespace KeyStudio
