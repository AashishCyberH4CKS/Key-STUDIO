#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <functional>

namespace KeyStudio
{

class WavExporter
{
public:
    using ProgressCallback = std::function<void(double progress0To1)>;

    static bool exportToWav(const juce::File& sourceSessionWav,
                            const juce::File& destinationWav,
                            int bitDepth,
                            double targetSampleRate,
                            juce::String& outError,
                            const ProgressCallback& progressCb = nullptr);
};

} // namespace KeyStudio
