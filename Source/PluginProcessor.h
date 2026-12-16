#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/LocalCacheSource.h"
#include "Core/LoopermanSource.h"
#include "Audio/PreviewPlayer.h"

class TakerFinderAudioProcessor final : public juce::AudioProcessor
{
public:
    TakerFinderAudioProcessor();
    ~TakerFinderAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    taker::LocalCacheSource& getLocalCacheSource() noexcept { return localCacheSource; }
    taker::LoopermanSource& getLoopermanSource() noexcept { return loopermanSource; }
    taker::PreviewPlayer& getPreviewPlayer() noexcept { return previewPlayer; }

    std::vector<taker::SampleItem> searchSamples(const taker::SearchFilter& filter);

private:
    taker::LocalCacheSource localCacheSource;
    taker::LoopermanSource loopermanSource;
    taker::PreviewPlayer previewPlayer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TakerFinderAudioProcessor)
};
