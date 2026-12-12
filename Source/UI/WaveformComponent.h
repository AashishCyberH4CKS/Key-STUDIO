#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Audio/AudioMonitor.h"
#include "../Audio/AudioRecorder.h"

namespace KeyStudio
{

class WaveformComponent : public juce::Component
{
public:
    explicit WaveformComponent(AudioMonitor& monitor);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& event) override;

    void update(double recordedDurationSeconds,
                RecordingState recordingState,
                double sampleRate);

private:
    void drawChannelWaveform(juce::Graphics& g,
                             const juce::Rectangle<float>& bounds,
                             const juce::String& label,
                             bool isLeft,
                             const juce::Colour& waveColour);

    void drawLevelMeter(juce::Graphics& g,
                        const juce::Rectangle<float>& bounds,
                        float peak,
                        float rms,
                        bool clipping,
                        const juce::String& label);

    AudioMonitor& monitor_;
    std::vector<StereoWaveformPoint> snapshot_;
    double durationSeconds_ { 0.0 };
    RecordingState recordingState_ { RecordingState::Idle };
    double sampleRate_ { 44100.0 };
    juce::Rectangle<int> clipBadgeBounds_;
};

} // namespace KeyStudio
