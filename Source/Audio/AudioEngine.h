#pragma once

#include <juce_audio_devices/juce_audio_devices.h>
#include "AudioMonitor.h"
#include "AudioRecorder.h"
#include "../Devices/DeviceManager.h"
#include "../Utilities/SettingsManager.h"
#include <atomic>

namespace KeyStudio
{

class AudioEngine : private juce::AudioIODeviceCallback
{
public:
    AudioEngine(DeviceManager& deviceManager, SettingsManager& settingsManager);
    ~AudioEngine() override;

    void initialise();
    void shutdown();

    bool startRecording();
    bool pauseRecording();
    bool resumeRecording();
    bool stopRecording();
    bool restartRecording();
    void handleUnexpectedDisconnection(const juce::String& reason);

    RecordingState getRecordingState() const { return recorder_.getState(); }
    double getRecordedDurationSeconds() const { return recorder_.getRecordedDurationSeconds(); }
    juce::int64 getDroppedSamples() const { return recorder_.getDroppedSamples(); }
    bool hasWriteError() const { return recorder_.hasWriteError(); }
    juce::String getLastError() const { return lastError_; }

    bool hasCompletedRecording() const { return recorder_.hasCompletedRecording(); }
    juce::File getRecordedSessionFile() const { return recorder_.getSessionFile(); }
    double getRecordedSampleRate() const { return recorder_.getSampleRate(); }

    AudioMonitor& getMonitor() { return monitor_; }
    const AudioMonitor& getMonitor() const { return monitor_; }

    // Direct entry point for synthetic testing without physical hardware
    void processSyntheticAudioBlock(const float* leftChannel,
                                    const float* rightChannel,
                                    int numSamples);

private:
    void audioDeviceIOCallbackWithContext(const float* const* inputChannelData,
                                          int numInputChannels,
                                          float* const* outputChannelData,
                                          int numOutputChannels,
                                          int numSamples,
                                          const juce::AudioIODeviceCallbackContext& context) override;
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override;
    void audioDeviceStopped() override;

    DeviceManager& deviceManager_;
    SettingsManager& settingsManager_;
    AudioMonitor monitor_;
    AudioRecorder recorder_;

    std::atomic<double> activeSampleRate_ { 44100.0 };
    juce::String lastError_;
};

} // namespace KeyStudio
