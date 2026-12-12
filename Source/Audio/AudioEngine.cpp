#include "AudioEngine.h"
#include "../Utilities/Logger.h"

namespace KeyStudio
{

AudioEngine::AudioEngine(DeviceManager& deviceManager, SettingsManager& settingsManager)
    : deviceManager_(deviceManager),
      settingsManager_(settingsManager)
{
}

AudioEngine::~AudioEngine()
{
    shutdown();
}

void AudioEngine::initialise()
{
    deviceManager_.getJuceAudioDeviceManager().addAudioCallback(this);
}

void AudioEngine::shutdown()
{
    if (recorder_.isSessionOpen())
        recorder_.stopRecording();

    deviceManager_.getJuceAudioDeviceManager().removeAudioCallback(this);
}

bool AudioEngine::startRecording()
{
    if (!deviceManager_.isReadyToRecord())
    {
        lastError_ = "Cannot start recording: both USB MIDI and USB Audio must be connected and verified.";
        Logger::getInstance().warning("AudioEngine", lastError_);
        return false;
    }

    const double sr = activeSampleRate_.load(std::memory_order_acquire);
    const auto sessionDir = settingsManager_.getSessionDirectory();

    if (!recorder_.startRecording(sessionDir, sr))
    {
        lastError_ = recorder_.getLastError();
        if (lastError_.isEmpty())
            lastError_ = "Failed to start recording session.";
        return false;
    }

    lastError_.clear();
    return true;
}

bool AudioEngine::pauseRecording()
{
    return recorder_.pauseRecording();
}

bool AudioEngine::resumeRecording()
{
    if (!deviceManager_.isReadyToRecord())
    {
        lastError_ = "Cannot resume recording: keyboard USB connection is lost.";
        return false;
    }
    return recorder_.resumeRecording();
}

bool AudioEngine::stopRecording()
{
    return recorder_.stopRecording();
}

bool AudioEngine::restartRecording()
{
    if (!deviceManager_.isReadyToRecord())
    {
        lastError_ = "Cannot restart recording: both USB MIDI and USB Audio must be connected and verified.";
        Logger::getInstance().warning("AudioEngine", lastError_);
        return false;
    }

    const double sr = activeSampleRate_.load(std::memory_order_acquire);
    const auto sessionDir = settingsManager_.getSessionDirectory();

    monitor_.resetClipIndicators();
    if (!recorder_.restartRecording(sessionDir, sr))
    {
        lastError_ = recorder_.getLastError();
        if (lastError_.isEmpty())
            lastError_ = "Failed to restart recording session.";
        return false;
    }

    lastError_.clear();
    return true;
}

void AudioEngine::handleUnexpectedDisconnection(const juce::String& reason)
{
    if (recorder_.isSessionOpen())
    {
        recorder_.stopRecording();
        lastError_ = reason + " Recording was safely finalized and preserved.";
        Logger::getInstance().warning("AudioEngine", lastError_);
    }
    monitor_.reset();
}

void AudioEngine::processSyntheticAudioBlock(const float* leftChannel,
                                             const float* rightChannel,
                                             int numSamples)
{
    monitor_.pushAudioBlock(leftChannel, rightChannel, numSamples);
    recorder_.processAudioInput(leftChannel, rightChannel, numSamples);
}

void AudioEngine::audioDeviceIOCallbackWithContext(
    const float* const* inputChannelData,
    int numInputChannels,
    float* const* outputChannelData,
    int numOutputChannels,
    int numSamples,
    const juce::AudioIODeviceCallbackContext& /*context*/)
{
    // Silence any output channels to prevent acoustic feedback
    for (int ch = 0; ch < numOutputChannels; ++ch)
    {
        if (outputChannelData[ch] != nullptr)
            juce::FloatVectorOperations::clear(outputChannelData[ch], numSamples);
    }

    if (numInputChannels <= 0 || inputChannelData == nullptr || inputChannelData[0] == nullptr)
        return;

    const float* left = inputChannelData[0];
    const float* right = (numInputChannels >= 2 && inputChannelData[1] != nullptr)
                             ? inputChannelData[1]
                             : left;

    // Pass unmodified digital audio directly to monitor and lock-free recorder
    monitor_.pushAudioBlock(left, right, numSamples);
    recorder_.processAudioInput(left, right, numSamples);
}

void AudioEngine::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    if (device != nullptr)
    {
        activeSampleRate_.store(device->getCurrentSampleRate(), std::memory_order_release);
        Logger::getInstance().info("AudioEngine",
            "Audio device started: " + device->getName()
            + " @ " + juce::String(device->getCurrentSampleRate(), 0) + " Hz");
    }
    monitor_.reset();
}

void AudioEngine::audioDeviceStopped()
{
    monitor_.reset();
    Logger::getInstance().info("AudioEngine", "Audio device stopped.");
}

} // namespace KeyStudio
