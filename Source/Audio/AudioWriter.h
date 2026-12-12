#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <atomic>
#include <functional>

namespace KeyStudio
{

class AudioWriter : private juce::Thread
{
public:
    static constexpr int kRingBufferSamples = 48000 * 16; // 16 seconds stereo headroom
    static constexpr int kNumChannels = 2;

    AudioWriter();
    ~AudioWriter() override;

    bool startSession(const juce::File& sessionWavFile, double sampleRate);
    void stopSession();

    // Real-time thread safe: lock-free, allocation-free
    bool pushSamples(const float* leftChannel, const float* rightChannel, int numSamples);

    bool isActive() const { return active_.load(std::memory_order_acquire); }
    juce::int64 getTotalSamplesWritten() const { return totalSamplesWritten_.load(std::memory_order_acquire); }
    juce::int64 getDroppedSamples() const { return droppedSamples_.load(std::memory_order_acquire); }
    bool hasWriteError() const { return writeError_.load(std::memory_order_acquire); }
    juce::String getLastError() const;
    juce::File getSessionFile() const;
    double getSampleRate() const { return sampleRate_; }

    // Repairs a crashed/unfinalized WAV file header if possible
    static bool repairUnfinalizedWavFile(const juce::File& wavFile);

private:
    void run() override;
    void drainFifoToDisk();

    juce::AbstractFifo fifo_ { kRingBufferSamples };
    juce::AudioBuffer<float> ringBuffer_;

    std::unique_ptr<juce::AudioFormatWriter> writer_;
    juce::File sessionFile_;
    double sampleRate_ { 44100.0 };

    std::atomic<bool> active_ { false };
    std::atomic<juce::int64> totalSamplesWritten_ { 0 };
    std::atomic<juce::int64> droppedSamples_ { 0 };
    std::atomic<bool> writeError_ { false };

    mutable juce::CriticalSection errorLock_;
    juce::String lastError_;
    juce::WaitableEvent dataReadyEvent_;
};

} // namespace KeyStudio
