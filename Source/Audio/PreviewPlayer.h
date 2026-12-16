#pragma once

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>

namespace taker
{

class PreviewPlayer
{
public:
    PreviewPlayer();
    ~PreviewPlayer();

    void prepareToPlay(double sampleRate, int samplesPerBlock);
    void releaseResources();
    void renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples);

    bool loadAndPlay(const juce::File& file);
    void togglePlayPause();
    void stop();

    void setLooping(bool shouldLoop);
    bool isLooping() const noexcept;

    void setGain(float newGain) noexcept;
    float getGain() const noexcept;

    bool isPlaying() const noexcept;
    bool hasLoadedFile() const noexcept;
    juce::File getCurrentFile() const;
    double getCurrentPositionSeconds() const;
    double getLengthInSeconds() const;
    double getNormalizedProgress() const;

private:
    juce::CriticalSection lock;
    juce::AudioFormatManager formatManager;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transportSource;
    juce::AudioBuffer<float> scratchBuffer;

    juce::File currentFile;
    std::atomic<bool> looping { true };
    std::atomic<float> gain { 0.85f };
    double currentSampleRate = 44100.0;
    int currentBlockSize = 512;
};

} // namespace taker
