#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>

namespace KeyStudio
{

struct StereoWaveformPoint
{
    float minL { 0.0f };
    float maxL { 0.0f };
    float minR { 0.0f };
    float maxR { 0.0f };
};

class AudioMonitor
{
public:
    static constexpr int kWaveformHistorySize = 1024;
    static constexpr float kClipThreshold = 0.999f;

    AudioMonitor();

    void reset();
    void resetClipIndicators();

    // Called from real-time audio thread (lock-free, allocation-free)
    void pushAudioBlock(const float* leftChannel,
                        const float* rightChannel,
                        int numSamples);

    // Called from UI thread
    float getPeakLeft() const;
    float getPeakRight() const;
    float getRmsLeft() const;
    float getRmsRight() const;
    bool isClippingLeft() const;
    bool isClippingRight() const;
    bool isSignalPresent() const;

    // Copies the latest N waveform points in chronological order
    void getWaveformSnapshot(std::vector<StereoWaveformPoint>& outPoints) const;

    // Decays peak meters smoothly (call from UI timer at ~30-60 Hz)
    void decayMeters(float decayFactor = 0.88f);

private:
    std::atomic<float> peakLeft_ { 0.0f };
    std::atomic<float> peakRight_ { 0.0f };
    std::atomic<float> rmsLeft_ { 0.0f };
    std::atomic<float> rmsRight_ { 0.0f };
    std::atomic<bool> clipLeft_ { false };
    std::atomic<bool> clipRight_ { false };

    // Lock-free ring buffer for downsampled stereo waveform points
    std::vector<StereoWaveformPoint> ringBuffer_;
    std::atomic<int> writeIndex_ { 0 };

    // Accumulator for downsampling audio samples into waveform points
    static constexpr int kSamplesPerPoint = 256;
    int accumCount_ { 0 };
    float accumMinL_ { 0.0f };
    float accumMaxL_ { 0.0f };
    float accumMinR_ { 0.0f };
    float accumMaxR_ { 0.0f };
};

} // namespace KeyStudio
