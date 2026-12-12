#include "ExportManager.h"
#include "WavExporter.h"
#include "Mp3Exporter.h"

namespace KeyStudio
{

std::vector<juce::File> ExportManager::getTargetFiles(const ExportOptions& options)
{
    std::vector<juce::File> targets;
    const auto cleanBase = juce::File::createLegalFileName(options.baseFilename.trim());

    if (options.format == ExportFormat::Wav || options.format == ExportFormat::Both)
        targets.push_back(options.destinationFolder.getChildFile(cleanBase + ".wav"));

    if (options.format == ExportFormat::Mp3 || options.format == ExportFormat::Both)
        targets.push_back(options.destinationFolder.getChildFile(cleanBase + ".mp3"));

    return targets;
}

bool ExportManager::anyTargetFileExists(const ExportOptions& options)
{
    for (const auto& f : getTargetFiles(options))
    {
        if (f.existsAsFile())
            return true;
    }
    return false;
}

juce::String ExportManager::generateUniqueFilename(const juce::File& folder,
                                                   const juce::String& basePrefix,
                                                   int startIndex)
{
    int idx = juce::jmax(1, startIndex);
    while (idx < 10000)
    {
        const auto candidate = basePrefix + juce::String(idx).paddedLeft('0', 3);
        if (!folder.getChildFile(candidate + ".wav").existsAsFile()
            && !folder.getChildFile(candidate + ".mp3").existsAsFile())
        {
            return candidate;
        }
        ++idx;
    }
    return basePrefix + "9999";
}

ExportResult ExportManager::exportRecording(const juce::File& sourceSessionWav,
                                            const ExportOptions& options,
                                            const ProgressCallback& progressCb)
{
    ExportResult result;

    if (!sourceSessionWav.existsAsFile())
    {
        result.errorMessage = "No recorded audio session is available to export.";
        return result;
    }

    if (options.baseFilename.trim().isEmpty())
    {
        result.errorMessage = "Please enter a valid filename.";
        return result;
    }

    if (!options.destinationFolder.exists() && !options.destinationFolder.createDirectory())
    {
        result.errorMessage = "Destination folder cannot be created: "
                              + options.destinationFolder.getFullPathName();
        return result;
    }

    if (!options.allowOverwrite && anyTargetFileExists(options))
    {
        result.errorMessage = "A file with that name already exists in the destination folder.";
        return result;
    }

    const auto cleanBase = juce::File::createLegalFileName(options.baseFilename.trim());
    const bool exportWav = (options.format == ExportFormat::Wav || options.format == ExportFormat::Both);
    const bool exportMp3 = (options.format == ExportFormat::Mp3 || options.format == ExportFormat::Both);

    if (exportWav)
    {
        const auto wavFile = options.destinationFolder.getChildFile(cleanBase + ".wav");
        juce::String err;
        auto wavProgress = [&](double p) {
            if (progressCb)
                progressCb(exportMp3 ? (p * 0.5) : p);
        };

        if (!WavExporter::exportToWav(sourceSessionWav, wavFile,
                                      options.wavBitDepth, options.wavSampleRate,
                                      err, wavProgress))
        {
            result.errorMessage = err;
            return result;
        }
        result.exportedFiles.push_back(wavFile);
    }

    if (exportMp3)
    {
        const auto mp3File = options.destinationFolder.getChildFile(cleanBase + ".mp3");
        juce::String err;
        auto mp3Progress = [&](double p) {
            if (progressCb)
                progressCb(exportWav ? (0.5 + p * 0.5) : p);
        };

        if (!Mp3Exporter::exportToMp3(sourceSessionWav, mp3File,
                                      options.mp3BitrateKbps, err, mp3Progress))
        {
            result.errorMessage = err;
            return result;
        }
        result.exportedFiles.push_back(mp3File);
    }

    if (progressCb)
        progressCb(1.0);

    result.success = true;
    return result;
}

} // namespace KeyStudio
