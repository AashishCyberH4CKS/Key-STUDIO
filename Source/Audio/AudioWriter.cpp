#include "AudioWriter.h"
#include "../Utilities/Logger.h"

namespace KeyStudio
{

AudioWriter::AudioWriter()
    : juce::Thread("KeyStudioAudioWriter"),
      ringBuffer_(kNumChannels, kRingBufferSamples)
{
    ringBuffer_.clear();
}

AudioWriter::~AudioWriter()
{
    stopSession();
}

bool AudioWriter::startSession(const juce::File& sessionWavFile, double sampleRate)
{
    stopSession();

    if (sampleRate <= 0.0)
        return false;

    auto parent = sessionWavFile.getParentDirectory();
    if (!parent.exists() && !parent.createDirectory())
    {
        const juce::ScopedLock sl(errorLock_);
        lastError_ = "Failed to create session directory: " + parent.getFullPathName();
        return false;
    }

    // Check disk space (require at least 100 MB free)
    const juce::int64 freeBytes = parent.getBytesFreeOnVolume();
    if (freeBytes > 0 && freeBytes < 100LL * 1024LL * 1024LL)
    {
        const juce::ScopedLock sl(errorLock_);
        lastError_ = "Insufficient disk space (< 100 MB free) for recording.";
        return false;
    }

    if (sessionWavFile.existsAsFile())
        sessionWavFile.deleteFile();

    auto outStream = sessionWavFile.createOutputStream();
    if (outStream == nullptr)
    {
        const juce::ScopedLock sl(errorLock_);
        lastError_ = "Cannot open session file for writing: " + sessionWavFile.getFullPathName();
        return false;
    }

    juce::WavAudioFormat wavFormat;
    // Use 32-bit float WAV for lossless internal session capture without quantization
    auto* rawWriter = wavFormat.createWriterFor(
        outStream.get(), sampleRate, kNumChannels, 32, {}, 0);

    if (rawWriter == nullptr)
    {
        const juce::ScopedLock sl(errorLock_);
        lastError_ = "Failed to initialize WAV session writer.";
        return false;
    }

    outStream.release(); // ownership transferred to rawWriter
    writer_.reset(rawWriter);

    sessionFile_ = sessionWavFile;
    sampleRate_ = sampleRate;
    fifo_.reset();
    ringBuffer_.clear();
    totalSamplesWritten_.store(0, std::memory_order_release);
    droppedSamples_.store(0, std::memory_order_release);
    writeError_.store(false, std::memory_order_release);

    {
        const juce::ScopedLock sl(errorLock_);
        lastError_.clear();
    }

    active_.store(true, std::memory_order_release);
    startThread(juce::Thread::Priority::high);

    Logger::getInstance().info("AudioWriter",
        "Started session file: " + sessionFile_.getFullPathName()
        + " (" + juce::String(sampleRate_, 0) + " Hz, 32-bit float stereo)");
    return true;
}

void AudioWriter::stopSession()
{
    if (!active_.load(std::memory_order_acquire) && !isThreadRunning())
        return;

    active_.store(false, std::memory_order_release);
    signalThreadShouldExit();
    dataReadyEvent_.signal();
    stopThread(5000);

    // Drain any final samples remaining in FIFO
    drainFifoToDisk();

    if (writer_ != nullptr)
    {
        writer_->flush();
        writer_.reset();
    }

    Logger::getInstance().info("AudioWriter",
        "Stopped session. Total samples written: "
        + juce::String(totalSamplesWritten_.load(std::memory_order_acquire))
        + ", dropped: " + juce::String(droppedSamples_.load(std::memory_order_acquire)));
}

bool AudioWriter::pushSamples(const float* leftChannel,
                              const float* rightChannel,
                              int numSamples)
{
    if (!active_.load(std::memory_order_acquire) || numSamples <= 0 || leftChannel == nullptr)
        return false;

    const float* right = (rightChannel != nullptr) ? rightChannel : leftChannel;

    const int freeSpace = fifo_.getFreeSpace();
    if (freeSpace < numSamples)
    {
        droppedSamples_.fetch_add(static_cast<juce::int64>(numSamples), std::memory_order_relaxed);
        return false;
    }

    const auto scope = fifo_.write(numSamples);
    if (scope.blockSize1 > 0)
    {
        ringBuffer_.copyFrom(0, scope.startIndex1, leftChannel, scope.blockSize1);
        ringBuffer_.copyFrom(1, scope.startIndex1, right, scope.blockSize1);
    }
    if (scope.blockSize2 > 0)
    {
        ringBuffer_.copyFrom(0, scope.startIndex2, leftChannel + scope.blockSize1, scope.blockSize2);
        ringBuffer_.copyFrom(1, scope.startIndex2, right + scope.blockSize1, scope.blockSize2);
    }

    dataReadyEvent_.signal();
    return true;
}

void AudioWriter::run()
{
    int flushCounter = 0;
    while (!threadShouldExit())
    {
        dataReadyEvent_.wait(25);
        drainFifoToDisk();

        // Periodically flush to disk (~every 2 seconds) for crash resilience
        if (++flushCounter >= 80 && writer_ != nullptr)
        {
            writer_->flush();
            flushCounter = 0;
        }
    }
}

void AudioWriter::drainFifoToDisk()
{
    if (writer_ == nullptr)
        return;

    const int ready = fifo_.getNumReady();
    if (ready <= 0)
        return;

    const auto scope = fifo_.read(ready);

    auto writeBlock = [this](int startIdx, int count) -> bool
    {
        if (count <= 0)
            return true;

        const float* channels[2] = {
            ringBuffer_.getReadPointer(0, startIdx),
            ringBuffer_.getReadPointer(1, startIdx)
        };

        if (!writer_->writeFromFloatArrays(channels, kNumChannels, count))
        {
            writeError_.store(true, std::memory_order_release);
            const juce::ScopedLock sl(errorLock_);
            lastError_ = "Disk write failed while recording audio.";
            return false;
        }

        totalSamplesWritten_.fetch_add(static_cast<juce::int64>(count), std::memory_order_release);
        return true;
    };

    if (writeBlock(scope.startIndex1, scope.blockSize1))
        writeBlock(scope.startIndex2, scope.blockSize2);
}

juce::String AudioWriter::getLastError() const
{
    const juce::ScopedLock sl(errorLock_);
    return lastError_;
}

juce::File AudioWriter::getSessionFile() const
{
    return sessionFile_;
}

bool AudioWriter::repairUnfinalizedWavFile(const juce::File& wavFile)
{
    if (!wavFile.existsAsFile())
        return false;

    const juce::int64 fileSize = wavFile.getSize();
    if (fileSize <= 44)
        return false;

    juce::FileInputStream in(wavFile);
    if (!in.openedOk())
        return false;

    char header[44] = {};
    if (in.read(header, 44) != 44)
        return false;

    if (std::memcmp(header, "RIFF", 4) != 0 || std::memcmp(header + 8, "WAVE", 4) != 0)
        return false;

    // Close input stream before opening for write
    in.~FileInputStream();

    // Update RIFF chunk size (fileSize - 8) and data chunk size (fileSize - 44)
    juce::FileOutputStream out(wavFile);
    if (!out.openedOk())
        return false;

    const auto riffSize = static_cast<juce::uint32>(fileSize - 8);
    const auto dataSize = static_cast<juce::uint32>(fileSize - 44);

    out.setPosition(4);
    out.write(&riffSize, 4);
    out.setPosition(40);
    out.write(&dataSize, 4);
    out.flush();
    return true;
}

} // namespace KeyStudio
