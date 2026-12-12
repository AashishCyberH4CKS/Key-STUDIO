#include "WavExporter.h"
#include "../Utilities/Logger.h"

namespace KeyStudio
{

bool WavExporter::exportToWav(const juce::File& sourceSessionWav,
                              const juce::File& destinationWav,
                              int bitDepth,
                              double targetSampleRate,
                              juce::String& outError,
                              const ProgressCallback& progressCb)
{
    if (!sourceSessionWav.existsAsFile())
    {
        outError = "Source recording session file does not exist.";
        return false;
    }

    if (bitDepth != 16 && bitDepth != 24)
    {
        outError = "Unsupported WAV bit depth. Supported: 16-bit or 24-bit PCM.";
        return false;
    }

    juce::WavAudioFormat wavFormat;
    auto inStream = sourceSessionWav.createInputStream();
    if (inStream == nullptr)
    {
        outError = "Failed to open session file for reading.";
        return false;
    }

    std::unique_ptr<juce::AudioFormatReader> reader(
        wavFormat.createReaderFor(inStream.release(), true));
    if (reader == nullptr)
    {
        outError = "Failed to parse recorded session WAV file.";
        return false;
    }

    const double srcRate = reader->sampleRate;
    const double dstRate = (targetSampleRate > 0.0) ? targetSampleRate : srcRate;
    const int numChannels = 2;

    if (destinationWav.existsAsFile() && !destinationWav.deleteFile())
    {
        outError = "Cannot overwrite destination WAV file: " + destinationWav.getFullPathName();
        return false;
    }

    auto outStream = destinationWav.createOutputStream();
    if (outStream == nullptr)
    {
        outError = "Failed to create destination WAV file: " + destinationWav.getFullPathName();
        return false;
    }

    std::unique_ptr<juce::AudioFormatWriter> writer(
        wavFormat.createWriterFor(outStream.get(), dstRate, numChannels, bitDepth, {}, 0));
    if (writer == nullptr)
    {
        outError = "Failed to initialize WAV writer.";
        return false;
    }
    outStream.release();

    const juce::int64 totalSamples = reader->lengthInSamples;
    const int blockSize = 8192;
    juce::AudioBuffer<float> readBuffer(numChannels, blockSize);

    const bool needsResample = std::abs(srcRate - dstRate) > 0.5;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    std::unique_ptr<juce::ResamplingAudioSource> resampler;

    if (needsResample)
    {
        readerSource = std::make_unique<juce::AudioFormatReaderSource>(reader.get(), false);
        resampler = std::make_unique<juce::ResamplingAudioSource>(readerSource.get(), false, numChannels);
        resampler->setResamplingRatio(srcRate / dstRate);
        resampler->prepareToPlay(blockSize, dstRate);

        const juce::int64 expectedOutSamples = static_cast<juce::int64>(
            static_cast<double>(totalSamples) * (dstRate / srcRate));
        juce::int64 written = 0;

        while (written < expectedOutSamples)
        {
            const int toProcess = static_cast<int>(juce::jmin<juce::int64>(blockSize, expectedOutSamples - written));
            juce::AudioSourceChannelInfo info(&readBuffer, 0, toProcess);
            resampler->getNextAudioBlock(info);

            if (!writer->writeFromAudioSampleBuffer(readBuffer, 0, toProcess))
            {
                outError = "Disk write error during WAV export.";
                return false;
            }
            written += toProcess;
            if (progressCb && expectedOutSamples > 0)
                progressCb(static_cast<double>(written) / static_cast<double>(expectedOutSamples));
        }
    }
    else
    {
        juce::int64 pos = 0;
        while (pos < totalSamples)
        {
            const int toRead = static_cast<int>(juce::jmin<juce::int64>(blockSize, totalSamples - pos));
            if (!reader->read(&readBuffer, 0, toRead, pos, true, true))
            {
                outError = "Failed to read audio samples from session.";
                return false;
            }

            if (!writer->writeFromAudioSampleBuffer(readBuffer, 0, toRead))
            {
                outError = "Disk write error during WAV export.";
                return false;
            }

            pos += toRead;
            if (progressCb && totalSamples > 0)
                progressCb(static_cast<double>(pos) / static_cast<double>(totalSamples));
        }
    }

    writer->flush();
    writer.reset();

    Logger::getInstance().info("WavExporter",
        "Exported WAV: " + destinationWav.getFullPathName()
        + " (" + juce::String(dstRate, 0) + " Hz, " + juce::String(bitDepth) + "-bit PCM)");
    return true;
}

} // namespace KeyStudio
