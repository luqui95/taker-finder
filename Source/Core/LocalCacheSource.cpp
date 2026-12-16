#include "LocalCacheSource.h"
#include "SampleMetadataHelper.h"
#include <algorithm>
#include <cmath>

namespace taker
{

LocalCacheSource::LocalCacheSource()
    : cacheDirectory(getDefaultCacheDirectory())
{
    formatManager.registerBasicFormats();
    if (!cacheDirectory.exists())
        cacheDirectory.createDirectory();
}

juce::File LocalCacheSource::getDefaultCacheDirectory()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("TakerFinder")
        .getChildFile("Samples");
}

juce::String LocalCacheSource::getName() const
{
    return "Local Cache";
}

SourceStatus LocalCacheSource::getStatus() const
{
    const bool exists = cacheDirectory.isDirectory();
    return {
        exists,
        false,
        getName(),
        exists ? ("Carpeta activa: " + cacheDirectory.getFullPathName())
               : ("Carpeta no disponible: " + cacheDirectory.getFullPathName())
    };
}

void LocalCacheSource::setCacheDirectory(const juce::File& directory)
{
    if (directory != juce::File{})
    {
        cacheDirectory = directory;
        if (!cacheDirectory.exists())
            cacheDirectory.createDirectory();
    }
}

juce::File LocalCacheSource::getCacheDirectory() const
{
    return cacheDirectory;
}

std::vector<SampleItem> LocalCacheSource::search(const SearchFilter& filter)
{
    std::vector<SampleItem> results;

    if (!cacheDirectory.isDirectory())
        return results;

    if (filter.sourceName != "All" && !filter.sourceName.equalsIgnoreCase(getName()))
        return results;

    const auto files = cacheDirectory.findChildFiles(
        juce::File::findFiles,
        true,
        "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");

    results.reserve(static_cast<size_t>(files.size()));
    for (const auto& file : files)
    {
        auto item = buildItemFromFile(file);
        if (SampleMetadataHelper::matchesFilter(item, filter, true))
            results.push_back(std::move(item));
    }

    std::sort(results.begin(), results.end(), [](const SampleItem& a, const SampleItem& b)
    {
        return a.title.compareNatural(b.title) < 0;
    });

    return results;
}

SampleItem LocalCacheSource::buildItemFromFile(const juce::File& file)
{
    SampleItem item;
    item.id = file.getFullPathName();
    item.title = file.getFileNameWithoutExtension();
    item.author = "Local";
    item.sourceName = getName();
    item.localFile = file;
    item.fileExtension = file.getFileExtension().trimCharactersAtStart(".").toLowerCase();
    item.licenseName = "Local";
    item.isCached = true;

    const auto name = item.title;
    item.bpm = SampleMetadataHelper::extractBpmFromText(name);
    item.musicalKey = SampleMetadataHelper::extractKeyFromText(name);
    item.instrument = SampleMetadataHelper::extractTokenMatch(name, SampleMetadataHelper::knownInstruments());
    item.sampleType = SampleMetadataHelper::extractSampleTypeFromText(name);
    item.category = SampleMetadataHelper::extractTokenMatch(name, SampleMetadataHelper::knownCategories());

    if (item.category == "--")
    {
        const auto parentName = file.getParentDirectory().getFileName();
        if (parentName.isNotEmpty() && file.getParentDirectory() != cacheDirectory)
            item.category = parentName;
    }

    if (item.bpm > 0 || item.musicalKey != "--")
        item.analysisStatus = AnalysisStatus::MetadataOnly;
    else
        item.analysisStatus = AnalysisStatus::Unanalyzed;

    if (std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file)); reader != nullptr)
    {
        if (reader->sampleRate > 0.0)
            item.durationSeconds = static_cast<double>(reader->lengthInSamples) / reader->sampleRate;
    }

    return item;
}

juce::Result LocalCacheSource::createDiagnosticTestWav()
{
    if (!cacheDirectory.exists() && !cacheDirectory.createDirectory())
        return juce::Result::fail("No se pudo crear la carpeta de cache: " + cacheDirectory.getFullPathName());

    const auto outFile = cacheDirectory.getChildFile("TAKER_DIAG_120BPM_Cmin_Synth_Loop.wav");
    if (outFile.existsAsFile())
        return juce::Result::ok();

    std::unique_ptr<juce::OutputStream> stream(outFile.createOutputStream());
    if (stream == nullptr)
        return juce::Result::fail("No se pudo abrir archivo para escritura: " + outFile.getFullPathName());

    juce::WavAudioFormat wavFormat;
    auto options = juce::AudioFormatWriterOptions()
        .withSampleRate(44100.0)
        .withNumChannels(2)
        .withBitsPerSample(16);

    auto writer = wavFormat.createWriterFor(stream, options);
    if (writer == nullptr)
        return juce::Result::fail("No se pudo inicializar el codificador WAV.");

    constexpr double sampleRate = 44100.0;
    constexpr int numSamples = 44100 * 4;
    juce::AudioBuffer<float> buffer(2, numSamples);

    constexpr double freqs[3] = { 261.6256, 311.1270, 391.9954 };
    constexpr double beatFreq = 4.0;

    for (int i = 0; i < numSamples; ++i)
    {
        const double t = static_cast<double>(i) / sampleRate;
        const double pulsePhase = std::fmod(t * beatFreq, 1.0);
        const double env = std::exp(-pulsePhase * 6.5) * (1.0 - std::exp(-pulsePhase * 120.0));

        double sample = 0.0;
        for (double f : freqs)
            sample += std::sin(juce::MathConstants<double>::twoPi * f * t);

        const float val = static_cast<float>(sample * 0.16 * env);
        buffer.setSample(0, i, val);
        buffer.setSample(1, i, val);
    }

    if (!writer->writeFromAudioSampleBuffer(buffer, 0, numSamples))
        return juce::Result::fail("Error escribiendo muestras WAV en disco.");

    return juce::Result::ok();
}

} // namespace taker
