#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_core/juce_core.h>
#include <functional>

namespace KeyStudio
{

class Mp3Exporter
{
public:
    using ProgressCallback = std::function<void(double progress0To1)>;

    static bool exportToMp3(const juce::File& sourceSessionWav,
                            const juce::File& destinationMp3,
                            int bitrateKbps,
                            juce::String& outError,
                            const ProgressCallback& progressCb = nullptr);
};

} // namespace KeyStudio
