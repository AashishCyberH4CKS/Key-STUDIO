#pragma once

#include <juce_core/juce_core.h>
#include <functional>
#include <vector>

namespace KeyStudio
{

enum class ExportFormat
{
    Wav,
    Mp3,
    Both
};

struct ExportOptions
{
    ExportFormat format { ExportFormat::Wav };
    int wavBitDepth { 24 };         // 16 or 24
    double wavSampleRate { 0.0 };   // 0 = match recorded sample rate, or 44100 / 48000
    int mp3BitrateKbps { 320 };     // 192, 256, 320
    juce::File destinationFolder;
    juce::String baseFilename;      // without extension
    bool allowOverwrite { false };
};

struct ExportResult
{
    bool success { false };
    std::vector<juce::File> exportedFiles;
    juce::String errorMessage;
};

class ExportManager
{
public:
    using ProgressCallback = std::function<void(double progress0To1)>;

    static std::vector<juce::File> getTargetFiles(const ExportOptions& options);
    static bool anyTargetFileExists(const ExportOptions& options);
    static juce::String generateUniqueFilename(const juce::File& folder,
                                               const juce::String& basePrefix,
                                               int startIndex = 1);

    static ExportResult exportRecording(const juce::File& sourceSessionWav,
                                        const ExportOptions& options,
                                        const ProgressCallback& progressCb = nullptr);
};

} // namespace KeyStudio
