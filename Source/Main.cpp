#include <juce_gui_basics/juce_gui_basics.h>
#include "MainComponent.h"
#include "BinaryData.h"

namespace KeyStudio
{

class KeyStudioApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "KeyStudio"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }
    bool moreThanOneInstanceAllowed() override          { return false; }

    void initialise(const juce::String& /*commandLine*/) override
    {
        mainWindow_ = std::make_unique<MainWindow>(getApplicationName());
    }

    void shutdown() override
    {
        mainWindow_.reset();
    }

    void systemRequestedQuit() override
    {
        if (mainWindow_ != nullptr && mainWindow_->hasActiveRecording())
        {
            juce::AlertWindow::showOkCancelBox(
                juce::MessageBoxIconType::WarningIcon,
                "Active Recording in Progress",
                "A keyboard recording is currently in progress or paused.\n\n"
                "Stop and save the recording before exiting?",
                "Save & Exit",
                "Cancel",
                mainWindow_.get(),
                juce::ModalCallbackFunction::create([this](int result) {
                    if (result == 1)
                    {
                        if (mainWindow_ != nullptr)
                            mainWindow_->finalizeRecordingBeforeExit();
                        quit();
                    }
                }));
            return;
        }
        quit();
    }

    void anotherInstanceStarted(const juce::String& /*commandLine*/) override {}

    class MainWindow : public juce::DocumentWindow
    {
    public:
        explicit MainWindow(const juce::String& name)
            : DocumentWindow(name,
                             Theme::bgDark,
                             DocumentWindow::allButtons)
        {
            setUsingNativeTitleBar(true);
            setIcon(juce::ImageCache::getFromMemory(
                BinaryData::keystudio_icon_png, BinaryData::keystudio_icon_pngSize));
            mainComponent_ = new MainComponent();
            setContentOwned(mainComponent_, true);
            setResizable(true, true);
            setResizeLimits(820, 560, 3840, 2160);
            centreWithSize(getWidth(), getHeight());
            setVisible(true);
        }

        void closeButtonPressed() override
        {
            JUCEApplication::getInstance()->systemRequestedQuit();
        }

        bool hasActiveRecording() const
        {
            return mainComponent_ != nullptr && mainComponent_->hasActiveRecording();
        }

        void finalizeRecordingBeforeExit()
        {
            if (mainComponent_ != nullptr)
                mainComponent_->finalizeRecordingBeforeExit();
        }

    private:
        MainComponent* mainComponent_ { nullptr };
        JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainWindow)
    };

private:
    std::unique_ptr<MainWindow> mainWindow_;
};

} // namespace KeyStudio

START_JUCE_APPLICATION(KeyStudio::KeyStudioApplication)
