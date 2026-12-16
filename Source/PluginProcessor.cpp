#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Core/SampleMetadataHelper.h"
#include "Net/HttpClient.h"
#include <array>
#include <iterator>

TakerFinderAudioProcessor::TakerFinderAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      freesoundSource(taker::SourceCredentials::load())
{
}

TakerFinderAudioProcessor::~TakerFinderAudioProcessor()
{
    aliveFlag->store(false);
    networkPool.removeAllJobs(true, 3000);
    previewPlayer.stop();
    getTempPreviewDirectory().deleteRecursively();
}

juce::File TakerFinderAudioProcessor::getTempPreviewDirectory()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("TakerFinder_Preview");
}

const juce::String TakerFinderAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool TakerFinderAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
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
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet().isDisabled();
}

void TakerFinderAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    // Generator sin entrada de audio: limpiar el buffer antes de mezclar la preescucha
    buffer.clear();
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

taker::SourceCredentials TakerFinderAudioProcessor::getCredentials() const
{
    return freesoundSource.getCredentials();
}

juce::Result TakerFinderAudioProcessor::saveCredentials(const taker::SourceCredentials& creds)
{
    const auto res = creds.save();
    if (res.wasOk())
        freesoundSource.setCredentials(creds);
    return res;
}

juce::String TakerFinderAudioProcessor::getAuthHeadersForSource(const juce::String& sourceName) const
{
    if (sourceName.equalsIgnoreCase(freesoundSource.getName()))
        return freesoundSource.getDownloadAuthHeaders();
    return {};
}

void TakerFinderAudioProcessor::searchSamplesAsync(
    const taker::SearchFilter& filter,
    std::function<void(std::vector<taker::SampleItem>, juce::String)> onComplete)
{
    const uint64_t myGen = ++searchGeneration;
    const auto alive = aliveFlag;
    const auto cacheRoot = localCacheSource.getCacheDirectory();

    networkPool.addJob([this, filter, myGen, alive, cacheRoot, cb = std::move(onComplete)]() mutable
    {
        if (!alive->load() || myGen != searchGeneration.load())
            return;

        std::vector<taker::SampleItem> combined;
        juce::StringArray statusNotes;

        // 1. Busqueda local inmediata
        if (filter.sourceName == "All" || filter.sourceName.equalsIgnoreCase(localCacheSource.getName()))
        {
            auto localItems = localCacheSource.search(filter);
            statusNotes.add("Local: " + juce::String(localItems.size()));
            combined.insert(combined.end(),
                            std::make_move_iterator(localItems.begin()),
                            std::make_move_iterator(localItems.end()));
        }

        // 2. Fuentes online oficiales
        const std::array<taker::ISampleSource*, 4> onlineSources {
            &openverseSource,
            &freesoundSource,
            &wikimediaSource,
            &archiveSource
        };

        for (auto* src : onlineSources)
        {
            if (!alive->load() || myGen != searchGeneration.load())
                return;

            if (filter.sourceName != "All" && !filter.sourceName.equalsIgnoreCase(src->getName()))
                continue;

            auto items = src->search(filter);
            const auto st = src->getLastSearchStatus();
            statusNotes.add(st.summary);

            // Vincular si el archivo ya fue descargado previamente (sin duplicar copias)
            for (auto& item : items)
            {
                const auto expectedLocal = taker::SampleMetadataHelper::resolveCacheFilePath(cacheRoot, item);
                if (expectedLocal.existsAsFile() && expectedLocal.getSize() > 0)
                {
                    item.localFile = expectedLocal;
                    item.isCached = true;
                }
            }

            combined.insert(combined.end(),
                            std::make_move_iterator(items.begin()),
                            std::make_move_iterator(items.end()));
        }

        // 3. Looperman (informativo / conforme a Terminos de Uso)
        if (filter.sourceName.equalsIgnoreCase(loopermanSource.getName()))
            statusNotes.add(loopermanSource.getStatus().summary);

        if (!alive->load() || myGen != searchGeneration.load())
            return;

        const auto summaryText = statusNotes.joinIntoString("  |  ");
        juce::MessageManager::callAsync([alive, this, myGen, results = std::move(combined), summaryText, callback = std::move(cb)]() mutable
        {
            if (!alive->load() || myGen != searchGeneration.load())
                return;

            if (callback)
                callback(std::move(results), summaryText);
        });
    });
}

void TakerFinderAudioProcessor::previewSampleAsync(
    const taker::SampleItem& item,
    std::function<void(juce::Result)> onComplete)
{
    if (item.hasValidLocalFile())
    {
        const bool ok = previewPlayer.loadAndPlay(item.localFile);
        if (onComplete)
            onComplete(ok ? juce::Result::ok() : juce::Result::fail("No se pudo decodificar el archivo local"));
        return;
    }

    if (!item.hasRemotePreview())
    {
        if (onComplete)
            onComplete(juce::Result::fail("Este resultado no tiene URL de preview disponible"));
        return;
    }

    const uint64_t myPreviewGen = ++previewGeneration;
    const auto alive = aliveFlag;
    const auto ext = item.fileExtension.trim().isNotEmpty() ? item.fileExtension.trimCharactersAtStart(".").toLowerCase() : "mp3";
    const auto tempDir = getTempPreviewDirectory();
    const auto tempFile = tempDir.getChildFile("preview_" + juce::String(myPreviewGen) + "." + ext);

    networkPool.addJob([this, item, myPreviewGen, alive, tempDir, tempFile, cb = std::move(onComplete)]() mutable
    {
        if (!alive->load() || myPreviewGen != previewGeneration.load())
            return;

        const auto dlRes = taker::HttpClient::downloadToFile(juce::URL(item.previewUrl), tempFile, {}, 15000);

        if (!alive->load() || myPreviewGen != previewGeneration.load())
        {
            tempFile.deleteFile();
            return;
        }

        juce::MessageManager::callAsync([alive, this, myPreviewGen, tempDir, tempFile, dlRes, callback = std::move(cb)]() mutable
        {
            if (!alive->load() || myPreviewGen != previewGeneration.load())
            {
                tempFile.deleteFile();
                return;
            }

            if (dlRes.failed())
            {
                if (callback)
                    callback(dlRes);
                return;
            }

            const bool loaded = previewPlayer.loadAndPlay(tempFile);

            // Limpiar previews temporales anteriores para no acumular copias en disco
            for (const auto& oldFile : tempDir.findChildFiles(juce::File::findFiles, false))
            {
                if (oldFile != tempFile)
                    oldFile.deleteFile();
            }

            if (callback)
                callback(loaded ? juce::Result::ok() : juce::Result::fail("Formato de audio no soportado para preview"));
        });
    });
}

void TakerFinderAudioProcessor::downloadSampleAsync(
    const taker::SampleItem& item,
    std::function<void(juce::Result, juce::File)> onComplete)
{
    if (item.hasValidLocalFile())
    {
        if (onComplete)
            onComplete(juce::Result::ok(), item.localFile);
        return;
    }

    const auto destFile = taker::SampleMetadataHelper::resolveCacheFilePath(localCacheSource.getCacheDirectory(), item);
    if (destFile.existsAsFile() && destFile.getSize() > 0)
    {
        if (onComplete)
            onComplete(juce::Result::ok(), destFile);
        return;
    }

    if (!item.canDownloadRemote())
    {
        if (onComplete)
            onComplete(juce::Result::fail("URL de descarga no disponible"), {});
        return;
    }

    const auto alive = aliveFlag;
    const auto authHeaders = getAuthHeadersForSource(item.sourceName);

    networkPool.addJob([item, destFile, authHeaders, alive, cb = std::move(onComplete)]() mutable
    {
        if (!alive->load())
            return;

        const auto res = taker::HttpClient::downloadToFile(juce::URL(item.downloadUrl), destFile, authHeaders, 30000);

        if (!alive->load())
            return;

        juce::MessageManager::callAsync([alive, res, destFile, callback = std::move(cb)]() mutable
        {
            if (!alive->load())
                return;

            if (callback)
                callback(res, res.wasOk() ? destFile : juce::File{});
        });
    });
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TakerFinderAudioProcessor();
}
