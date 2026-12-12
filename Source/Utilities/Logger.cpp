#include "Logger.h"

namespace KeyStudio
{

Logger& Logger::getInstance()
{
    static Logger instance;
    return instance;
}

void Logger::initialise(const juce::File& logDirectory)
{
    const juce::ScopedLock sl(lock_);
    if (!logDirectory.exists())
        logDirectory.createDirectory();

    auto logFile = logDirectory.getChildFile("KeyStudio.log");
    fileLogger_ = std::make_unique<juce::FileLogger>(
        logFile, "KeyStudio Audio Recorder Session Started", 1024 * 1024);
}

void Logger::log(LogLevel level, const juce::String& component, const juce::String& message)
{
    juce::String prefix;
    switch (level)
    {
        case LogLevel::Info:    prefix = "[INFO] "; break;
        case LogLevel::Warning: prefix = "[WARN] "; break;
        case LogLevel::Error:   prefix = "[ERR ] "; break;
    }

    const auto formatted = juce::Time::getCurrentTime().formatted("%H:%M:%S ")
                           + prefix + "[" + component + "] " + message;

    const juce::ScopedLock sl(lock_);
    if (fileLogger_ != nullptr)
        fileLogger_->logMessage(formatted);

    DBG(formatted);

    if (listener_)
        listener_(level, formatted);
}

void Logger::info(const juce::String& component, const juce::String& message)
{
    log(LogLevel::Info, component, message);
}

void Logger::warning(const juce::String& component, const juce::String& message)
{
    log(LogLevel::Warning, component, message);
}

void Logger::error(const juce::String& component, const juce::String& message)
{
    log(LogLevel::Error, component, message);
}

juce::File Logger::getLogFile() const
{
    const juce::ScopedLock sl(lock_);
    return fileLogger_ != nullptr ? fileLogger_->getLogFile() : juce::File();
}

void Logger::setListener(LogListener listener)
{
    const juce::ScopedLock sl(lock_);
    listener_ = std::move(listener);
}

} // namespace KeyStudio
