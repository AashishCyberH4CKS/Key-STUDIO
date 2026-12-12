#include "RecordingControls.h"
#include "KeyStudioLookAndFeel.h"

namespace KeyStudio
{

TransportButton::TransportButton(const juce::String& label, IconType icon, juce::Colour accentColour)
    : juce::Button(label),
      icon_(icon),
      accentColour_(accentColour)
{
}

void TransportButton::paintButton(juce::Graphics& g,
                                  bool shouldDrawButtonAsHighlighted,
                                  bool shouldDrawButtonAsDown)
{
    auto bounds = getLocalBounds().toFloat().reduced(0.5f);
    const bool enabled = isEnabled();

    juce::Colour bg = enabled ? accentColour_ : Theme::bgRecessed;
    if (enabled && shouldDrawButtonAsDown) bg = bg.darker(0.22f);
    else if (enabled && shouldDrawButtonAsHighlighted) bg = bg.brighter(0.14f);

    juce::ColourGradient grad(bg.brighter(0.08f), bounds.getTopLeft(),
                              bg.darker(0.14f), bounds.getBottomLeft(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 8.0f);

    if (enabled)
    {
        g.setColour(juce::Colours::white.withAlpha(shouldDrawButtonAsHighlighted ? 0.14f : 0.07f));
        g.drawHorizontalLine(static_cast<int>(bounds.getY() + 1.0f),
                               bounds.getX() + 7.0f, bounds.getRight() - 7.0f);
    }

    g.setColour(enabled ? (shouldDrawButtonAsHighlighted ? Theme::borderHighlight : Theme::borderSubtle)
                        : Theme::borderSubtle.withAlpha(0.35f));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    const auto fg = enabled ? juce::Colours::white : Theme::textMuted;
    g.setColour(fg);

    const juce::Font font(12.5f, juce::Font::bold);
    g.setFont(font);
    const float textW = font.getStringWidthFloat(getButtonText());
    const float iconSize = 12.0f;
    const float gap = 8.0f;
    const float totalW = iconSize + gap + textW;
    const float startX = bounds.getCentreX() - totalW * 0.5f;
    const float cy = bounds.getCentreY();

    switch (icon_)
    {
        case IconType::Record:
        {
            g.fillEllipse(startX + 1.0f, cy - 5.0f, 10.0f, 10.0f);
            break;
        }
        case IconType::Stop:
        {
            g.fillRoundedRectangle(startX + 1.5f, cy - 4.5f, 9.0f, 9.0f, 1.5f);
            break;
        }
        case IconType::Restart:
        {
            // Circular rewind/restart arrow
            juce::Path arc;
            arc.addCentredArc(startX + 6.0f, cy, 4.8f, 4.8f, 0.0f,
                              0.4f, juce::MathConstants<float>::twoPi - 0.5f, true);
            g.strokePath(arc, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
            juce::Path head;
            head.addTriangle(startX + 1.0f, cy - 4.5f,
                             startX + 5.5f, cy - 5.5f,
                             startX + 2.5f, cy - 1.0f);
            g.fillPath(head);
            break;
        }
        case IconType::Export:
        {
            juce::Path arrow;
            arrow.startNewSubPath(startX + 6.0f, cy - 5.0f);
            arrow.lineTo(startX + 6.0f, cy + 2.5f);
            g.strokePath(arrow, juce::PathStrokeType(1.8f));
            juce::Path head;
            head.addTriangle(startX + 2.5f, cy, startX + 9.5f, cy, startX + 6.0f, cy + 4.5f);
            g.fillPath(head);
            g.fillRect(startX + 1.5f, cy + 5.5f, 9.0f, 1.8f);
            break;
        }
    }

    g.drawText(getButtonText(),
               juce::Rectangle<float>(startX + iconSize + gap, bounds.getY(), textW + 4.0f, bounds.getHeight()),
               juce::Justification::centredLeft, false);
}

RecordingControls::RecordingControls()
    : recordButton_("RECORD", TransportButton::IconType::Record, Theme::statusRed.darker(0.18f)),
      stopButton_("STOP", TransportButton::IconType::Stop, Theme::bgElevated),
      restartButton_("RESTART", TransportButton::IconType::Restart, Theme::statusAmber.darker(0.28f)),
      exportButton_("EXPORT WAV / MP3", TransportButton::IconType::Export, Theme::accentViolet)
{
    recordButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    recordButton_.setTooltip("Start recording digital stereo audio from your keyboard");
    recordButton_.onClick = [this]() { if (onRecord) onRecord(); };
    addAndMakeVisible(recordButton_);

    stopButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    stopButton_.setTooltip("Stop and finalize the current recording");
    stopButton_.onClick = [this]() { if (onStop) onStop(); };
    addAndMakeVisible(stopButton_);

    restartButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    restartButton_.setTooltip("Discard current take and restart recording from 00:00:00.0");
    restartButton_.onClick = [this]() { if (onRestart) onRestart(); };
    addAndMakeVisible(restartButton_);

    exportButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    exportButton_.setTooltip("Export your completed recording as WAV or MP3");
    exportButton_.onClick = [this]() { if (onExport) onExport(); };
    addAndMakeVisible(exportButton_);

    nameLabel_.setColour(juce::Label::textColourId, Theme::textSecondary);
    nameLabel_.setFont(juce::Font(12.0f, juce::Font::bold));
    addAndMakeVisible(nameLabel_);

    nameEditor_.setTextToShowWhenEmpty("Enter recording name before saving...", Theme::textMuted);
    nameEditor_.setTooltip("Rename your recording here before clicking Export");
    nameEditor_.setFont(juce::Font(13.0f));
    addAndMakeVisible(nameEditor_);
}

void RecordingControls::setRecordingName(const juce::String& name)
{
    nameEditor_.setText(name, juce::dontSendNotification);
}

juce::String RecordingControls::getRecordingName() const
{
    return nameEditor_.getText().trim();
}

void RecordingControls::updateState(bool readyToRecord,
                                    RecordingState recordingState,
                                    bool hasCompletedRecording,
                                    juce::int64 droppedSamples,
                                    const juce::String& errorText)
{
    const bool isRecording = (recordingState == RecordingState::Recording);
    const bool isPaused = (recordingState == RecordingState::Paused);
    const bool isActive = isRecording || isPaused;

    recordButton_.setEnabled(readyToRecord && !isActive);
    stopButton_.setEnabled(isActive);
    restartButton_.setEnabled(readyToRecord && (isActive || hasCompletedRecording));
    exportButton_.setEnabled(!isActive && hasCompletedRecording);

    if (errorText.isNotEmpty())
    {
        statusNote_ = errorText;
        statusNoteColour_ = Theme::statusRed;
    }
    else if (droppedSamples > 0)
    {
        statusNote_ = "WARNING: Audio buffer overflow detected (" + juce::String(droppedSamples) + " samples dropped).";
        statusNoteColour_ = Theme::statusAmber;
    }
    else if (isRecording)
    {
        statusNote_ = "Recording digital stereo audio... Click STOP to finish or RESTART to redo from 00:00.";
        statusNoteColour_ = Theme::statusRed;
    }
    else if (hasCompletedRecording)
    {
        statusNote_ = "Recording finalized. Click EXPORT WAV / MP3 to save, or RESTART to record a new take.";
        statusNoteColour_ = Theme::statusGreen;
    }
    else if (readyToRecord)
    {
        statusNote_ = "Keyboard verified. Click RECORD to capture original digital audio.";
        statusNoteColour_ = Theme::statusGreen;
    }
    else
    {
        statusNote_ = "Waiting for verified keyboard USB MIDI and USB Audio connection.";
        statusNoteColour_ = Theme::textSecondary;
    }

    repaint();
}

void RecordingControls::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(Theme::bgPanel);
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(bounds, 10.0f, 1.0f);

    auto noteArea = bounds.reduced(16.0f, 8.0f).removeFromBottom(18.0f);
    g.setColour(statusNoteColour_);
    g.setFont(juce::Font(12.0f));
    g.drawText(statusNote_, noteArea, juce::Justification::centredLeft, true);
}

void RecordingControls::resized()
{
    auto area = getLocalBounds().reduced(16, 10);
    area.removeFromBottom(22); // status note

    auto nameRow = area.removeFromBottom(28);
    nameLabel_.setBounds(nameRow.removeFromLeft(118));
    nameEditor_.setBounds(nameRow);

    area.removeFromBottom(10);

    const int gap = 10;
    const int btnW = (area.getWidth() - gap * 3) / 4;
    recordButton_.setBounds(area.removeFromLeft(btnW));
    area.removeFromLeft(gap);
    stopButton_.setBounds(area.removeFromLeft(btnW));
    area.removeFromLeft(gap);
    restartButton_.setBounds(area.removeFromLeft(btnW));
    area.removeFromLeft(gap);
    exportButton_.setBounds(area.removeFromLeft(btnW));
}

} // namespace KeyStudio
