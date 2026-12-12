#include "MidiDeviceManager.h"
#include "../Utilities/Logger.h"

namespace KeyStudio
{

MidiDeviceManager::MidiDeviceManager() = default;

MidiDeviceManager::~MidiDeviceManager()
{
    disconnect();
}

void MidiDeviceManager::refreshDevices()
{
    auto devices = juce::MidiInput::getAvailableDevices();
    const juce::ScopedLock sl(lock_);
    availableDevices_.clear();
    for (const auto& d : devices)
        availableDevices_.push_back(d);
}

std::vector<juce::MidiDeviceInfo> MidiDeviceManager::getAvailableDevices() const
{
    const juce::ScopedLock sl(lock_);
    return availableDevices_;
}

bool MidiDeviceManager::connectToDevice(const juce::String& identifier)
{
    disconnect();

    if (identifier.isEmpty())
        return false;

    refreshDevices();

    juce::MidiDeviceInfo target;
    bool found = false;
    {
        const juce::ScopedLock sl(lock_);
        for (const auto& d : availableDevices_)
        {
            if (d.identifier == identifier || d.name == identifier)
            {
                target = d;
                found = true;
                break;
            }
        }
    }

    if (!found)
        return false;

    auto input = juce::MidiInput::openDevice(target.identifier, this);
    if (input == nullptr)
    {
        Logger::getInstance().error("MIDI", "Failed to open MIDI input device: " + target.name);
        return false;
    }

    input->start();

    {
        const juce::ScopedLock sl(lock_);
        activeInput_ = std::move(input);
        activeDeviceInfo_ = target;
    }

    Logger::getInstance().info("MIDI", "Connected to MIDI input: " + target.name);
    if (stateCallback_)
        stateCallback_();

    return true;
}

bool MidiDeviceManager::connectToBestKeyboardDevice(const juce::String& preferredName)
{
    refreshDevices();
    std::vector<juce::MidiDeviceInfo> devices;
    {
        const juce::ScopedLock sl(lock_);
        devices = availableDevices_;
    }

    if (devices.empty())
        return false;

    // 1. Try preferred device name if provided
    if (preferredName.isNotEmpty())
    {
        for (const auto& d : devices)
        {
            if (d.name == preferredName)
                return connectToDevice(d.identifier);
        }
    }

    // 2. Prioritize Yamaha / keyboard MIDI devices
    for (const auto& d : devices)
    {
        if (DeviceClassification::isYamahaOrKeyboardDevice(d.name))
            return connectToDevice(d.identifier);
    }

    // 3. Fallback to first available hardware MIDI input (excluding Microsoft GS Wavetable if any)
    for (const auto& d : devices)
    {
        if (!d.name.containsIgnoreCase("Microsoft GS"))
            return connectToDevice(d.identifier);
    }

    return false;
}

void MidiDeviceManager::disconnect()
{
    std::unique_ptr<juce::MidiInput> oldInput;
    juce::String oldName;
    {
        const juce::ScopedLock sl(lock_);
        if (activeInput_ != nullptr)
        {
            oldName = activeDeviceInfo_.name;
            oldInput = std::move(activeInput_);
            activeDeviceInfo_ = {};
        }
    }

    if (oldInput != nullptr)
    {
        oldInput->stop();
        oldInput.reset();
        Logger::getInstance().info("MIDI", "Disconnected MIDI input: " + oldName);
        if (stateCallback_)
            stateCallback_();
    }
}

bool MidiDeviceManager::isConnected() const
{
    const juce::ScopedLock sl(lock_);
    return activeInput_ != nullptr;
}

bool MidiDeviceManager::verifyCurrentDeviceStillPresent()
{
    refreshDevices();

    bool stillPresent = false;
    juce::String activeId;
    {
        const juce::ScopedLock sl(lock_);
        if (activeInput_ == nullptr)
            return false;

        activeId = activeDeviceInfo_.identifier;
        for (const auto& d : availableDevices_)
        {
            if (d.identifier == activeId)
            {
                stillPresent = true;
                break;
            }
        }
    }

    if (!stillPresent)
    {
        Logger::getInstance().warning("MIDI", "MIDI device unplugged: " + activeDeviceInfo_.name);
        disconnect();
        return false;
    }

    return true;
}

MidiDeviceState MidiDeviceManager::getState() const
{
    const juce::ScopedLock sl(lock_);
    MidiDeviceState state;
    state.available = !availableDevices_.empty();
    state.connected = (activeInput_ != nullptr);
    state.deviceName = state.connected ? activeDeviceInfo_.name : "None";
    state.identifier = state.connected ? activeDeviceInfo_.identifier : juce::String();
    state.isYamahaDevice = state.connected && DeviceClassification::isYamahaOrKeyboardDevice(state.deviceName);
    state.lastActivityMs = lastMidiActivityMs_.load(std::memory_order_relaxed);
    return state;
}

bool MidiDeviceManager::hasRecentActivity(juce::int64 windowMs) const
{
    const auto last = lastMidiActivityMs_.load(std::memory_order_relaxed);
    if (last <= 0)
        return false;
    return (juce::Time::currentTimeMillis() - last) <= windowMs;
}

void MidiDeviceManager::setStateCallback(StateCallback cb)
{
    const juce::ScopedLock sl(lock_);
    stateCallback_ = std::move(cb);
}

void MidiDeviceManager::handleIncomingMidiMessage(juce::MidiInput* /*source*/,
                                                  const juce::MidiMessage& /*message*/)
{
    lastMidiActivityMs_.store(juce::Time::currentTimeMillis(), std::memory_order_relaxed);
}

} // namespace KeyStudio
