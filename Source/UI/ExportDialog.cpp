#include "ExportDialog.h"
#include "KeyStudioLookAndFeel.h"

namespace KeyStudio
{

ExportDialog::ExportDialog(const juce::File& sessionWavFile,
                           double recordedSampleRate,
                           SettingsManager& settingsManager,
                           std::function<void()> onCloseRequested,
                           const juce::String& initialFilename)
    : sessionWavFile_(sessionWavFile),
      recordedSampleRate_(recordedSampleRate),
      settingsManager_(settingsManager),
      onCloseRequested_(std::move(onCloseRequested))
{
    titleLabel_.setFont(juce::Font(18.0f, juce::Font::bold));
    addAndMakeVisible(titleLabel_);

    formatCombo_.addItem("WAV (Lossless PCM)", 1);
    formatCombo_.addItem("MP3 (LAME Stereo)", 2);
    formatCombo_.addItem("Both (WAV + MP3)", 3);
    formatCombo_.setSelectedId(1, juce::dontSendNotification);
    formatCombo_.onChange = [this]() { updateControlVisibility(); };
    addAndMakeVisible(formatLabel_);
    addAndMakeVisible(formatCombo_);

    wavBitDepthCombo_.addItem("24-bit PCM (Recommended)", 24);
    wavBitDepthCombo_.addItem("16-bit PCM (CD Standard)", 16);
    wavBitDepthCombo_.setSelectedId(settingsManager_.getSettings().bitDepth == 16 ? 16 : 24,
                                    juce::dontSendNotification);
    addAndMakeVisible(wavBitDepthLabel_);
    addAndMakeVisible(wavBitDepthCombo_);

    wavRateCombo_.addItem("Match Recorded (" + juce::String(recordedSampleRate_ / 1000.0, 1) + " kHz)", 1);
    wavRateCombo_.addItem("44.1 kHz", 44100);
    wavRateCombo_.addItem("48.0 kHz", 48000);
    wavRateCombo_.setSelectedId(1, juce::dontSendNotification);
    addAndMakeVisible(wavRateLabel_);
    addAndMakeVisible(wavRateCombo_);

    mp3BitrateCombo_.addItem("320 kbps (Highest Quality)", 320);
    mp3BitrateCombo_.addItem("256 kbps (High Quality)", 256);
    mp3BitrateCombo_.addItem("192 kbps (Standard)", 192);
    const int savedBrate = settingsManager_.getSettings().lastMp3BitrateKbps;
    mp3BitrateCombo_.setSelectedId((savedBrate == 192 || savedBrate == 256) ? savedBrate : 320,
                                   juce::dontSendNotification);
    addAndMakeVisible(mp3BitrateLabel_);
    addAndMakeVisible(mp3BitrateCombo_);

    const juce::File defaultDir(settingsManager_.getSettings().defaultExportFolder);
    const auto uniqueName = initialFilename.trim().isNotEmpty()
                                ? juce::File::createLegalFileName(initialFilename.trim())
                                : ExportManager::generateUniqueFilename(
                                      defaultDir, "KeyStudio_Recording_", settingsManager_.getSettings().recordingCounter);

    filenameEditor_.setText(uniqueName);
    filenameEditor_.onTextChange = [this]() { updateOutputPreview(); };
    addAndMakeVisible(filenameLabel_);
    addAndMakeVisible(filenameEditor_);

    folderEditor_.setText(defaultDir.getFullPathName());
    folderEditor_.setReadOnly(true);
    addAndMakeVisible(folderLabel_);
    addAndMakeVisible(folderEditor_);

    previewLabel_.setColour(juce::Label::textColourId, Theme::accentCyan);
    previewLabel_.setFont(juce::Font(11.5f));
    addAndMakeVisible(previewLabel_);

    browseButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    browseButton_.onClick = [this]() {
        fileChooser_ = std::make_unique<juce::FileChooser>(
            "Choose Export Folder",
            juce::File(folderEditor_.getText()));
        fileChooser_->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
            [this](const juce::FileChooser& chooser) {
                const auto chosen = chooser.getResult();
                if (chosen.isDirectory())
                    folderEditor_.setText(chosen.getFullPathName());
            });
    };
    addAndMakeVisible(browseButton_);

    progressBar_.setVisible(false);
    addAndMakeVisible(progressBar_);

    exportButton_.setColour(juce::TextButton::buttonColourId, Theme::accentViolet);
    exportButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    exportButton_.onClick = [this]() { startExport(false); };
    addAndMakeVisible(exportButton_);

    cancelButton_.setMouseCursor(juce::MouseCursor::PointingHandCursor);
    cancelButton_.onClick = [this]() {
        if (!isExporting_ && onCloseRequested_)
            onCloseRequested_();
    };
    addAndMakeVisible(cancelButton_);

    updateControlVisibility();
    updateOutputPreview();
    setSize(520, 415);
}

ExportDialog::~ExportDialog() = default;

void ExportDialog::updateControlVisibility()
{
    const int fmt = formatCombo_.getSelectedId();
    const bool showWav = (fmt == 1 || fmt == 3);
    const bool showMp3 = (fmt == 2 || fmt == 3);

    wavBitDepthLabel_.setEnabled(showWav);
    wavBitDepthCombo_.setEnabled(showWav);
    wavRateLabel_.setEnabled(showWav);
    wavRateCombo_.setEnabled(showWav);

    mp3BitrateLabel_.setEnabled(showMp3);
    mp3BitrateCombo_.setEnabled(showMp3);
    updateOutputPreview();
}

void ExportDialog::updateOutputPreview()
{
    const auto base = juce::File::createLegalFileName(filenameEditor_.getText().trim());
    if (base.isEmpty())
    {
        previewLabel_.setText("Output: (enter a filename above)", juce::dontSendNotification);
        return;
    }

    const int fmt = formatCombo_.getSelectedId();
    juce::String extText;
    if (fmt == 1) extText = base + ".wav";
    else if (fmt == 2) extText = base + ".mp3";
    else extText = base + ".wav  +  " + base + ".mp3";

    previewLabel_.setText("Will save as: " + extText, juce::dontSendNotification);
}

void ExportDialog::startExport(bool allowOverwrite)
{
    if (isExporting_)
        return;

    ExportOptions options;
    const int fmt = formatCombo_.getSelectedId();
    options.format = (fmt == 2) ? ExportFormat::Mp3
                   : (fmt == 3) ? ExportFormat::Both
                                : ExportFormat::Wav;
    options.wavBitDepth = wavBitDepthCombo_.getSelectedId();
    const int srId = wavRateCombo_.getSelectedId();
    options.wavSampleRate = (srId == 1) ? 0.0 : static_cast<double>(srId);
    options.mp3BitrateKbps = mp3BitrateCombo_.getSelectedId();
    options.destinationFolder = juce::File(folderEditor_.getText());
    options.baseFilename = filenameEditor_.getText().trim();
    options.allowOverwrite = allowOverwrite;

    if (options.baseFilename.isEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::MessageBoxIconType::WarningIcon,
            "Invalid Filename",
            "Please enter a valid filename for the exported recording.");
        return;
    }

    if (!allowOverwrite && ExportManager::anyTargetFileExists(options))
    {
        juce::AlertWindow::showOkCancelBox(
            juce::MessageBoxIconType::QuestionIcon,
            "Confirm Overwrite",
            "A file with this name already exists in the destination folder. Overwrite it?",
            "Overwrite",
            "Cancel",
            this,
            juce::ModalCallbackFunction::create([this](int result) {
                if (result == 1)
                    startExport(true);
            }));
        return;
    }

    settingsManager_.getSettings().defaultExportFolder = options.destinationFolder.getFullPathName();
    settingsManager_.getSettings().lastMp3BitrateKbps = options.mp3BitrateKbps;
    settingsManager_.save();

    runExportInBackground(options);
}

void ExportDialog::runExportInBackground(ExportOptions options)
{
    isExporting_ = true;
    progressValue_ = 0.0;
    progressBar_.setVisible(true);
    exportButton_.setEnabled(false);
    cancelButton_.setEnabled(false);

    juce::Component::SafePointer<ExportDialog> safeThis(this);
    const auto srcFile = sessionWavFile_;

    std::thread([safeThis, srcFile, options]() {
        const auto result = ExportManager::exportRecording(
            srcFile, options,
            [safeThis](double p) {
                juce::MessageManager::callAsync([safeThis, p]() {
                    if (safeThis != nullptr)
                        safeThis->progressValue_ = p;
                });
            });

        juce::MessageManager::callAsync([safeThis, result]() {
            if (safeThis == nullptr)
                return;

            safeThis->isExporting_ = false;
            safeThis->progressBar_.setVisible(false);
            safeThis->exportButton_.setEnabled(true);
            safeThis->cancelButton_.setEnabled(true);

            if (result.success)
            {
                safeThis->settingsManager_.incrementRecordingCounter();
                juce::String filesList;
                for (const auto& f : result.exportedFiles)
                    filesList += "\n- " + f.getFullPathName();

                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::InfoIcon,
                    "Export Complete",
                    "Recording exported successfully:" + filesList);

                if (!result.exportedFiles.empty())
                    result.exportedFiles.front().revealToUser();

                if (safeThis->onCloseRequested_)
                    safeThis->onCloseRequested_();
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::MessageBoxIconType::WarningIcon,
                    "Export Failed",
                    result.errorMessage);
            }
        });
    }).detach();
}

void ExportDialog::paint(juce::Graphics& g)
{
    g.fillAll(Theme::bgPanel);
    g.setColour(Theme::borderSubtle);
    g.drawRect(getLocalBounds(), 1);
}

void ExportDialog::resized()
{
    auto area = getLocalBounds().reduced(22, 18);
    titleLabel_.setBounds(area.removeFromTop(28));
    area.removeFromTop(14);

    auto row = [&](juce::Label& lbl, juce::Component& ctrl) {
        auto r = area.removeFromTop(30);
        lbl.setBounds(r.removeFromLeft(140));
        ctrl.setBounds(r);
        area.removeFromTop(10);
    };

    row(formatLabel_, formatCombo_);
    row(wavBitDepthLabel_, wavBitDepthCombo_);
    row(wavRateLabel_, wavRateCombo_);
    row(mp3BitrateLabel_, mp3BitrateCombo_);
    row(filenameLabel_, filenameEditor_);

    auto folderRow = area.removeFromTop(30);
    folderLabel_.setBounds(folderRow.removeFromLeft(140));
    browseButton_.setBounds(folderRow.removeFromRight(92));
    folderRow.removeFromRight(8);
    folderEditor_.setBounds(folderRow);
    area.removeFromTop(8);

    previewLabel_.setBounds(area.removeFromTop(20));
    area.removeFromTop(8);

    progressBar_.setBounds(area.removeFromTop(20));

    auto btnRow = getLocalBounds().reduced(22, 18).removeFromBottom(34);
    exportButton_.setBounds(btnRow.removeFromRight(140));
    btnRow.removeFromRight(10);
    cancelButton_.setBounds(btnRow.removeFromRight(100));
}

} // namespace KeyStudio
