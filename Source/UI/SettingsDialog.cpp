#include "SettingsDialog.h"
#include "KeyStudioLookAndFeel.h"

namespace KeyStudio
{

SettingsDialog::SettingsDialog(DeviceManager& deviceManager,
                               SettingsManager& settingsManager,
                               std::function<void()> onApplied,
                               std::function<void()> onCloseRequested)
    : deviceManager_(deviceManager),
      settingsManager_(settingsManager),
      onApplied_(std::move(onApplied)),
      onCloseRequested_(std::move(onCloseRequested))
{
    titleLabel_.setFont(juce::Font(18.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel_);

    const auto drivers = deviceManager_.getAvailableDriverTypes();
    const auto currentDriver = deviceManager_.getCurrentDriverType();
    for (int i = 0; i < static_cast<int>(drivers.size()); ++i)
    {
        driverCombo_.addItem(drivers[static_cast<size_t>(i)], i + 1);
        if (drivers[static_cast<size_t>(i)] == currentDriver)
            driverCombo_.setSelectedId(i + 1, juce::dontSendNotification);
    }
    addAndMakeVisible(driverLabel_);
    addAndMakeVisible(driverCombo_);

    sampleRateCombo_.addItem("44.1 kHz (CD Standard)", 44100);
    sampleRateCombo_.addItem("48.0 kHz (Studio / Video)", 48000);
    sampleRateCombo_.setSelectedId(
        static_cast<int>(settingsManager_.getSettings().sampleRate) == 48000 ? 48000 : 44100,
        juce::dontSendNotification);
    addAndMakeVisible(sampleRateLabel_);
    addAndMakeVisible(sampleRateCombo_);

    bitDepthCombo_.addItem("24-bit PCM", 24);
    bitDepthCombo_.addItem("16-bit PCM", 16);
    bitDepthCombo_.setSelectedId(settingsManager_.getSettings().bitDepth == 16 ? 16 : 24,
                                 juce::dontSendNotification);
    addAndMakeVisible(bitDepthLabel_);
    addAndMakeVisible(bitDepthCombo_);

    bufferSizeCombo_.addItem("256 samples (Low Latency)", 256);
    bufferSizeCombo_.addItem("512 samples (Balanced)", 512);
    bufferSizeCombo_.addItem("1024 samples (Maximum Stability)", 1024);
    const int bs = settingsManager_.getSettings().bufferSize;
    bufferSizeCombo_.setSelectedId((bs == 256 || bs == 1024) ? bs : 512, juce::dontSendNotification);
    addAndMakeVisible(bufferSizeLabel_);
    addAndMakeVisible(bufferSizeCombo_);

    requireMidiToggle_.setToggleState(settingsManager_.getSettings().requireMidiVerification,
                                      juce::dontSendNotification);
    requireMidiToggle_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    addAndMakeVisible(requireMidiToggle_);

    applyButton_.setColour(juce::TextButton::buttonColourId, Theme::accentViolet);
    applyButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    applyButton_.onClick = [this]() { applySettings(); };
    addAndMakeVisible(applyButton_);

    cancelButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    cancelButton_.onClick = [this]() {
        if (onCloseRequested_)
            onCloseRequested_();
    };
    addAndMakeVisible(cancelButton_);

    setSize(480, 320);
}

void SettingsDialog::applySettings()
{
    auto& s = settingsManager_.getSettings();
    const auto selectedDriver = driverCombo_.getText();
    const double selectedRate = static_cast<double>(sampleRateCombo_.getSelectedId());
    const int selectedBitDepth = bitDepthCombo_.getSelectedId();
    const int selectedBuffer = bufferSizeCombo_.getSelectedId();
    const bool requireMidi = requireMidiToggle_.getToggleState();

    const bool driverChanged = (selectedDriver != deviceManager_.getCurrentDriverType());
    const bool rateChanged = (std::abs(selectedRate - s.sampleRate) > 0.5);

    s.preferredDriverType = selectedDriver;
    s.sampleRate = selectedRate;
    s.bitDepth = selectedBitDepth;
    s.bufferSize = selectedBuffer;
    s.requireMidiVerification = requireMidi;
    settingsManager_.save();

    if (driverChanged)
        deviceManager_.setDriverType(selectedDriver);

    if (rateChanged)
        deviceManager_.setSampleRate(selectedRate);

    deviceManager_.refreshDevices(true);

    if (onApplied_)
        onApplied_();
    if (onCloseRequested_)
        onCloseRequested_();
}

void SettingsDialog::paint(juce::Graphics& g)
{
    g.fillAll(Theme::bgPanel);
    g.setColour(Theme::borderSubtle);
    g.drawRect(getLocalBounds(), 1);
}

void SettingsDialog::resized()
{
    auto area = getLocalBounds().reduced(22, 18);
    titleLabel_.setBounds(area.removeFromTop(28));
    area.removeFromTop(14);

    auto row = [&](juce::Label& lbl, juce::Component& ctrl) {
        auto r = area.removeFromTop(30);
        lbl.setBounds(r.removeFromLeft(155));
        ctrl.setBounds(r);
        area.removeFromTop(10);
    };

    row(driverLabel_, driverCombo_);
    row(sampleRateLabel_, sampleRateCombo_);
    row(bitDepthLabel_, bitDepthCombo_);
    row(bufferSizeLabel_, bufferSizeCombo_);

    area.removeFromTop(4);
    requireMidiToggle_.setBounds(area.removeFromTop(28));

    auto btnRow = getLocalBounds().reduced(22, 18).removeFromBottom(34);
    applyButton_.setBounds(btnRow.removeFromRight(140));
    btnRow.removeFromRight(10);
    cancelButton_.setBounds(btnRow.removeFromRight(100));
}

} // namespace KeyStudio
