#include "WaveformComponent.h"
#include "KeyStudioLookAndFeel.h"
#include <cmath>

namespace KeyStudio
{

namespace
{
    juce::String formatDuration(double seconds)
    {
        if (seconds < 0.0) seconds = 0.0;
        const int totalTenths = static_cast<int>(seconds * 10.0);
        const int tenths = totalTenths % 10;
        const int totalSecs = totalTenths / 10;
        const int secs = totalSecs % 60;
        const int mins = (totalSecs / 60) % 60;
        const int hours = totalSecs / 3600;

        return juce::String(hours).paddedLeft('0', 2) + ":"
               + juce::String(mins).paddedLeft('0', 2) + ":"
               + juce::String(secs).paddedLeft('0', 2) + "."
               + juce::String(tenths);
    }

    float gainToNormalizedMeter(float linearGain)
    {
        if (linearGain <= 0.00001f)
            return 0.0f;
        const float db = 20.0f * std::log10(linearGain);
        return juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
    }

    juce::String formatDb(float linearGain)
    {
        if (linearGain <= 0.00005f)
            return "-inf dB";
        const float db = 20.0f * std::log10(linearGain);
        return juce::String(db, 1) + " dB";
    }
}

WaveformComponent::WaveformComponent(AudioMonitor& monitor)
    : monitor_(monitor)
{
    snapshot_.reserve(AudioMonitor::kWaveformHistorySize);
}

void WaveformComponent::update(double recordedDurationSeconds,
                               RecordingState recordingState,
                               double sampleRate)
{
    durationSeconds_ = recordedDurationSeconds;
    recordingState_ = recordingState;
    sampleRate_ = sampleRate;
    monitor_.getWaveformSnapshot(snapshot_);
    repaint();
}

void WaveformComponent::mouseDown(const juce::MouseEvent& event)
{
    if (clipBadgeBounds_.contains(event.getPosition()))
    {
        monitor_.resetClipIndicators();
        repaint();
    }
}

void WaveformComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour(Theme::bgPanel);
    g.fillRoundedRectangle(bounds, 10.0f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(bounds, 10.0f, 1.0f);

    auto inner = bounds.reduced(14.0f);

    // Top studio LCD timecode & status bar
    auto topBar = inner.removeFromTop(48.0f);

    auto lcdBox = topBar.removeFromLeft(236.0f).reduced(0.0f, 2.0f);
    g.setColour(Theme::bgRecessed);
    g.fillRoundedRectangle(lcdBox, 8.0f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(lcdBox, 8.0f, 1.0f);

    juce::Colour recDotCol = Theme::textMuted;
    if (recordingState_ == RecordingState::Recording) recDotCol = Theme::statusRed;
    else if (recordingState_ == RecordingState::Paused) recDotCol = Theme::statusAmber;
    else if (monitor_.isSignalPresent()) recDotCol = Theme::statusGreen;

    g.setColour(recDotCol.withAlpha(0.28f));
    g.fillEllipse(lcdBox.getX() + 9.0f, lcdBox.getCentreY() - 6.5f, 13.0f, 13.0f);
    g.setColour(recDotCol);
    g.fillEllipse(lcdBox.getX() + 12.0f, lcdBox.getCentreY() - 3.5f, 7.0f, 7.0f);

    g.setColour(Theme::textPrimary);
    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 25.5f, juce::Font::bold));
    g.drawText(formatDuration(durationSeconds_), lcdBox.withTrimmedLeft(28.0f).withTrimmedRight(10.0f),
               juce::Justification::centredLeft);

    const bool anyClip = monitor_.isClippingLeft() || monitor_.isClippingRight();
    auto clipRect = topBar.removeFromRight(120.0f).reduced(0.0f, 9.0f);
    clipBadgeBounds_ = clipRect.toNearestInt();

    g.setColour(anyClip ? Theme::statusRed.withAlpha(0.22f) : Theme::bgRecessed);
    g.fillRoundedRectangle(clipRect, 7.0f);
    g.setColour(anyClip ? Theme::statusRed : Theme::borderSubtle);
    g.drawRoundedRectangle(clipRect, 7.0f, 1.0f);
    g.setColour(anyClip ? Theme::statusRed : Theme::textMuted);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText(anyClip ? "CLIP! (Reset)" : "NO CLIP", clipRect, juce::Justification::centred);

    topBar.removeFromLeft(16.0f);
    g.setColour(monitor_.isSignalPresent() ? Theme::accentCyan : Theme::textSecondary);
    g.setFont(juce::Font(12.0f, juce::Font::bold));
    const juce::String signalText = monitor_.isSignalPresent()
                                        ? "LIVE KEYBOARD SIGNAL"
                                        : "MONITORING STANDBY";
    g.drawText(signalText + "   •   " + juce::String(sampleRate_ / 1000.0, 1) + " kHz Stereo",
               topBar, juce::Justification::centredLeft, true);

    inner.removeFromTop(10.0f);

    // Right side segmented stereo meters + dB scale
    auto meterSection = inner.removeFromRight(106.0f);
    inner.removeFromRight(12.0f);

    auto scaleCol = meterSection.removeFromLeft(26.0f).withTrimmedBottom(20.0f);
    g.setColour(Theme::textMuted);
    g.setFont(juce::Font(9.5f));
    const char* dbMarks[] = { "0", "-6", "-12", "-24", "-48" };
    const float dbPos[]   = { 0.0f, 0.10f, 0.20f, 0.40f, 0.80f };
    for (int i = 0; i < 5; ++i)
    {
        const float y = scaleCol.getY() + scaleCol.getHeight() * dbPos[i];
        g.drawText(dbMarks[i], static_cast<int>(scaleCol.getX()), static_cast<int>(y) - 6,
                   24, 12, juce::Justification::centredRight);
    }

    const float halfMeterW = (meterSection.getWidth() - 6.0f) * 0.5f;
    drawLevelMeter(g, meterSection.removeFromLeft(halfMeterW),
                   monitor_.getPeakLeft(), monitor_.getRmsLeft(), monitor_.isClippingLeft(), "L");
    meterSection.removeFromLeft(6.0f);
    drawLevelMeter(g, meterSection,
                   monitor_.getPeakRight(), monitor_.getRmsRight(), monitor_.isClippingRight(), "R");

    // Dual stereo waveform lanes
    const float waveGap = 10.0f;
    const float laneH = (inner.getHeight() - waveGap) * 0.5f;
    auto leftLane = inner.removeFromTop(laneH);
    inner.removeFromTop(waveGap);
    auto rightLane = inner;

    drawChannelWaveform(g, leftLane, "LEFT CH  •  " + formatDb(monitor_.getPeakLeft()),
                        true, Theme::accentViolet);
    drawChannelWaveform(g, rightLane, "RIGHT CH  •  " + formatDb(monitor_.getPeakRight()),
                        false, Theme::accentCyan);
}

void WaveformComponent::drawChannelWaveform(juce::Graphics& g,
                                            const juce::Rectangle<float>& bounds,
                                            const juce::String& label,
                                            bool isLeft,
                                            const juce::Colour& waveColour)
{
    g.setColour(Theme::bgRecessed);
    g.fillRoundedRectangle(bounds, 8.0f);
    g.setColour(Theme::borderSubtle);
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);

    const float midY = bounds.getCentreY();
    const float halfH = (bounds.getHeight() - 12.0f) * 0.5f;

    // Subtle studio gridlines
    g.setColour(Theme::borderSubtle.withAlpha(0.28f));
    for (int i = 1; i < 8; ++i)
    {
        const float gx = bounds.getX() + (bounds.getWidth() * static_cast<float>(i)) / 8.0f;
        g.drawVerticalLine(static_cast<int>(gx), bounds.getY() + 2.0f, bounds.getBottom() - 2.0f);
    }
    g.drawHorizontalLine(static_cast<int>(midY - halfH * 0.5f), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);
    g.drawHorizontalLine(static_cast<int>(midY + halfH * 0.5f), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);

    g.setColour(Theme::borderHighlight.withAlpha(0.45f));
    g.drawHorizontalLine(static_cast<int>(midY), bounds.getX() + 2.0f, bounds.getRight() - 2.0f);

    if (!snapshot_.empty())
    {
        const int w = juce::jmax(1, static_cast<int>(bounds.getWidth()) - 4);
        const size_t n = snapshot_.size();

        juce::Path fillPath;
        fillPath.preallocateSpace(w * 2 + 4);

        for (int px = 0; px < w; ++px)
        {
            const size_t idx = (static_cast<size_t>(px) * n) / static_cast<size_t>(w);
            const auto& pt = snapshot_[idx];
            const float maxV = juce::jlimit(-1.0f, 1.0f, isLeft ? pt.maxL : pt.maxR);
            const float x = bounds.getX() + 2.0f + static_cast<float>(px);
            const float yTop = midY - maxV * halfH;
            if (px == 0)
                fillPath.startNewSubPath(x, yTop);
            else
                fillPath.lineTo(x, yTop);
        }

        for (int px = w - 1; px >= 0; --px)
        {
            const size_t idx = (static_cast<size_t>(px) * n) / static_cast<size_t>(w);
            const auto& pt = snapshot_[idx];
            const float minV = juce::jlimit(-1.0f, 1.0f, isLeft ? pt.minL : pt.minR);
            const float x = bounds.getX() + 2.0f + static_cast<float>(px);
            const float yBot = midY - minV * halfH;
            fillPath.lineTo(x, yBot);
        }
        fillPath.closeSubPath();

        juce::ColourGradient waveGrad(waveColour.withAlpha(0.45f), bounds.getTopLeft(),
                                      waveColour.withAlpha(0.14f), bounds.getBottomLeft(), false);
        g.setGradientFill(waveGrad);
        g.fillPath(fillPath);

        g.setColour(waveColour.brighter(0.22f));
        g.strokePath(fillPath, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));
    }

    auto badge = juce::Rectangle<float>(bounds.getX() + 8.0f, bounds.getY() + 6.0f, 160.0f, 18.0f);
    g.setColour(Theme::bgDark.withAlpha(0.75f));
    g.fillRoundedRectangle(badge, 5.0f);
    g.setColour(waveColour.brighter(0.28f));
    g.setFont(juce::Font(10.5f, juce::Font::bold));
    g.drawText(label, badge.reduced(7.0f, 0.0f), juce::Justification::centredLeft);
}

void WaveformComponent::drawLevelMeter(juce::Graphics& g,
                                       const juce::Rectangle<float>& bounds,
                                       float peak,
                                       float rms,
                                       bool clipping,
                                       const juce::String& label)
{
    auto area = bounds;
    auto labelRect = area.removeFromBottom(20.0f);

    g.setColour(Theme::textSecondary);
    g.setFont(juce::Font(11.0f, juce::Font::bold));
    g.drawText(label, labelRect, juce::Justification::centred);

    g.setColour(Theme::bgRecessed);
    g.fillRoundedRectangle(area, 6.0f);
    g.setColour(clipping ? Theme::statusRed : Theme::borderSubtle);
    g.drawRoundedRectangle(area, 6.0f, 1.0f);

    const float normRms = gainToNormalizedMeter(rms);
    const float normPeak = gainToNormalizedMeter(peak);

    auto meterInner = area.reduced(4.0f);
    const int numSegments = 20;
    const float segGap = 2.5f;
    const float segH = (meterInner.getHeight() - segGap * (numSegments - 1)) / numSegments;

    for (int s = 0; s < numSegments; ++s)
    {
        const float frac = static_cast<float>(s + 1) / static_cast<float>(numSegments);
        const float y = meterInner.getBottom() - static_cast<float>(s + 1) * segH - static_cast<float>(s) * segGap;
        auto segRect = juce::Rectangle<float>(meterInner.getX(), y, meterInner.getWidth(), segH);

        juce::Colour segCol = Theme::statusGreen;
        if (frac > 0.88f) segCol = Theme::statusRed;
        else if (frac > 0.70f) segCol = Theme::statusAmber;

        const bool lit = (frac <= normRms + 0.02f);
        g.setColour(lit ? segCol : segCol.withAlpha(0.11f));
        g.fillRoundedRectangle(segRect, 2.0f);
    }

    if (normPeak > 0.01f)
    {
        const float peakY = meterInner.getBottom() - meterInner.getHeight() * normPeak;
        g.setColour(clipping ? Theme::statusRed : juce::Colours::white.withAlpha(0.9f));
        g.fillRect(meterInner.getX(), peakY - 1.0f, meterInner.getWidth(), 2.0f);
    }
}

} // namespace KeyStudio
