#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Export/ExportManager.h"
#include "../Utilities/SettingsManager.h"

namespace KeyStudio
{

class ExportDialog : public juce::Component
{
public:
    ExportDialog(const juce::File& sessionWavFile,
                 double recordedSampleRate,
                 SettingsManager& settingsManager,
                 std::function<void()> onCloseRequested,
                 const juce::String& initialFilename = {});

    ~ExportDialog() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    void updateControlVisibility();
    void updateOutputPreview();
    void startExport(bool allowOverwrite);
    void runExportInBackground(ExportOptions options);

    juce::File sessionWavFile_;
    double recordedSampleRate_;
    SettingsManager& settingsManager_;
    std::function<void()> onCloseRequested_;

    juce::Label titleLabel_ { {}, "Export Recording" };
    juce::Label formatLabel_ { {}, "Format:" };
    juce::ComboBox formatCombo_;

    juce::Label wavBitDepthLabel_ { {}, "WAV Bit Depth:" };
    juce::ComboBox wavBitDepthCombo_;

    juce::Label wavRateLabel_ { {}, "WAV Sample Rate:" };
    juce::ComboBox wavRateCombo_;

    juce::Label mp3BitrateLabel_ { {}, "MP3 Quality:" };
    juce::ComboBox mp3BitrateCombo_;

    juce::Label filenameLabel_ { {}, "Filename:" };
    juce::TextEditor filenameEditor_;

    juce::Label folderLabel_ { {}, "Destination:" };
    juce::TextEditor folderEditor_;
    juce::TextButton browseButton_ { "Browse..." };

    juce::Label previewLabel_;

    double progressValue_ { 0.0 };
    juce::ProgressBar progressBar_ { progressValue_ };

    juce::TextButton exportButton_ { "Save Recording" };
    juce::TextButton cancelButton_ { "Close" };

    std::unique_ptr<juce::FileChooser> fileChooser_;
    bool isExporting_ { false };
};

} // namespace KeyStudio
