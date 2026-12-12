#include "Mp3Exporter.h"
#include "../Utilities/Logger.h"
#include <lame.h>
#include <vector>

namespace KeyStudio
{

bool Mp3Exporter::exportToMp3(const juce::File& sourceSessionWav,
                              const juce::File& destinationMp3,
                              int bitrateKbps,
                              juce::String& outError,
                              const ProgressCallback& progressCb)
{
    if (!sourceSessionWav.existsAsFile())
    {
        outError = "Source recording session file does not exist.";
        return false;
    }

    if (bitrateKbps != 192 && bitrateKbps != 256 && bitrateKbps != 320)
    {
        outError = "Unsupported MP3 bitrate. Supported: 192, 256, or 320 kbps.";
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

    const int sampleRate = static_cast<int>(reader->sampleRate);
    const juce::int64 totalSamples = reader->lengthInSamples;

    lame_global_flags* lame = lame_init();
    if (lame == nullptr)
    {
        outError = "Failed to initialize LAME MP3 encoder.";
        return false;
    }

    auto cleanupLame = [&]() {
        if (lame != nullptr)
        {
            lame_close(lame);
            lame = nullptr;
        }
    };

    lame_set_num_channels(lame, 2);
    lame_set_in_samplerate(lame, sampleRate);
    lame_set_out_samplerate(lame, sampleRate);
    lame_set_brate(lame, bitrateKbps);
    lame_set_mode(lame, STEREO);
    lame_set_VBR(lame, vbr_off); // Constant Bitrate for universal DAW/NLE scrubbing compatibility
    lame_set_quality(lame, 2);   // High quality encoding
    lame_set_bWriteVbrTag(lame, 1);

    id3tag_init(lame);
    id3tag_set_title(lame, destinationMp3.getFileNameWithoutExtension().toRawUTF8());
    id3tag_set_comment(lame, "Recorded with KeyStudio");

    if (lame_init_params(lame) < 0)
    {
        cleanupLame();
        outError = "Failed to configure LAME MP3 encoder parameters.";
        return false;
    }

    if (destinationMp3.existsAsFile() && !destinationMp3.deleteFile())
    {
        cleanupLame();
        outError = "Cannot overwrite destination MP3 file: " + destinationMp3.getFullPathName();
        return false;
    }

    auto outStream = destinationMp3.createOutputStream();
    if (outStream == nullptr)
    {
        cleanupLame();
        outError = "Failed to create destination MP3 file: " + destinationMp3.getFullPathName();
        return false;
    }

    const int blockSize = 8192;
    const int mp3BufferSize = static_cast<int>(1.25 * blockSize + 7200);
    juce::AudioBuffer<float> readBuffer(2, blockSize);
    std::vector<unsigned char> mp3Buffer(static_cast<size_t>(mp3BufferSize));

    juce::int64 pos = 0;
    while (pos < totalSamples)
    {
        const int toRead = static_cast<int>(juce::jmin<juce::int64>(blockSize, totalSamples - pos));
        if (!reader->read(&readBuffer, 0, toRead, pos, true, true))
        {
            cleanupLame();
            outError = "Failed to read audio samples from session.";
            return false;
        }

        const float* left = readBuffer.getReadPointer(0);
        const float* right = readBuffer.getNumChannels() > 1
                                 ? readBuffer.getReadPointer(1)
                                 : left;

        const int bytesEncoded = lame_encode_buffer_ieee_float(
            lame, left, right, toRead, mp3Buffer.data(), mp3BufferSize);

        if (bytesEncoded < 0)
        {
            cleanupLame();
            outError = "LAME MP3 encoding error (code " + juce::String(bytesEncoded) + ").";
            return false;
        }

        if (bytesEncoded > 0 && !outStream->write(mp3Buffer.data(), static_cast<size_t>(bytesEncoded)))
        {
            cleanupLame();
            outError = "Disk write error during MP3 export.";
            return false;
        }

        pos += toRead;
        if (progressCb && totalSamples > 0)
            progressCb(static_cast<double>(pos) / static_cast<double>(totalSamples));
    }

    const int flushedBytes = lame_encode_flush(lame, mp3Buffer.data(), mp3BufferSize);
    if (flushedBytes < 0)
    {
        cleanupLame();
        outError = "LAME MP3 flush error.";
        return false;
    }

    if (flushedBytes > 0 && !outStream->write(mp3Buffer.data(), static_cast<size_t>(flushedBytes)))
    {
        cleanupLame();
        outError = "Disk write error while finalizing MP3.";
        return false;
    }

    outStream->flush();
    outStream.reset();
    cleanupLame();

    Logger::getInstance().info("Mp3Exporter",
        "Exported MP3: " + destinationMp3.getFullPathName()
        + " (" + juce::String(bitrateKbps) + " kbps CBR Stereo)");
    return true;
}

} // namespace KeyStudio
