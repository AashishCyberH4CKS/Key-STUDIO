#include "SettingsManager.h"
#include "Logger.h"

namespace KeyStudio
{

juce::File SettingsManager::getDefaultSettingsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("KeyStudio")
        .getChildFile("settings.json");
}

SettingsManager::SettingsManager(const juce::File& settingsFile)
    : settingsFile_(settingsFile)
{
    settings_.defaultExportFolder = getDefaultExportDirectory().getFullPathName();
}

juce::File SettingsManager::getSessionDirectory() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
                   .getChildFile("KeyStudio")
                   .getChildFile("Sessions");
    if (!dir.exists())
        dir.createDirectory();
    return dir;
}

juce::File SettingsManager::getDefaultExportDirectory() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                   .getChildFile("KeyStudio Recordings");
    if (!dir.exists())
        dir.createDirectory();
    return dir;
}

bool SettingsManager::load()
{
    if (!settingsFile_.existsAsFile())
        return false;

    auto parsed = juce::JSON::parse(settingsFile_);
    if (!parsed.isObject())
        return false;

    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr)
        return false;

    if (obj->hasProperty("preferredDriverType"))
        settings_.preferredDriverType = obj->getProperty("preferredDriverType").toString();
    if (obj->hasProperty("lastMidiDeviceName"))
        settings_.lastMidiDeviceName = obj->getProperty("lastMidiDeviceName").toString();
    if (obj->hasProperty("lastAudioDeviceName"))
        settings_.lastAudioDeviceName = obj->getProperty("lastAudioDeviceName").toString();
    if (obj->hasProperty("sampleRate"))
        settings_.sampleRate = static_cast<double>(obj->getProperty("sampleRate"));
    if (obj->hasProperty("bitDepth"))
        settings_.bitDepth = static_cast<int>(obj->getProperty("bitDepth"));
    if (obj->hasProperty("bufferSize"))
        settings_.bufferSize = static_cast<int>(obj->getProperty("bufferSize"));
    if (obj->hasProperty("requireMidiVerification"))
        settings_.requireMidiVerification = static_cast<bool>(obj->getProperty("requireMidiVerification"));
    if (obj->hasProperty("defaultExportFolder"))
        settings_.defaultExportFolder = obj->getProperty("defaultExportFolder").toString();
    if (obj->hasProperty("lastMp3BitrateKbps"))
        settings_.lastMp3BitrateKbps = static_cast<int>(obj->getProperty("lastMp3BitrateKbps"));
    if (obj->hasProperty("recordingCounter"))
        settings_.recordingCounter = juce::jmax(1, static_cast<int>(obj->getProperty("recordingCounter")));

    if (settings_.sampleRate != 44100.0 && settings_.sampleRate != 48000.0)
        settings_.sampleRate = 44100.0;
    if (settings_.bitDepth != 16 && settings_.bitDepth != 24)
        settings_.bitDepth = 24;

    return true;
}

bool SettingsManager::save()
{
    auto parent = settingsFile_.getParentDirectory();
    if (!parent.exists())
        parent.createDirectory();

    auto obj = std::make_unique<juce::DynamicObject>();
    obj->setProperty("preferredDriverType", settings_.preferredDriverType);
    obj->setProperty("lastMidiDeviceName", settings_.lastMidiDeviceName);
    obj->setProperty("lastAudioDeviceName", settings_.lastAudioDeviceName);
    obj->setProperty("sampleRate", settings_.sampleRate);
    obj->setProperty("bitDepth", settings_.bitDepth);
    obj->setProperty("bufferSize", settings_.bufferSize);
    obj->setProperty("requireMidiVerification", settings_.requireMidiVerification);
    obj->setProperty("defaultExportFolder", settings_.defaultExportFolder);
    obj->setProperty("lastMp3BitrateKbps", settings_.lastMp3BitrateKbps);
    obj->setProperty("recordingCounter", settings_.recordingCounter);

    juce::var root(obj.release());
    const auto jsonText = juce::JSON::toString(root, false);

    if (!settingsFile_.replaceWithText(jsonText))
    {
        Logger::getInstance().error("Settings", "Failed to save settings to " + settingsFile_.getFullPathName());
        return false;
    }
    return true;
}

juce::String SettingsManager::getNextDefaultRecordingName() const
{
    return "KeyStudio_Recording_" + juce::String(settings_.recordingCounter).paddedLeft('0', 3);
}

void SettingsManager::incrementRecordingCounter()
{
    ++settings_.recordingCounter;
    save();
}

} // namespace KeyStudio
