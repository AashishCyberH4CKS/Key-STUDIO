#include "DeviceManager.h"
#include "../Utilities/Logger.h"

namespace KeyStudio
{

DeviceManager::DeviceManager(SettingsManager& settingsManager)
    : settingsManager_(settingsManager)
{
}

DeviceManager::~DeviceManager()
{
    shutdown();
}

void DeviceManager::initialise()
{
    juceAudioManager_.addChangeListener(this);

    const auto& appSettings = settingsManager_.getSettings();
    if (appSettings.preferredDriverType.isNotEmpty())
        setDriverType(appSettings.preferredDriverType);

    midiManager_.setStateCallback([this]() { updateStatusAndNotify(); });

    refreshDevices(true);
}

void DeviceManager::shutdown()
{
    juceAudioManager_.removeChangeListener(this);
    midiManager_.setStateCallback(nullptr);
    disconnectAudioInput();
    midiManager_.disconnect();
    juceAudioManager_.closeAudioDevice();
}

std::vector<juce::String> DeviceManager::getAvailableDriverTypes() const
{
    std::vector<juce::String> types;
    for (auto* type : juceAudioManager_.getAvailableDeviceTypes())
    {
        if (type != nullptr)
            types.push_back(type->getTypeName());
    }
    return types;
}

juce::String DeviceManager::getCurrentDriverType() const
{
    return juceAudioManager_.getCurrentAudioDeviceType();
}

bool DeviceManager::setDriverType(const juce::String& driverTypeName)
{
    const auto available = getAvailableDriverTypes();
    for (const auto& t : available)
    {
        if (t == driverTypeName)
        {
            juceAudioManager_.setCurrentAudioDeviceType(t, true);
            settingsManager_.getSettings().preferredDriverType = t;
            settingsManager_.save();
            Logger::getInstance().info("DeviceManager", "Switched audio driver type to: " + t);
            return true;
        }
    }
    return false;
}

std::vector<AudioInputCandidate> DeviceManager::getAvailableAudioInputs() const
{
    std::vector<AudioInputCandidate> result;
    auto* currentType = juceAudioManager_.getCurrentDeviceTypeObject();
    if (currentType == nullptr)
        return result;

    currentType->scanForDevices();
    const auto inputNames = currentType->getDeviceNames(true);
    const auto driverName = currentType->getTypeName();

    for (const auto& name : inputNames)
    {
        AudioInputCandidate c;
        c.name = name;
        c.driverType = driverName;
        c.isKeyboardDevice = DeviceClassification::isYamahaOrKeyboardDevice(name);
        c.isBlockedBuiltIn = DeviceClassification::isBuiltInOrNonKeyboardAudio(name);
        result.push_back(c);
    }

    return result;
}

std::vector<juce::MidiDeviceInfo> DeviceManager::getAvailableMidiInputs() const
{
    return midiManager_.getAvailableDevices();
}

void DeviceManager::refreshDevices(bool autoConnectKeyboard)
{
    midiManager_.refreshDevices();

    if (autoConnectKeyboard)
    {
        if (!midiManager_.isConnected())
        {
            midiManager_.connectToBestKeyboardDevice(
                settingsManager_.getSettings().lastMidiDeviceName);
        }

        if (!audioConnected_)
        {
            const auto candidates = getAvailableAudioInputs();
            const auto& lastAudio = settingsManager_.getSettings().lastAudioDeviceName;
            const double sr = settingsManager_.getSettings().sampleRate;
            const int bs = settingsManager_.getSettings().bufferSize;

            bool selected = false;

            // 1. Try last used non-blocked audio device
            if (lastAudio.isNotEmpty())
            {
                for (const auto& c : candidates)
                {
                    if (c.name == lastAudio && !c.isBlockedBuiltIn)
                    {
                        selected = selectAudioInputDevice(c.name, sr, bs);
                        break;
                    }
                }
            }

            // 2. Otherwise select only an explicitly recognized Yamaha/keyboard USB audio device
            // NEVER auto-select built-in laptop microphone or generic system audio
            if (!selected)
            {
                for (const auto& c : candidates)
                {
                    if (c.isKeyboardDevice && !c.isBlockedBuiltIn)
                    {
                        selected = selectAudioInputDevice(c.name, sr, bs);
                        if (selected)
                            break;
                    }
                }
            }
        }
    }

    updateStatusAndNotify();
}

bool DeviceManager::selectAudioInputDevice(const juce::String& deviceName,
                                           double preferredSampleRate,
                                           int preferredBufferSize)
{
    if (deviceName.isEmpty())
        return false;

    if (DeviceClassification::isBuiltInOrNonKeyboardAudio(deviceName))
    {
        Logger::getInstance().warning("DeviceManager",
            "Blocked selection of built-in/non-keyboard audio input: " + deviceName);
        return false;
    }

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    juceAudioManager_.getAudioDeviceSetup(setup);

    setup.inputDeviceName = deviceName;
    setup.outputDeviceName = {}; // Input-only capture; do not open laptop speakers
    setup.sampleRate = preferredSampleRate;
    setup.bufferSize = preferredBufferSize;
    setup.useDefaultInputChannels = false;
    setup.inputChannels.clear();
    setup.inputChannels.setRange(0, 2, true); // Stereo channels 0 & 1
    setup.useDefaultOutputChannels = false;
    setup.outputChannels.clear();

    const auto err = juceAudioManager_.setAudioDeviceSetup(setup, true);
    if (err.isNotEmpty())
    {
        Logger::getInstance().error("DeviceManager",
            "Failed to open audio input '" + deviceName + "': " + err);
        audioConnected_ = false;
        connectedAudioDeviceName_.clear();
        updateStatusAndNotify();
        return false;
    }

    auto* dev = juceAudioManager_.getCurrentAudioDevice();
    if (dev == nullptr || !dev->isOpen())
    {
        audioConnected_ = false;
        connectedAudioDeviceName_.clear();
        updateStatusAndNotify();
        return false;
    }

    audioConnected_ = true;
    connectedAudioDeviceName_ = dev->getName();

    settingsManager_.getSettings().lastAudioDeviceName = connectedAudioDeviceName_;
    settingsManager_.getSettings().sampleRate = dev->getCurrentSampleRate();
    settingsManager_.save();

    Logger::getInstance().info("DeviceManager",
        "Connected audio input: " + connectedAudioDeviceName_
        + " @ " + juce::String(dev->getCurrentSampleRate(), 0) + " Hz, "
        + juce::String(dev->getActiveInputChannels().countNumberOfSetBits()) + " ch, "
        + juce::String(dev->getCurrentBitDepth()) + "-bit");

    updateStatusAndNotify();
    return true;
}

void DeviceManager::disconnectAudioInput()
{
    juceAudioManager_.closeAudioDevice();
    audioConnected_ = false;
    connectedAudioDeviceName_.clear();
    updateStatusAndNotify();
}

bool DeviceManager::selectMidiInputDevice(const juce::String& identifier)
{
    const bool ok = midiManager_.connectToDevice(identifier);
    if (ok)
    {
        settingsManager_.getSettings().lastMidiDeviceName = midiManager_.getState().deviceName;
        settingsManager_.save();
    }
    updateStatusAndNotify();
    return ok;
}

void DeviceManager::disconnectMidiInput()
{
    midiManager_.disconnect();
    updateStatusAndNotify();
}

bool DeviceManager::setSampleRate(double sampleRate)
{
    if (!audioConnected_)
        return false;

    juce::AudioDeviceManager::AudioDeviceSetup setup;
    juceAudioManager_.getAudioDeviceSetup(setup);
    setup.sampleRate = sampleRate;

    const auto err = juceAudioManager_.setAudioDeviceSetup(setup, true);
    if (err.isNotEmpty())
    {
        Logger::getInstance().error("DeviceManager", "Failed to set sample rate: " + err);
        return false;
    }

    settingsManager_.getSettings().sampleRate = sampleRate;
    settingsManager_.save();
    updateStatusAndNotify();
    return true;
}

std::vector<double> DeviceManager::getSupportedSampleRates() const
{
    std::vector<double> rates;
    if (auto* dev = juceAudioManager_.getCurrentAudioDevice())
    {
        for (double r : dev->getAvailableSampleRates())
            rates.push_back(r);
    }
    return rates;
}

bool DeviceManager::isAudioDevicePresentInSystem(const juce::String& deviceName) const
{
    if (deviceName.isEmpty())
        return false;

    auto* currentType = juceAudioManager_.getCurrentDeviceTypeObject();
    if (currentType == nullptr)
        return false;

    currentType->scanForDevices();
    const auto inputNames = currentType->getDeviceNames(true);
    return inputNames.contains(deviceName);
}

void DeviceManager::pollDeviceHealth()
{
    bool disconnected = false;
    juce::String reason;

    if (midiManager_.isConnected() && !midiManager_.verifyCurrentDeviceStillPresent())
    {
        disconnected = true;
        reason = "Yamaha USB MIDI device was disconnected.";
    }

    if (audioConnected_)
    {
        auto* dev = juceAudioManager_.getCurrentAudioDevice();
        const bool stillOpen = (dev != nullptr && dev->isOpen());
        const bool stillPresent = isAudioDevicePresentInSystem(connectedAudioDeviceName_);

        if (!stillOpen || !stillPresent)
        {
            const auto lostName = connectedAudioDeviceName_;
            disconnectAudioInput();
            disconnected = true;
            reason = "USB Audio input '" + lostName + "' was disconnected.";
        }
    }

    if (disconnected)
    {
        Logger::getInstance().warning("DeviceManager", reason);
        updateStatusAndNotify();
        if (disconnectionCallback_)
            disconnectionCallback_(reason);
    }
}

SystemDeviceStatus DeviceManager::getStatus() const
{
    const juce::ScopedLock sl(lock_);
    return currentStatus_;
}

bool DeviceManager::isReadyToRecord() const
{
    const juce::ScopedLock sl(lock_);
    return currentStatus_.readiness == ConnectionReadiness::ReadyToRecord;
}

bool DeviceManager::hasMidiActivity(juce::int64 windowMs) const
{
    return midiManager_.hasRecentActivity(windowMs);
}

void DeviceManager::setStatusChangedCallback(StatusChangedCallback cb)
{
    const juce::ScopedLock sl(lock_);
    statusChangedCallback_ = std::move(cb);
}

void DeviceManager::setDisconnectionCallback(DisconnectionCallback cb)
{
    const juce::ScopedLock sl(lock_);
    disconnectionCallback_ = std::move(cb);
}

void DeviceManager::changeListenerCallback(juce::ChangeBroadcaster* /*source*/)
{
    updateStatusAndNotify();
}

void DeviceManager::updateStatusAndNotify()
{
    SystemDeviceStatus status;
    status.midi = midiManager_.getState();

    auto* dev = juceAudioManager_.getCurrentAudioDevice();
    if (audioConnected_ && dev != nullptr && dev->isOpen())
    {
        status.audio.connected = true;
        status.audio.available = true;
        status.audio.deviceName = dev->getName();
        status.audio.driverType = dev->getTypeName();
        status.audio.inputChannels = dev->getActiveInputChannels().countNumberOfSetBits();
        status.audio.sampleRate = dev->getCurrentSampleRate();
        status.audio.bitDepth = dev->getCurrentBitDepth();
        status.audio.formatDescription = juce::String(status.audio.sampleRate / 1000.0, 1)
                                         + " kHz / " + juce::String(status.audio.bitDepth)
                                         + "-bit (" + status.audio.driverType + ")";
        status.audio.isYamahaOrKeyboardDevice = DeviceClassification::isYamahaOrKeyboardDevice(status.audio.deviceName);
        status.audio.isNonKeyboardWarning = !status.audio.isYamahaOrKeyboardDevice;
    }
    else
    {
        const auto candidates = getAvailableAudioInputs();
        bool anyNonBlocked = false;
        for (const auto& c : candidates)
        {
            if (!c.isBlockedBuiltIn)
            {
                anyNonBlocked = true;
                break;
            }
        }
        status.audio.available = anyNonBlocked;
        status.audio.connected = false;
        status.audio.driverType = getCurrentDriverType();
    }

    const bool requireMidi = settingsManager_.getSettings().requireMidiVerification;
    status.readiness = DeviceClassification::evaluateReadiness(
        status.midi.connected, status.audio.connected, requireMidi);
    status.statusText = DeviceClassification::readinessToString(status.readiness);

    switch (status.readiness)
    {
        case ConnectionReadiness::ReadyToRecord:
            status.detailMessage = "Keyboard MIDI & Digital USB Audio verified. Ready to capture.";
            break;
        case ConnectionReadiness::MidiOnly:
            status.detailMessage = "USB MIDI ('" + status.midi.deviceName
                                   + "') is connected, but Yamaha USB Audio is not available in Windows. "
                                     "Install the Yamaha Steinberg USB Driver and reconnect USB.";
            break;
        case ConnectionReadiness::AudioOnly:
            status.detailMessage = "USB Audio input is connected, but MIDI verification is missing. "
                                   "Connect Yamaha USB MIDI or adjust MIDI verification in Settings.";
            break;
        case ConnectionReadiness::Disconnected:
        default:
            status.detailMessage = "Connect your Yamaha PSR-I500 via USB TO HOST and click Refresh Devices.";
            break;
    }

    StatusChangedCallback cb;
    {
        const juce::ScopedLock sl(lock_);
        currentStatus_ = status;
        cb = statusChangedCallback_;
    }

    if (cb)
        cb(status);
}

} // namespace KeyStudio
