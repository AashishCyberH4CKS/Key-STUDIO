#include "AudioMonitor.h"
#include <cmath>

namespace KeyStudio
{

AudioMonitor::AudioMonitor()
    : ringBuffer_(kWaveformHistorySize)
{
    reset();
}

void AudioMonitor::reset()
{
    peakLeft_.store(0.0f, std::memory_order_relaxed);
    peakRight_.store(0.0f, std::memory_order_relaxed);
    rmsLeft_.store(0.0f, std::memory_order_relaxed);
    rmsRight_.store(0.0f, std::memory_order_relaxed);
    clipLeft_.store(false, std::memory_order_relaxed);
    clipRight_.store(false, std::memory_order_relaxed);

    for (auto& pt : ringBuffer_)
        pt = {};

    writeIndex_.store(0, std::memory_order_release);
    accumCount_ = 0;
    accumMinL_ = accumMaxL_ = 0.0f;
    accumMinR_ = accumMaxR_ = 0.0f;
}

void AudioMonitor::resetClipIndicators()
{
    clipLeft_.store(false, std::memory_order_relaxed);
    clipRight_.store(false, std::memory_order_relaxed);
}

void AudioMonitor::pushAudioBlock(const float* leftChannel,
                                  const float* rightChannel,
                                  int numSamples)
{
    if (numSamples <= 0 || leftChannel == nullptr)
        return;

    const float* right = (rightChannel != nullptr) ? rightChannel : leftChannel;

    float blockMaxL = 0.0f;
    float blockMaxR = 0.0f;
    double sumSqL = 0.0;
    double sumSqR = 0.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const float l = leftChannel[i];
        const float r = right[i];
        const float absL = std::abs(l);
        const float absR = std::abs(r);

        if (absL > blockMaxL) blockMaxL = absL;
        if (absR > blockMaxR) blockMaxR = absR;

        sumSqL += static_cast<double>(l) * static_cast<double>(l);
        sumSqR += static_cast<double>(r) * static_cast<double>(r);

        if (accumCount_ == 0)
        {
            accumMinL_ = accumMaxL_ = l;
            accumMinR_ = accumMaxR_ = r;
        }
        else
        {
            if (l < accumMinL_) accumMinL_ = l;
            if (l > accumMaxL_) accumMaxL_ = l;
            if (r < accumMinR_) accumMinR_ = r;
            if (r > accumMaxR_) accumMaxR_ = r;
        }

        if (++accumCount_ >= kSamplesPerPoint)
        {
            const int idx = writeIndex_.load(std::memory_order_relaxed) % kWaveformHistorySize;
            ringBuffer_[static_cast<size_t>(idx)] = {
                accumMinL_, accumMaxL_, accumMinR_, accumMaxR_
            };
            writeIndex_.store((idx + 1) % kWaveformHistorySize, std::memory_order_release);
            accumCount_ = 0;
        }
    }

    const float rmsL = static_cast<float>(std::sqrt(sumSqL / numSamples));
    const float rmsR = static_cast<float>(std::sqrt(sumSqR / numSamples));

    // Update atomic peaks (keep higher of decayed peak or new block peak)
    float prevPeakL = peakLeft_.load(std::memory_order_relaxed);
    if (blockMaxL > prevPeakL)
        peakLeft_.store(blockMaxL, std::memory_order_relaxed);

    float prevPeakR = peakRight_.load(std::memory_order_relaxed);
    if (blockMaxR > prevPeakR)
        peakRight_.store(blockMaxR, std::memory_order_relaxed);

    rmsLeft_.store(rmsL, std::memory_order_relaxed);
    rmsRight_.store(rmsR, std::memory_order_relaxed);

    if (blockMaxL >= kClipThreshold)
        clipLeft_.store(true, std::memory_order_relaxed);
    if (blockMaxR >= kClipThreshold)
        clipRight_.store(true, std::memory_order_relaxed);
}

float AudioMonitor::getPeakLeft() const  { return peakLeft_.load(std::memory_order_relaxed); }
float AudioMonitor::getPeakRight() const { return peakRight_.load(std::memory_order_relaxed); }
float AudioMonitor::getRmsLeft() const   { return rmsLeft_.load(std::memory_order_relaxed); }
float AudioMonitor::getRmsRight() const  { return rmsRight_.load(std::memory_order_relaxed); }
bool AudioMonitor::isClippingLeft() const  { return clipLeft_.load(std::memory_order_relaxed); }
bool AudioMonitor::isClippingRight() const { return clipRight_.load(std::memory_order_relaxed); }

bool AudioMonitor::isSignalPresent() const
{
    return getPeakLeft() > 0.0005f || getPeakRight() > 0.0005f;
}

void AudioMonitor::getWaveformSnapshot(std::vector<StereoWaveformPoint>& outPoints) const
{
    outPoints.resize(kWaveformHistorySize);
    const int head = writeIndex_.load(std::memory_order_acquire);
    for (int i = 0; i < kWaveformHistorySize; ++i)
    {
        const int srcIdx = (head + i) % kWaveformHistorySize;
        outPoints[static_cast<size_t>(i)] = ringBuffer_[static_cast<size_t>(srcIdx)];
    }
}

void AudioMonitor::decayMeters(float decayFactor)
{
    peakLeft_.store(peakLeft_.load(std::memory_order_relaxed) * decayFactor, std::memory_order_relaxed);
    peakRight_.store(peakRight_.load(std::memory_order_relaxed) * decayFactor, std::memory_order_relaxed);
}

} // namespace KeyStudio
