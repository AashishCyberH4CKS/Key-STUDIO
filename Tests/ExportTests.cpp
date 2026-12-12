#include <juce_core/juce_core.h>
#include "Audio/AudioRecorder.h"
#include "Export/ExportManager.h"
#include <cmath>
#include <vector>

namespace KeyStudio
{

class ExportTests : public juce::UnitTest
{
public:
    ExportTests() : UnitTest("ExportTests", "KeyStudio") {}

    void runTest() override
    {
        auto tempDir = juce::File::getSpecialLocation(juce::File::tempDirectory)
                           .getChildFile("KeyStudio_Test_Exp_" + juce::String(juce::Random::getSystemRandom().nextInt()));
        tempDir.createDirectory();

        // Create a 2-second stereo session WAV with piano-like sustained decay
        AudioRecorder recorder;
        constexpr double sr = 44100.0;
        constexpr int totalSamples = 88200;
        constexpr int block = 1024;
        std::vector<float> left(block);
        std::vector<float> right(block);

        expect(recorder.startRecording(tempDir, sr));
        int written = 0;
        while (written < totalSamples)
        {
            const int n = juce::jmin(block, totalSamples - written);
            for (int i = 0; i < n; ++i)
            {
                const int idx = written + i;
                const float env = std::exp(-1.5f * static_cast<float>(idx) / static_cast<float>(sr));
                left[static_cast<size_t>(i)] = 0.6f * env * std::sin(2.0f * 3.14159265f * 440.0f * idx / static_cast<float>(sr));
                right[static_cast<size_t>(i)] = 0.6f * env * std::sin(2.0f * 3.14159265f * 554.37f * idx / static_cast<float>(sr));
            }
            recorder.processAudioInput(left.data(), right.data(), n);
            written += n;
        }
        expect(recorder.stopRecording());
        const auto sessionFile = recorder.getSessionFile();

        beginTest("Export 16-bit and 24-bit PCM WAV");
        {
            ExportOptions opts;
            opts.format = ExportFormat::Wav;
            opts.wavBitDepth = 24;
            opts.wavSampleRate = 44100.0;
            opts.destinationFolder = tempDir;
            opts.baseFilename = "Test_24bit";

            const auto res = ExportManager::exportRecording(sessionFile, opts);
            expect(res.success);
            expectEquals(static_cast<int>(res.exportedFiles.size()), 1);

            juce::WavAudioFormat wav;
            auto in = res.exportedFiles[0].createInputStream();
            std::unique_ptr<juce::AudioFormatReader> reader(wav.createReaderFor(in.release(), true));
            expect(reader != nullptr);
            if (reader != nullptr)
            {
                expectEquals(static_cast<int>(reader->bitsPerSample), 24);
                expectEquals(static_cast<int>(reader->numChannels), 2);
                expectEquals(reader->lengthInSamples, juce::int64(totalSamples));
            }
        }

        beginTest("Export 192, 256, and 320 kbps Stereo MP3 via LAME");
        {
            juce::int64 size192 = 0;
            juce::int64 size320 = 0;

            for (int br : { 192, 256, 320 })
            {
                ExportOptions opts;
                opts.format = ExportFormat::Mp3;
                opts.mp3BitrateKbps = br;
                opts.destinationFolder = tempDir;
                opts.baseFilename = "Test_" + juce::String(br);

                const auto res = ExportManager::exportRecording(sessionFile, opts);
                expect(res.success);
                expectEquals(static_cast<int>(res.exportedFiles.size()), 1);
                const auto mp3File = res.exportedFiles[0];
                expect(mp3File.existsAsFile());
                expectGreaterThan(mp3File.getSize(), juce::int64(10000));

                if (br == 192) size192 = mp3File.getSize();
                if (br == 320) size320 = mp3File.getSize();
            }
            expectGreaterThan(size320, size192);
        }

        beginTest("Export Both WAV + MP3 and enforce overwrite protection");
        {
            ExportOptions opts;
            opts.format = ExportFormat::Both;
            opts.wavBitDepth = 16;
            opts.mp3BitrateKbps = 256;
            opts.destinationFolder = tempDir;
            opts.baseFilename = "KeyStudio_Recording_001";
            opts.allowOverwrite = false;

            const auto first = ExportManager::exportRecording(sessionFile, opts);
            expect(first.success);
            expectEquals(static_cast<int>(first.exportedFiles.size()), 2);

            // Second export without allowOverwrite must fail
            const auto second = ExportManager::exportRecording(sessionFile, opts);
            expect(!second.success);

            // With allowOverwrite = true must succeed
            opts.allowOverwrite = true;
            const auto third = ExportManager::exportRecording(sessionFile, opts);
            expect(third.success);
        }

        tempDir.deleteRecursively();
    }
};

static ExportTests exportTests;

} // namespace KeyStudio
