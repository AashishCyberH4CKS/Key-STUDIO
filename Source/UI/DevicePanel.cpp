#include "DevicePanel.h"
#include "KeyStudioLookAndFeel.h"

namespace KeyStudio
{

DevicePanel::DevicePanel(DeviceManager& deviceManager)
    : deviceManager_(deviceManager)
{
    midiSelector_.setTextWhenNoChoicesAvailable("No MIDI Input Devices Found");
    midiSelector_.setTextWhenNothingSelected("Select MIDI Device...");
    midiSelector_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    midiSelector_.onChange = [this]() {
        if (updatingCombos_) return;
        const int idx = midiSelector_.getSelectedItemIndex();
        if (idx >= 0 && idx < static_cast<int>(midiDevices_.size()))
            deviceManager_.selectMidiInputDevice(midiDevices_[static_cast<size_t>(idx)].identifier);
    };
    addAndMakeVisible(midiSelector_);

    audioSelector_.setTextWhenNoChoicesAvailable("No Keyboard USB Audio Found");
    audioSelector_.setTextWhenNothingSelected("Select USB Audio Input...");
    audioSelector_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    audioSelector_.onChange = [this]() {
        if (updatingCombos_) return;
        const int idx = audioSelector_.getSelectedItemIndex();
        if (idx >= 0 && idx < static_cast<int>(audioCandidates_.size()))
        {
            const auto& cand = audioCandidates_[static_cast<size_t>(idx)];
            if (!cand.isBlockedBuiltIn)
                deviceManager_.selectAudioInputDevice(cand.name);
        }
    };
    addAndMakeVisible(audioSelector_);

    refreshButton_.setColour(juce::TextButton::buttonColourId, Theme::accentViolet.darker(0.1f));
    refreshButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    refreshButton_.setTooltip("Rescan USB MIDI and USB Audio devices");
    refreshButton_.onClick = [this]() {
        deviceManager_.refreshDevices(true);
    };
    addAndMakeVisible(refreshButton_);

    populateDeviceLists();
}

void DevicePanel::populateDeviceLists()
{
    updatingCombos_ = true;

    midiDevices_ = deviceManager_.getAvailableMidiInputs();
    midiSelector_.clear(juce::dontSendNotification);
    int selectedMidiIdx = -1;
    for (int i = 0; i < static_cast<int>(midiDevices_.size()); ++i)
    {
        const auto& d = midiDevices_[static_cast<size_t>(i)];
        midiSelector_.addItem(d.name, i + 1);
        if (currentStatus_.midi.connected && d.identifier == currentStatus_.midi.identifier)
            selectedMidiIdx = i;
    }
    if (selectedMidiIdx >= 0)
        midiSelector_.setSelectedItemIndex(selectedMidiIdx, juce::dontSendNotification);

    audioCandidates_ = deviceManager_.getAvailableAudioInputs();
    audioSelector_.clear(juce::dontSendNotification);
    int selectedAudioIdx = -1;
    for (int i = 0; i < static_cast<int>(audioCandidates_.size()); ++i)
    {
        const auto& c = audioCandidates_[static_cast<size_t>(i)];
        juce::String label = c.name;
        if (c.isBlockedBuiltIn)
            label += "  [Blocked: Built-in Mic]";
        else if (c.isKeyboardDevice)
            label += "  [Keyboard USB]";

        audioSelector_.addItem(label, i + 1);
        audioSelector_.setItemEnabled(i + 1, !c.isBlockedBuiltIn);

        if (currentStatus_.audio.connected && c.name == currentStatus_.audio.deviceName)
            selectedAudioIdx = i;
    }
    if (selectedAudioIdx >= 0)
        audioSelector_.setSelectedItemIndex(selectedAudioIdx, juce::dontSendNotification);

    updatingCombos_ = false;
}

void DevicePanel::refreshDisplay(const SystemDeviceStatus& status, bool midiActivity)
{
    currentStatus_ = status;
    midiActivityActive_ = midiActivity;
    populateDeviceLists();
    repaint();
}

void DevicePanel::setControlsEnabled(bool enabled)
{
    midiSelector_.setEnabled(enabled);
    audioSelector_.setEnabled(enabled);
    refreshButton_.setEnabled(enabled);
}

void DevicePanel::paint(juce::Graphics& g)
{
    auto area = getLocalBounds();
    const int gap = 12;
    const int bottomBannerH = 34;
    auto cardsArea = area.withTrimmedBottom(bottomBannerH + 8);
    const int cardW = (cardsArea.getWidth() - gap) / 2;

    auto midiCard = cardsArea.removeFromLeft(cardW).toFloat();
    cardsArea.removeFromLeft(gap);
    auto audioCard = cardsArea.toFloat();

    auto drawRackCard = [&](const juce::Rectangle<float>& r, const juce::String& title, bool connected)
    {
        g.setColour(Theme::bgPanel);
        g.fillRoundedRectangle(r, 10.0f);

        const auto accent = connected ? Theme::statusGreen : Theme::statusRed;
        g.setColour(accent.withAlpha(connected ? 0.65f : 0.40f));
        g.fillRoundedRectangle(r.getX() + 1.0f, r.getY() + 1.0f, r.getWidth() - 2.0f, 3.0f, 2.0f);

        g.setColour(connected ? Theme::statusGreen.withAlpha(0.32f) : Theme::borderSubtle);
        g.drawRoundedRectangle(r, 10.0f, 1.0f);

        g.setColour(Theme::textSecondary);
        g.setFont(juce::Font(11.0f, juce::Font::bold));
        g.drawText(title, r.reduced(14, 11).removeFromTop(18), juce::Justification::centredLeft);

        const auto badgeText = connected ? "CONNECTED" : "DISCONNECTED";
        auto badge = juce::Rectangle<float>(r.getRight() - 114.0f, r.getY() + 10.0f, 100.0f, 20.0f);
        g.setColour(accent.withAlpha(0.13f));
        g.fillRoundedRectangle(badge, 10.0f);
        g.setColour(accent);
        g.setFont(juce::Font(10.0f, juce::Font::bold));
        g.drawText(badgeText, badge, juce::Justification::centred);
    };

    drawRackCard(midiCard, "MIDI INPUT  •  VERIFICATION", currentStatus_.midi.connected);

    // Soft glowing MIDI IN Activity LED
    const float ledX = midiCard.getRight() - 134.0f;
    const float ledY = midiCard.getY() + 15.0f;
    if (midiActivityActive_)
    {
        g.setColour(Theme::accentCyan.withAlpha(0.30f));
        g.fillEllipse(ledX - 3.0f, ledY - 3.0f, 16.0f, 16.0f);
    }
    g.setColour(midiActivityActive_ ? Theme::accentCyan : Theme::bgRecessed);
    g.fillEllipse(ledX, ledY, 10.0f, 10.0f);
    g.setColour(midiActivityActive_ ? Theme::accentCyan : Theme::borderSubtle);
    g.drawEllipse(ledX, ledY, 10.0f, 10.0f, 1.0f);

    g.setColour(Theme::textSecondary);
    g.setFont(juce::Font(11.5f));
    const juce::String midiAvail = currentStatus_.midi.available ? "Port Ready" : "Not Detected";
    const juce::String midiLine = "Status: " + midiAvail + "   •   Device: " + currentStatus_.midi.deviceName;
    g.drawText(midiLine, midiCard.reduced(14, 0).withTrimmedTop(75).removeFromTop(20),
               juce::Justification::centredLeft, true);

    drawRackCard(audioCard, "USB AUDIO INPUT  •  DIGITAL CAPTURE", currentStatus_.audio.connected);

    g.setColour(Theme::textSecondary);
    g.setFont(juce::Font(11.5f));
    juce::String audioInfo;
    if (currentStatus_.audio.connected)
    {
        audioInfo = juce::String(currentStatus_.audio.inputChannels) + " Ch Stereo   •   "
                    + currentStatus_.audio.formatDescription;
    }
    else
    {
        audioInfo = currentStatus_.audio.available
                        ? "Available — select keyboard USB Audio above"
                        : "Digital keyboard USB Audio input not available";
    }
    g.drawText(audioInfo, audioCard.reduced(14, 0).withTrimmedTop(75).removeFromTop(20),
               juce::Justification::centredLeft, true);

    // Diagnostic Strip
    auto banner = area.removeFromBottom(bottomBannerH).toFloat();
    juce::Colour bannerCol = Theme::statusRed;
    if (currentStatus_.readiness == ConnectionReadiness::ReadyToRecord)
        bannerCol = Theme::statusGreen;
    else if (currentStatus_.readiness == ConnectionReadiness::MidiOnly
             || currentStatus_.readiness == ConnectionReadiness::AudioOnly)
        bannerCol = Theme::statusAmber;

    g.setColour(bannerCol.withAlpha(0.08f));
    g.fillRoundedRectangle(banner, 8.0f);
    g.setColour(bannerCol.withAlpha(0.34f));
    g.drawRoundedRectangle(banner, 8.0f, 1.0f);

    g.setColour(Theme::textPrimary);
    g.setFont(juce::Font(12.0f));
    g.drawText(currentStatus_.detailMessage,
               banner.reduced(14, 0).withTrimmedRight(148),
               juce::Justification::centredLeft, true);
}

void DevicePanel::resized()
{
    auto area = getLocalBounds();
    const int gap = 12;
    const int bottomBannerH = 34;

    auto bannerArea = area.removeFromBottom(bottomBannerH);
    refreshButton_.setBounds(bannerArea.removeFromRight(140).reduced(2, 2));

    auto cardsArea = area.withTrimmedBottom(8);
    const int cardW = (cardsArea.getWidth() - gap) / 2;

    auto midiCard = cardsArea.removeFromLeft(cardW);
    cardsArea.removeFromLeft(gap);
    auto audioCard = cardsArea;

    midiSelector_.setBounds(midiCard.getX() + 14, midiCard.getY() + 38, midiCard.getWidth() - 28, 30);
    audioSelector_.setBounds(audioCard.getX() + 14, audioCard.getY() + 38, audioCard.getWidth() - 28, 30);
}

} // namespace KeyStudio
