#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Audio/AudioRecorder.h"
#include <functional>

namespace KeyStudio
{

class TransportButton : public juce::Button
{
public:
    enum class IconType { Record, Pause, Resume, Stop, Export };

    TransportButton(const juce::String& label, IconType icon, juce::Colour accentColour);

    void paintButton(juce::Graphics& g,
                       bool shouldDrawButtonAsHighlighted,
                       bool shouldDrawButtonAsDown) override;

private:
    IconType icon_;
    juce::Colour accentColour_;
};

class RecordingControls : public juce::Component
{
public:
    RecordingControls();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void updateState(bool readyToRecord,
                     RecordingState recordingState,
                     bool hasCompletedRecording,
                     juce::int64 droppedSamples,
                     const juce::String& errorText);

    void setRecordingName(const juce::String& name);
    juce::String getRecordingName() const;

    std::function<void()> onRecord;
    std::function<void()> onPause;
    std::function<void()> onResume;
    std::function<void()> onStop;
    std::function<void()> onExport;

private:
    TransportButton recordButton_;
    TransportButton pauseButton_;
    TransportButton resumeButton_;
    TransportButton stopButton_;
    TransportButton exportButton_;

    juce::Label nameLabel_ { {}, "Recording Name:" };
    juce::TextEditor nameEditor_;

    juce::String statusNote_ { "Connect keyboard MIDI and USB Audio to begin." };
    juce::Colour statusNoteColour_ { 0xFF94A3B8 };
};

} // namespace KeyStudio
