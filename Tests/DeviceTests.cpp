#include <juce_core/juce_core.h>
#include "Devices/DeviceStatus.h"

namespace KeyStudio
{

class DeviceTests : public juce::UnitTest
{
public:
    DeviceTests() : UnitTest("DeviceTests", "KeyStudio") {}

    void runTest() override
    {
        beginTest("Built-in microphones and loopback devices are blocked");
        expect(DeviceClassification::isBuiltInOrNonKeyboardAudio("Microphone Array (Realtek(R) Audio)"));
        expect(DeviceClassification::isBuiltInOrNonKeyboardAudio("Stereo Mix (Realtek High Definition Audio)"));
        expect(DeviceClassification::isBuiltInOrNonKeyboardAudio("Internal Microphone"));
        expect(DeviceClassification::isBuiltInOrNonKeyboardAudio("Headset Microphone (Bluetooth Hands-Free)"));
        expect(!DeviceClassification::isBuiltInOrNonKeyboardAudio("Line In (Yamaha PSR-I500)"));
        expect(!DeviceClassification::isBuiltInOrNonKeyboardAudio("Digital Keyboard (USB Audio Device)"));

        beginTest("Yamaha and keyboard USB devices are recognized");
        expect(DeviceClassification::isYamahaOrKeyboardDevice("Yamaha PSR-I500"));
        expect(DeviceClassification::isYamahaOrKeyboardDevice("Digital Keyboard (USB)"));
        expect(DeviceClassification::isYamahaOrKeyboardDevice("Yamaha Steinberg USB Audio"));
        expect(!DeviceClassification::isYamahaOrKeyboardDevice("Microphone Array (Realtek(R) Audio)"));

        beginTest("Readiness never reports ReadyToRecord on MIDI-only");
        expect(DeviceClassification::evaluateReadiness(false, false, true) == ConnectionReadiness::Disconnected);
        expect(DeviceClassification::evaluateReadiness(true, false, true) == ConnectionReadiness::MidiOnly);
        expect(DeviceClassification::evaluateReadiness(false, true, true) == ConnectionReadiness::AudioOnly);
        expect(DeviceClassification::evaluateReadiness(true, true, true) == ConnectionReadiness::ReadyToRecord);
        expect(DeviceClassification::evaluateReadiness(false, true, false) == ConnectionReadiness::ReadyToRecord);
    }
};

static DeviceTests deviceTests;

} // namespace KeyStudio
