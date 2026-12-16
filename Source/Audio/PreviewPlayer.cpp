#include "PreviewPlayer.h"

namespace taker
{

PreviewPlayer::PreviewPlayer()
{
    formatManager.registerBasicFormats();
}

PreviewPlayer::~PreviewPlayer()
{
    stop();
    transportSource.setSource(nullptr);
    readerSource.reset();
}

void PreviewPlayer::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const juce::ScopedLock sl(lock);
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    currentBlockSize = samplesPerBlock > 0 ? samplesPerBlock : 512;
    scratchBuffer.setSize(2, currentBlockSize, false, false, true);
    transportSource.prepareToPlay(currentBlockSize, currentSampleRate);
}

void PreviewPlayer::releaseResources()
{
    const juce::ScopedLock sl(lock);
    transportSource.releaseResources();
}

void PreviewPlayer::renderNextBlock(juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples)
{
    const juce::ScopedTryLock sl(lock);
    if (!sl.isLocked() || !transportSource.isPlaying() || numSamples <= 0)
        return;

    const int channels = juce::jmin(2, outputBuffer.getNumChannels());
    if (channels <= 0)
        return;

    if (scratchBuffer.getNumSamples() < numSamples || scratchBuffer.getNumChannels() < channels)
        scratchBuffer.setSize(channels, numSamples, false, false, true);

    scratchBuffer.clear();
    juce::AudioSourceChannelInfo info(&scratchBuffer, 0, numSamples);
    transportSource.getNextAudioBlock(info);

    const float g = gain.load();
    for (int ch = 0; ch < channels; ++ch)
        outputBuffer.addFrom(ch, startSample, scratchBuffer, ch, 0, numSamples, g);

    // Si termino y no esta en loop, detener limpiamente
    if (!looping.load() && transportSource.hasStreamFinished())
        transportSource.stop();
}

bool PreviewPlayer::loadAndPlay(const juce::File& file)
{
    if (!file.existsAsFile())
        return false;

    std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
    if (reader == nullptr)
        return false;

    const double fileRate = reader->sampleRate;
    auto newSource = std::make_unique<juce::AudioFormatReaderSource>(reader.release(), true);
    newSource->setLooping(looping.load());

    const juce::ScopedLock sl(lock);
    transportSource.stop();
    transportSource.setSource(nullptr);
    readerSource = std::move(newSource);
    transportSource.setSource(readerSource.get(), 0, nullptr, fileRate);
    transportSource.prepareToPlay(currentBlockSize, currentSampleRate);
    transportSource.setPosition(0.0);
    transportSource.start();
    currentFile = file;
    return true;
}

void PreviewPlayer::togglePlayPause()
{
    const juce::ScopedLock sl(lock);
    if (readerSource == nullptr)
        return;

    if (transportSource.isPlaying())
    {
        transportSource.stop();
    }
    else
    {
        if (transportSource.hasStreamFinished())
            transportSource.setPosition(0.0);
        transportSource.start();
    }
}

void PreviewPlayer::stop()
{
    const juce::ScopedLock sl(lock);
    transportSource.stop();
    transportSource.setPosition(0.0);
}

void PreviewPlayer::setLooping(bool shouldLoop)
{
    looping.store(shouldLoop);
    const juce::ScopedLock sl(lock);
    if (readerSource != nullptr)
        readerSource->setLooping(shouldLoop);
}

bool PreviewPlayer::isLooping() const noexcept
{
    return looping.load();
}

void PreviewPlayer::setGain(float newGain) noexcept
{
    gain.store(juce::jlimit(0.0f, 1.5f, newGain));
}

float PreviewPlayer::getGain() const noexcept
{
    return gain.load();
}

bool PreviewPlayer::isPlaying() const noexcept
{
    return transportSource.isPlaying();
}

bool PreviewPlayer::hasLoadedFile() const noexcept
{
    const juce::ScopedLock sl(lock);
    return readerSource != nullptr;
}

juce::File PreviewPlayer::getCurrentFile() const
{
    const juce::ScopedLock sl(lock);
    return currentFile;
}

double PreviewPlayer::getCurrentPositionSeconds() const
{
    const juce::ScopedLock sl(lock);
    return transportSource.getCurrentPosition();
}

double PreviewPlayer::getLengthInSeconds() const
{
    const juce::ScopedLock sl(lock);
    return transportSource.getLengthInSeconds();
}

double PreviewPlayer::getNormalizedProgress() const
{
    const juce::ScopedLock sl(lock);
    const double len = transportSource.getLengthInSeconds();
    if (len <= 0.0)
        return 0.0;
    return juce::jlimit(0.0, 1.0, transportSource.getCurrentPosition() / len);
}

} // namespace taker
