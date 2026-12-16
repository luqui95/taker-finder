#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Core/LocalCacheSource.h"
#include "Core/OpenverseSource.h"
#include "Core/WikimediaCommonsSource.h"
#include "Core/InternetArchiveSource.h"
#include "Core/FreesoundSource.h"
#include "Core/LoopermanSource.h"
#include "Core/SourceCredentials.h"
#include "Audio/PreviewPlayer.h"
#include <atomic>
#include <functional>
#include <memory>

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
    taker::FreesoundSource& getFreesoundSource() noexcept { return freesoundSource; }
    taker::PreviewPlayer& getPreviewPlayer() noexcept { return previewPlayer; }

    taker::SourceCredentials getCredentials() const;
    juce::Result saveCredentials(const taker::SourceCredentials& creds);

    void searchSamplesAsync(
        const taker::SearchFilter& filter,
        std::function<void(std::vector<taker::SampleItem>, juce::String)> onComplete);

    void previewSampleAsync(
        const taker::SampleItem& item,
        std::function<void(juce::Result)> onComplete);

    void downloadSampleAsync(
        const taker::SampleItem& item,
        std::function<void(juce::Result, juce::File)> onComplete);

private:
    juce::String getAuthHeadersForSource(const juce::String& sourceName) const;
    static juce::File getTempPreviewDirectory();

    taker::LocalCacheSource localCacheSource;
    taker::OpenverseSource openverseSource;
    taker::WikimediaCommonsSource wikimediaSource;
    taker::InternetArchiveSource archiveSource;
    taker::FreesoundSource freesoundSource;
    taker::LoopermanSource loopermanSource;
    taker::PreviewPlayer previewPlayer;

    juce::ThreadPool networkPool { 2 };
    std::atomic<uint64_t> searchGeneration { 0 };
    std::atomic<uint64_t> previewGeneration { 0 };
    std::shared_ptr<std::atomic<bool>> aliveFlag { std::make_shared<std::atomic<bool>>(true) };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TakerFinderAudioProcessor)
};
