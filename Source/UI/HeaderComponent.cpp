#include "HeaderComponent.h"
#include "KeyStudioLookAndFeel.h"

namespace KeyStudio
{

HeaderComponent::HeaderComponent()
{
    settingsButton_.setColour(juce::TextButton::buttonColourId, Theme::bgElevated);
    settingsButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    settingsButton_.setTooltip("Configure audio driver, sample rate, bit depth, and MIDI verification");
    settingsButton_.onClick = [this]() {
        if (onSettingsClicked)
            onSettingsClicked();
    };
    addAndMakeVisible(settingsButton_);
}

void HeaderComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient hdrGrad(Theme::bgPanel.brighter(0.03f), 0.0f, 0.0f,
                                 Theme::bgPanel.darker(0.04f), 0.0f, bounds.getHeight(), false);
    g.setGradientFill(hdrGrad);
    g.fillRect(bounds);

    g.setColour(Theme::borderSubtle);
    g.drawHorizontalLine(getHeight() - 1, 0.0f, bounds.getWidth());

    // Musical keyboard + waveform emblem
    auto logoRect = juce::Rectangle<float>(16.0f, 12.0f, 38.0f, 38.0f);
    juce::ColourGradient grad(Theme::accentViolet, logoRect.getTopLeft(),
                              Theme::accentCyan, logoRect.getBottomRight(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(logoRect, 10.0f);
    g.setColour(juce::Colours::white.withAlpha(0.18f));
    g.drawRoundedRectangle(logoRect, 10.0f, 1.0f);

    g.setColour(juce::Colours::white.withAlpha(0.95f));
    const float kx = logoRect.getX() + 7.0f;
    const float ky = logoRect.getY() + 21.0f;
    for (int i = 0; i < 4; ++i)
        g.fillRoundedRectangle(kx + static_cast<float>(i) * 6.5f, ky, 4.5f, 10.0f, 1.2f);

    const float wx = logoRect.getX() + 8.0f;
    const float wy = logoRect.getY() + 14.0f;
    const float heights[4] = { 6.0f, 11.0f, 5.0f, 9.0f };
    for (int i = 0; i < 4; ++i)
        g.fillRoundedRectangle(wx + static_cast<float>(i) * 6.2f, wy - heights[i] * 0.5f,
                               3.2f, heights[i], 1.5f);

    // Brand Title & Subtitle
    g.setColour(Theme::textPrimary);
    g.setFont(juce::Font(18.5f, juce::Font::bold));
    g.drawText("KEYSTUDIO", 66, 10, 200, 22, juce::Justification::centredLeft);

    g.setColour(Theme::textSecondary);
    g.setFont(juce::Font(11.5f));
    g.drawText("USB MIDI-Verified Digital Keyboard Recorder", 66, 32, 290, 16, juce::Justification::centredLeft);

    // Format badge (sample rate / bit depth)
    const int fmtW = 148;
    const int pillW = 236;
    const int rightAnchor = getWidth() - settingsButton_.getWidth() - 26;
    auto pillRect = juce::Rectangle<float>(static_cast<float>(rightAnchor - pillW), 16.0f,
                                           static_cast<float>(pillW), 28.0f);
    auto fmtRect = juce::Rectangle<float>(pillRect.getX() - static_cast<float>(fmtW) - 10.0f, 17.0f,
                                          static_cast<float>(fmtW), 26.0f);

    g.setColour(Theme::bgRecessed);
    g.fillRoundedRectangle(fmtRect, 7.0f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(fmtRect, 7.0f, 1.0f);
    g.setColour(Theme::textSecondary);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText(formatBadgeText_, fmtRect, juce::Justification::centred);

    // Soothing status pill
    g.setColour(statusColour_.withAlpha(0.12f));
    g.fillRoundedRectangle(pillRect, 14.0f);
    g.setColour(statusColour_.withAlpha(0.60f));
    g.drawRoundedRectangle(pillRect, 14.0f, 1.0f);

    g.setColour(statusColour_.withAlpha(0.28f));
    g.fillEllipse(pillRect.getX() + 9.0f, pillRect.getCentreY() - 6.5f, 13.0f, 13.0f);
    g.setColour(statusColour_);
    g.fillEllipse(pillRect.getX() + 12.0f, pillRect.getCentreY() - 3.5f, 7.0f, 7.0f);

    g.setFont(juce::Font(11.5f, juce::Font::bold));
    g.drawText(statusLabelText_, pillRect.withTrimmedLeft(28).withTrimmedRight(10),
               juce::Justification::centredLeft, true);
}

void HeaderComponent::resized()
{
    settingsButton_.setBounds(getWidth() - 110, 15, 94, 32);
}

void HeaderComponent::updateStatus(const SystemDeviceStatus& deviceStatus, RecordingState recordingState)
{
    if (deviceStatus.audio.connected && deviceStatus.audio.sampleRate > 0.0)
    {
        formatBadgeText_ = juce::String(deviceStatus.audio.sampleRate / 1000.0, 1)
                           + " kHz  •  " + juce::String(deviceStatus.audio.bitDepth) + "-BIT";
    }
    else
    {
        formatBadgeText_ = "NO AUDIO STREAM";
    }

    if (recordingState == RecordingState::Recording)
    {
        statusLabelText_ = "RECORDING";
        statusColour_ = Theme::statusRed;
    }
    else if (recordingState == RecordingState::Paused)
    {
        statusLabelText_ = "PAUSED";
        statusColour_ = Theme::statusAmber;
    }
    else
    {
        statusLabelText_ = deviceStatus.statusText;
        switch (deviceStatus.readiness)
        {
            case ConnectionReadiness::ReadyToRecord:
                statusColour_ = Theme::statusGreen;
                break;
            case ConnectionReadiness::MidiOnly:
            case ConnectionReadiness::AudioOnly:
                statusColour_ = Theme::statusAmber;
                break;
            case ConnectionReadiness::Disconnected:
            case ConnectionReadiness::Error:
            default:
                statusColour_ = Theme::statusRed;
                break;
        }
    }
    repaint();
}

} // namespace KeyStudio
