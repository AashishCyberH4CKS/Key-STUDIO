#include <juce_core/juce_core.h>
#include "Audio/AudioRecorder.h"
#include <cmath>
#include <vector>

namespace KeyStudio
{

class RecordingTests : public juce::UnitTest
{
public:
    RecordingTests() : UnitTest("RecordingTests", "KeyStudio") {}

    void runTest() override
    {
        auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                           .getChildFile("KeyStudio_Test_Rec_" + juce::String(juce::Random::getSystemRandom().nextInt()));
        tempDir.createDirectory();

        beginTest("Record, Pause, Resume, Stop excludes paused intervals with zero silence");
        {
            AudioRecorder recorder;
            constexpr double sr = 44100.0;
            constexpr int block = 512;
            std::vector<float> left(block, 0.25f);
            std::vector<float> right(block, -0.25f);

            expect(recorder.startRecording(tempDir, sr));
            expect(recorder.isRecording());

            // Record 10 blocks (5120 samples)
            for (int i = 0; i < 10; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);

            // Pause and feed 20 blocks (must NOT be recorded!)
            expect(recorder.pauseRecording());
            expect(recorder.isPaused());
            for (int i = 0; i < 20; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);

            // Resume and feed 10 more blocks (5120 samples)
            expect(recorder.resumeRecording());
            expect(recorder.isRecording());
            for (int i = 0; i < 10; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);

            // Repeat pause/resume cycle
            expect(recorder.pauseRecording());
            for (int i = 0; i < 5; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);
            expect(recorder.resumeRecording());
            for (int i = 0; i < 5; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);

            expect(recorder.stopRecording());
            expect(recorder.hasCompletedRecording());
            expectEquals(recorder.getDroppedSamples(), juce::int64(0));

            // Total expected = (10 + 10 + 5) * 512 = 12800 samples
            const juce::int64 expectedSamples = 25 * block;
            expectEquals(recorder.getTotalSamplesRecorded(), expectedSamples);

            // Verify actual WAV file length on disk
            juce::WavAudioFormat wav;
            auto inStream = recorder.getSessionFile().createInputStream();
            std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(inStream.release(), true));
            expect(reader != nullptr);
            if (reader != nullptr)
            {
                expectEquals(reader->lengthInSamples, expectedSamples);
                expectEquals(static_cast<int>(reader->numChannels), 2);
                expectWithinAbsoluteError(reader->sampleRate, sr, 0.1);
            }
        }

        beginTest("5-minute continuous recording stress test (zero dropouts)");
        {
            AudioRecorder recorder;
            constexpr double sr = 44100.0;
            constexpr int block = 4096;
            // 5 minutes = 300 seconds = 13,230,000 samples
            constexpr juce::int64 targetSamples = 44100LL * 300LL;

            std::vector<float> left(block);
            std::vector<float> right(block);
            for (int i = 0; i < block; ++i)
            {
                left[static_cast<size_t>(i)] = 0.4f * std::sin(2.0f * 3.14159265f * 440.0f * i / 44100.0f);
                right[static_cast<size_t>(i)] = left[static_cast<size_t>(i)];
            }

            expect(recorder.startRecording(tempDir, sr));

            juce::int64 pushed = 0;
            while (pushed < targetSamples)
            {
                const int n = static_cast<int>(juce::jmin<juce::int64>(block, targetSamples - pushed));
                recorder.processAudioInput(left.data(), right.data(), n);
                pushed += n;

                // Pace at ~90x real-time so background writer thread drains FIFO realistically
                if ((pushed % (block * 4)) == 0)
                    juce::Thread::sleep(4);
            }

            expect(recorder.stopRecording());
            expectEquals(recorder.getDroppedSamples(), juce::int64(0));
            expect(!recorder.hasWriteError());
            expectEquals(recorder.getTotalSamplesRecorded(), targetSamples);
        }

        beginTest("Restart recording discards previous take and starts fresh from 0");
        {
            AudioRecorder recorder;
            constexpr double sr = 44100.0;
            constexpr int block = 512;
            std::vector<float> left(block, 0.3f);
            std::vector<float> right(block, -0.3f);

            expect(recorder.startRecording(tempDir, sr));
            for (int i = 0; i < 6; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);
            expect(recorder.stopRecording());
            const auto firstTakeFile = recorder.getSessionFile();

            // Restart after stop: old take file must be deleted and new take starts at 0
            expect(recorder.restartRecording(tempDir, sr));
            expect(recorder.isRecording());
            expect(!firstTakeFile.existsAsFile() || firstTakeFile == recorder.getSessionFile());

            for (int i = 0; i < 4; ++i)
                recorder.processAudioInput(left.data(), right.data(), block);
            expect(recorder.stopRecording());
            expectEquals(recorder.getTotalSamplesRecorded(), juce::int64(4 * block));
        }

        tempDir.deleteRecursively();
    }
};

static RecordingTests recordingTests;

} // namespace KeyStudio
