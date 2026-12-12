#include <juce_core/juce_core.h>
#include "Audio/AudioMonitor.h"
#include <cmath>
#include <vector>

namespace KeyStudio
{

class AudioEngineTests : public juce::UnitTest
{
public:
    AudioEngineTests() : UnitTest("AudioEngineTests", "KeyStudio") {}

    void runTest() override
    {
        beginTest("AudioMonitor tracks stereo peaks, RMS, clipping, and waveform");
        AudioMonitor monitor;

        constexpr int N = 1024;
        std::vector<float> left(N, 0.0f);
        std::vector<float> right(N, 0.0f);

        for (int i = 0; i < N; ++i)
        {
            left[static_cast<size_t>(i)] = 0.5f * std::sin(2.0f * 3.14159265f * 440.0f * i / 44100.0f);
            right[static_cast<size_t>(i)] = 0.25f * std::sin(2.0f * 3.14159265f * 440.0f * i / 44100.0f);
        }

        monitor.pushAudioBlock(left.data(), right.data(), N);
        expectWithinAbsoluteError(monitor.getPeakLeft(), 0.5f, 0.02f);
        expectWithinAbsoluteError(monitor.getPeakRight(), 0.25f, 0.02f);
        expect(!monitor.isClippingLeft());
        expect(!monitor.isClippingRight());
        expect(monitor.isSignalPresent());

        std::vector<StereoWaveformPoint> pts;
        monitor.getWaveformSnapshot(pts);
        expectEquals(static_cast<int>(pts.size()), AudioMonitor::kWaveformHistorySize);

        // Trigger clipping on left channel
        left[10] = 1.0f;
        monitor.pushAudioBlock(left.data(), right.data(), N);
        expect(monitor.isClippingLeft());
        expect(!monitor.isClippingRight());

        monitor.resetClipIndicators();
        expect(!monitor.isClippingLeft());

        beginTest("Synthetic piano note with sustained decay tail preserves tail energy");
        monitor.reset();
        // Simulate 1s attack/hold + 2s natural sustain decay after key release
        constexpr int sr = 44100;
        std::vector<float> tailL(sr, 0.0f);
        std::vector<float> tailR(sr, 0.0f);
        for (int i = 0; i < sr; ++i)
        {
            const float env = std::exp(-2.0f * static_cast<float>(i) / static_cast<float>(sr));
            tailL[static_cast<size_t>(i)] = 0.6f * env * std::sin(2.0f * 3.14159265f * 261.63f * i / sr);
            tailR[static_cast<size_t>(i)] = tailL[static_cast<size_t>(i)];
        }
        monitor.pushAudioBlock(tailL.data(), tailR.data(), sr);
        expect(monitor.isSignalPresent());
        expectGreaterThan(monitor.getRmsLeft(), 0.05f);
    }
};

static AudioEngineTests audioEngineTests;

} // namespace KeyStudio
