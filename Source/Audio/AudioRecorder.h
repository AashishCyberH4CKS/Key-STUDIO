#pragma once

#include "AudioWriter.h"
#include <atomic>

namespace KeyStudio
{

enum class RecordingState
{
    Idle,
    Recording,
    Paused,
    Stopped
};

class AudioRecorder
{
public:
    AudioRecorder() = default;
    ~AudioRecorder();

    bool startRecording(const juce::File& sessionDirectory, double sampleRate);
    bool pauseRecording();
    bool resumeRecording();
    bool stopRecording();
    bool restartRecording(const juce::File& sessionDirectory, double sampleRate);
    void resetToIdle();

    // Called from real-time audio thread (lock-free)
    void processAudioInput(const float* leftChannel,
                           const float* rightChannel,
                           int numSamples);

    RecordingState getState() const { return state_.load(std::memory_order_acquire); }
    bool isRecording() const { return getState() == RecordingState::Recording; }
    bool isPaused() const { return getState() == RecordingState::Paused; }
    bool isSessionOpen() const
    {
        const auto s = getState();
        return s == RecordingState::Recording || s == RecordingState::Paused;
    }

    double getRecordedDurationSeconds() const;
    juce::int64 getTotalSamplesRecorded() const { return writer_.getTotalSamplesWritten(); }
    juce::int64 getDroppedSamples() const { return writer_.getDroppedSamples(); }
    bool hasWriteError() const { return writer_.hasWriteError(); }
    juce::String getLastError() const { return writer_.getLastError(); }

    juce::File getSessionFile() const { return sessionFile_; }
    double getSampleRate() const { return sampleRate_; }
    bool hasCompletedRecording() const { return getState() == RecordingState::Stopped && sessionFile_.existsAsFile(); }

    // Crash recovery helpers
    static juce::File findRecoverableSession(const juce::File& sessionDirectory);
    static bool recoverSessionFile(const juce::File& sessionWavFile);
    static void clearRecoverableMarker(const juce::File& sessionDirectory);

private:
    void writeRecoveryMarker(const juce::File& sessionDirectory, const juce::File& wavFile, double sampleRate);
    void removeRecoveryMarker();

    AudioWriter writer_;
    std::atomic<RecordingState> state_ { RecordingState::Idle };
    juce::File sessionDirectory_;
    juce::File sessionFile_;
    juce::File recoveryMarkerFile_;
    double sampleRate_ { 44100.0 };
};

} // namespace KeyStudio
