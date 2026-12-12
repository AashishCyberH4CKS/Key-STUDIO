#include "MainComponent.h"
#include "UI/ExportDialog.h"
#include "UI/SettingsDialog.h"
#include "Export/ExportManager.h"
#include "Utilities/Logger.h"

namespace KeyStudio
{

MainComponent::MainComponent()
    : deviceManager_(settingsManager_),
      audioEngine_(deviceManager_, settingsManager_),
      devicePanel_(deviceManager_),
      waveform_(audioEngine_.getMonitor())
{
    setLookAndFeel(&lookAndFeel_);

    auto logDir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                      .getChildFile("KeyStudio")
                      .getChildFile("Logs");
    Logger::getInstance().initialise(logDir);
    settingsManager_.load();

    addAndMakeVisible(header_);
    addAndMakeVisible(devicePanel_);
    addAndMakeVisible(waveform_);
    addAndMakeVisible(controls_);

    const juce::File defaultExportDir(settingsManager_.getSettings().defaultExportFolder);
    controls_.setRecordingName(ExportManager::generateUniqueFilename(
        defaultExportDir, "KeyStudio_Recording_", settingsManager_.getSettings().recordingCounter));

    header_.onSettingsClicked = [this]() { openSettingsDialog(); };

    controls_.onRecord = [this]() {
        transientError_.clear();
        if (!audioEngine_.startRecording())
            transientError_ = audioEngine_.getLastError();
        refreshUIState();
    };

    controls_.onPause = [this]() {
        audioEngine_.pauseRecording();
        refreshUIState();
    };

    controls_.onResume = [this]() {
        transientError_.clear();
        if (!audioEngine_.resumeRecording())
            transientError_ = audioEngine_.getLastError();
        refreshUIState();
    };

    controls_.onStop = [this]() {
        audioEngine_.stopRecording();
        refreshUIState();
    };

    controls_.onExport = [this]() {
        openExportDialog();
    };

    deviceManager_.setStatusChangedCallback([this](const SystemDeviceStatus&) {
        juce::Component::SafePointer<MainComponent> safeThis(this);
        juce::MessageManager::callAsync([safeThis]() {
            if (safeThis != nullptr)
                safeThis->refreshUIState();
        });
    });

    deviceManager_.setDisconnectionCallback([this](const juce::String& reason) {
        juce::Component::SafePointer<MainComponent> safeThis(this);
        juce::MessageManager::callAsync([safeThis, reason]() {
            if (safeThis == nullptr)
                return;

            safeThis->audioEngine_.handleUnexpectedDisconnection(reason);
            safeThis->transientError_ = reason;
            safeThis->refreshUIState();

            juce::AlertWindow::showMessageBoxAsync(
                juce::MessageBoxIconType::WarningIcon,
                "USB Keyboard Disconnected",
                reason + "\n\nAny audio recorded so far has been safely preserved.");
        });
    });

    audioEngine_.initialise();
    deviceManager_.initialise();

    refreshUIState();
    checkCrashRecovery();

    startTimerHz(30);
    setSize(980, 680);
}

MainComponent::~MainComponent()
{
    stopTimer();
    activeModalWindow_.reset();
    deviceManager_.setStatusChangedCallback(nullptr);
    deviceManager_.setDisconnectionCallback(nullptr);
    audioEngine_.shutdown();
    deviceManager_.shutdown();
    setLookAndFeel(nullptr);
}

bool MainComponent::hasActiveRecording() const
{
    const auto s = audioEngine_.getRecordingState();
    return s == RecordingState::Recording || s == RecordingState::Paused;
}

void MainComponent::finalizeRecordingBeforeExit()
{
    if (hasActiveRecording())
        audioEngine_.stopRecording();
}

void MainComponent::timerCallback()
{
    audioEngine_.getMonitor().decayMeters(0.88f);

    const auto status = deviceManager_.getStatus();
    const double sr = status.audio.sampleRate > 0.0 ? status.audio.sampleRate
                                                    : settingsManager_.getSettings().sampleRate;
    waveform_.update(audioEngine_.getRecordedDurationSeconds(),
                     audioEngine_.getRecordingState(),
                     sr);

    // Poll USB device health every ~1 second (30 ticks at 30 Hz)
    if (++healthPollTickCounter_ >= 30)
    {
        healthPollTickCounter_ = 0;
        deviceManager_.pollDeviceHealth();
        devicePanel_.refreshDisplay(deviceManager_.getStatus(),
                                    deviceManager_.hasMidiActivity(350));
        refreshUIState();
    }
}

void MainComponent::refreshUIState()
{
    const auto status = deviceManager_.getStatus();
    const auto recState = audioEngine_.getRecordingState();
    const bool isActive = (recState == RecordingState::Recording || recState == RecordingState::Paused);

    header_.updateStatus(status, recState);
    devicePanel_.refreshDisplay(status, deviceManager_.hasMidiActivity(350));
    devicePanel_.setControlsEnabled(!isActive);

    juce::String err = transientError_;
    if (err.isEmpty() && audioEngine_.hasWriteError())
        err = audioEngine_.getLastError();

    controls_.updateState(status.readiness == ConnectionReadiness::ReadyToRecord,
                          recState,
                          audioEngine_.hasCompletedRecording(),
                          audioEngine_.getDroppedSamples(),
                          err);
}

void MainComponent::checkCrashRecovery()
{
    const auto sessionDir = settingsManager_.getSessionDirectory();
    const auto recoverable = AudioRecorder::findRecoverableSession(sessionDir);
    if (!recoverable.existsAsFile())
        return;

    juce::Component::SafePointer<MainComponent> safeThis(this);
    juce::AlertWindow::showOkCancelBox(
        juce::MessageBoxIconType::QuestionIcon,
        "Recover Unsaved Recording",
        "KeyStudio detected an unfinished recording from a previous session.\n\n"
        "Would you like to recover and export it now?",
        "Recover & Export",
        "Discard",
        this,
        juce::ModalCallbackFunction::create([safeThis, recoverable, sessionDir](int result) {
            if (safeThis == nullptr)
                return;

            if (result == 1 && AudioRecorder::recoverSessionFile(recoverable))
            {
                AudioRecorder::clearRecoverableMarker(sessionDir);
                safeThis->openExportDialog(recoverable, safeThis->settingsManager_.getSettings().sampleRate);
            }
            else
            {
                AudioRecorder::clearRecoverableMarker(sessionDir);
            }
        }));
}

void MainComponent::openExportDialog(const juce::File& overrideSessionFile, double overrideSampleRate)
{
    const auto file = overrideSessionFile.existsAsFile()
                          ? overrideSessionFile
                          : audioEngine_.getRecordedSessionFile();
    const double sr = overrideSampleRate > 0.0
                          ? overrideSampleRate
                          : audioEngine_.getRecordedSampleRate();

    if (!file.existsAsFile())
        return;

    auto* dialog = new ExportDialog(
        file, sr, settingsManager_,
        [this]() {
            activeModalWindow_.reset();
            const juce::File exportDir(settingsManager_.getSettings().defaultExportFolder);
            controls_.setRecordingName(ExportManager::generateUniqueFilename(
                exportDir, "KeyStudio_Recording_", settingsManager_.getSettings().recordingCounter));
        },
        controls_.getRecordingName());

    juce::DialogWindow::LaunchOptions opts;
    opts.content.setOwned(dialog);
    opts.dialogTitle = "Export KeyStudio Recording";
    opts.dialogBackgroundColour = Theme::bgPanel;
    opts.escapeKeyTriggersCloseButton = true;
    opts.useNativeTitleBar = true;
    opts.resizable = false;

    activeModalWindow_.reset(opts.launchAsync());
}

void MainComponent::openSettingsDialog()
{
    if (hasActiveRecording())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::InfoIcon,
            "Recording Active",
            "Please stop the current recording before changing audio device settings.");
        return;
    }

    auto* dialog = new SettingsDialog(
        deviceManager_, settingsManager_,
        [this]() { refreshUIState(); },
        [this]() { activeModalWindow_.reset(); });

    juce::DialogWindow::LaunchOptions opts;
    opts.content.setOwned(dialog);
    opts.dialogTitle = "KeyStudio Settings";
    opts.dialogBackgroundColour = Theme::bgPanel;
    opts.escapeKeyTriggersCloseButton = true;
    opts.useNativeTitleBar = true;
    opts.resizable = false;

    activeModalWindow_.reset(opts.launchAsync());
}

void MainComponent::paint(juce::Graphics& g)
{
    g.fillAll(Theme::bgDark);
}

void MainComponent::resized()
{
    auto area = getLocalBounds();
    header_.setBounds(area.removeFromTop(60));

    auto content = area.reduced(16, 14);
    devicePanel_.setBounds(content.removeFromTop(144));
    content.removeFromTop(12);

    controls_.setBounds(content.removeFromBottom(126));
    content.removeFromBottom(12);

    waveform_.setBounds(content);
}

} // namespace KeyStudio
