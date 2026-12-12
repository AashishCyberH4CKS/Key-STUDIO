#pragma once

#include <juce_core/juce_core.h>
#include <functional>

namespace KeyStudio
{

enum class LogLevel
{
    Info,
    Warning,
    Error
};

class Logger
{
public:
    static Logger& getInstance();

    void initialise(const juce::File& logDirectory);
    void log(LogLevel level, const juce::String& component, const juce::String& message);

    void info(const juce::String& component, const juce::String& message);
    void warning(const juce::String& component, const juce::String& message);
    void error(const juce::String& component, const juce::String& message);

    juce::File getLogFile() const;

    using LogListener = std::function<void(LogLevel, const juce::String&)>;
    void setListener(LogListener listener);

private:
    Logger() = default;
    ~Logger() = default;
    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;

    juce::CriticalSection lock_;
    std::unique_ptr<juce::FileLogger> fileLogger_;
    LogListener listener_;
};

} // namespace KeyStudio
