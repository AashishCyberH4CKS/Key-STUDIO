#include "AudioRecorder.h"
#include "../Utilities/Logger.h"

namespace KeyStudio
{

AudioRecorder::~AudioRecorder()
{
    if (isSessionOpen())
        stopRecording();
}

bool AudioRecorder::startRecording(const juce::File& sessionDirectory, double sampleRate)
{
    if (isSessionOpen())
        stopRecording();

    if (!sessionDirectory.exists() && !sessionDirectory.createDirectory())
        return false;

    const auto timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
    const auto wavFile = sessionDirectory.getChildFile("KeyStudio_Session_" + timestamp + ".wav");

    if (!writer_.startSession(wavFile, sampleRate))
        return false;

    sessionDirectory_ = sessionDirectory;
    sessionFile_ = wavFile;
    sampleRate_ = sampleRate;

    writeRecoveryMarker(sessionDirectory, wavFile, sampleRate);

    state_.store(RecordingState::Recording, std::memory_order_release);
    Logger::getInstance().info("AudioRecorder", "Recording started.");
    return true;
}

bool AudioRecorder::pauseRecording()
{
    if (getState() != RecordingState::Recording)
        return false;

    state_.store(RecordingState::Paused, std::memory_order_release);
    Logger::getInstance().info("AudioRecorder",
        "Recording paused at " + juce::String(getRecordedDurationSeconds(), 2) + "s.");
    return true;
}

bool AudioRecorder::resumeRecording()
{
    if (getState() != RecordingState::Paused)
        return false;

    state_.store(RecordingState::Recording, std::memory_order_release);
    Logger::getInstance().info("AudioRecorder", "Recording resumed.");
    return true;
}

bool AudioRecorder::stopRecording()
{
    if (!isSessionOpen())
        return false;

    state_.store(RecordingState::Stopped, std::memory_order_release);
    writer_.stopSession();
    removeRecoveryMarker();

    Logger::getInstance().info("AudioRecorder",
        "Recording stopped. Final duration: " + juce::String(getRecordedDurationSeconds(), 2) + "s.");
    return true;
}

bool AudioRecorder::restartRecording(const juce::File& sessionDirectory, double sampleRate)
{
    if (isSessionOpen())
        stopRecording();

    if (sessionFile_.existsAsFile())
        sessionFile_.deleteFile();

    removeRecoveryMarker();
    state_.store(RecordingState::Idle, std::memory_order_release);

    Logger::getInstance().info("AudioRecorder", "Discarded previous take; restarting recording from 00:00.");
    return startRecording(sessionDirectory, sampleRate);
}

void AudioRecorder::resetToIdle()
{
    if (isSessionOpen())
        stopRecording();

    state_.store(RecordingState::Idle, std::memory_order_release);
}

void AudioRecorder::processAudioInput(const float* leftChannel,
                                      const float* rightChannel,
                                      int numSamples)
{
    // Only record when actively Recording; Paused skips samples cleanly with zero silence inserted
    if (state_.load(std::memory_order_acquire) == RecordingState::Recording)
    {
        writer_.pushSamples(leftChannel, rightChannel, numSamples);
    }
}

double AudioRecorder::getRecordedDurationSeconds() const
{
    if (sampleRate_ <= 0.0)
        return 0.0;
    return static_cast<double>(writer_.getTotalSamplesWritten()) / sampleRate_;
}

void AudioRecorder::writeRecoveryMarker(const juce::File& sessionDirectory,
                                        const juce::File& wavFile,
                                        double sampleRate)
{
    recoveryMarkerFile_ = sessionDirectory.getChildFile("active_session.ksession");
    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("sessionWavPath", wavFile.getFullPathName());
    obj->setProperty("sampleRate", sampleRate);
    obj->setProperty("startedAt", juce::Time::getCurrentTime().toISO8601(true));
    recoveryMarkerFile_.replaceWithText(juce::JSON::toString(juce::var(obj.release()), false));
}

void AudioRecorder::removeRecoveryMarker()
{
    if (recoveryMarkerFile_.existsAsFile())
        recoveryMarkerFile_.deleteFile();
}

juce::File AudioRecorder::findRecoverableSession(const juce::File& sessionDirectory)
{
    auto marker = sessionDirectory.getChildFile("active_session.ksession");
    if (!marker.existsAsFile())
        return {};

    auto parsed = juce::JSON::parse(marker);
    if (!parsed.isObject())
        return {};

    const auto wavPath = parsed.getProperty("sessionWavPath", "").toString();
    if (wavPath.isEmpty())
        return {};

    juce::File wavFile(wavPath);
    if (wavFile.existsAsFile() && wavFile.getSize() > 44)
        return wavFile;

    return {};
}

bool AudioRecorder::recoverSessionFile(const juce::File& sessionWavFile)
{
    return AudioWriter::repairUnfinalizedWavFile(sessionWavFile);
}

void AudioRecorder::clearRecoverableMarker(const juce::File& sessionDirectory)
{
    auto marker = sessionDirectory.getChildFile("active_session.ksession");
    if (marker.existsAsFile())
        marker.deleteFile();
}

} // namespace KeyStudio
