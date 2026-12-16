#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <iterator>

TakerFinderAudioProcessor::TakerFinderAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
}

TakerFinderAudioProcessor::~TakerFinderAudioProcessor() = default;

const juce::String TakerFinderAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool TakerFinderAudioProcessor::acceptsMidi() const
{
    return false;
}

bool TakerFinderAudioProcessor::producesMidi() const
{
    return false;
}

bool TakerFinderAudioProcessor::isMidiEffect() const
{
    return false;
}

double TakerFinderAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int TakerFinderAudioProcessor::getNumPrograms()
{
    return 1;
}

int TakerFinderAudioProcessor::getCurrentProgram()
{
    return 0;
}

void TakerFinderAudioProcessor::setCurrentProgram(int index)
{
    juce::ignoreUnused(index);
}

const juce::String TakerFinderAudioProcessor::getProgramName(int index)
{
    juce::ignoreUnused(index);
    return {};
}

void TakerFinderAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName);
}

void TakerFinderAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    previewPlayer.prepareToPlay(sampleRate, samplesPerBlock);
}

void TakerFinderAudioProcessor::releaseResources()
{
    previewPlayer.releaseResources();
}

bool TakerFinderAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != juce::AudioChannelSet::stereo())
        return false;

    const auto mainIn = layouts.getMainInputChannelSet();
    return mainIn == juce::AudioChannelSet::disabled() || mainIn == juce::AudioChannelSet::stereo();
}

void TakerFinderAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    previewPlayer.renderNextBlock(buffer, 0, buffer.getNumSamples());
}

bool TakerFinderAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* TakerFinderAudioProcessor::createEditor()
{
    return new TakerFinderAudioProcessorEditor(*this);
}

void TakerFinderAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    juce::XmlElement state("TakerFinderState");
    state.setAttribute("cacheDir", localCacheSource.getCacheDirectory().getFullPathName());
    state.setAttribute("previewGain", static_cast<double>(previewPlayer.getGain()));
    state.setAttribute("previewLoop", previewPlayer.isLooping());
    copyXmlToBinary(state, destData);
}

void TakerFinderAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    const std::unique_ptr<juce::XmlElement> state(getXmlFromBinary(data, sizeInBytes));
    if (state != nullptr && state->hasTagName("TakerFinderState"))
    {
        const auto dirPath = state->getStringAttribute("cacheDir");
        if (dirPath.isNotEmpty())
            localCacheSource.setCacheDirectory(juce::File(dirPath));

        previewPlayer.setGain(static_cast<float>(state->getDoubleAttribute("previewGain", 0.85)));
        previewPlayer.setLooping(state->getBoolAttribute("previewLoop", true));
    }
}

std::vector<taker::SampleItem> TakerFinderAudioProcessor::searchSamples(const taker::SearchFilter& filter)
{
    std::vector<taker::SampleItem> combined;

    if (filter.sourceName == "All" || filter.sourceName == localCacheSource.getName())
    {
        auto localResults = localCacheSource.search(filter);
        combined.insert(combined.end(),
                        std::make_move_iterator(localResults.begin()),
                        std::make_move_iterator(localResults.end()));
    }

    if (filter.sourceName == "All" || filter.sourceName == loopermanSource.getName())
    {
        auto loopermanResults = loopermanSource.search(filter);
        combined.insert(combined.end(),
                        std::make_move_iterator(loopermanResults.begin()),
                        std::make_move_iterator(loopermanResults.end()));
    }

    return combined;
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TakerFinderAudioProcessor();
}
