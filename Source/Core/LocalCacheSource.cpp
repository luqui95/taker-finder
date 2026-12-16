#include "LocalCacheSource.h"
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
        if (matchesFilter(item, filter))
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
    item.isCached = true;

    const auto name = item.title;
    item.bpm = extractBpmFromName(name);
    item.musicalKey = extractKeyFromName(name);

    static const juce::StringArray instruments {
        "Drums", "Kick", "Snare", "HiHat", "808", "Bass", "Synth", "Piano", "Keys", "Guitar", "Vocal", "Pad", "Lead", "FX"
    };
    item.instrument = extractTokenMatch(name, instruments);

    static const juce::StringArray categories {
        "Trap", "HipHop", "LoFi", "Drill", "House", "Techno", "RnB", "Pop", "Loop", "One-Shot"
    };
    item.category = extractTokenMatch(name, categories);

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

int LocalCacheSource::extractBpmFromName(const juce::String& name)
{
    const auto tokens = juce::StringArray::fromTokens(name, " _-()[]", "");
    for (int i = 0; i < tokens.size(); ++i)
    {
        const auto token = tokens[i].toLowerCase();
        if (token.endsWith("bpm"))
        {
            const int val = token.dropLastCharacters(3).getIntValue();
            if (val >= 40 && val <= 250)
                return val;
        }
        if (token == "bpm" && i > 0)
        {
            const int val = tokens[i - 1].getIntValue();
            if (val >= 40 && val <= 250)
                return val;
        }
    }
    return 0;
}

juce::String LocalCacheSource::extractKeyFromName(const juce::String& name)
{
    const auto tokens = juce::StringArray::fromTokens(name, " _-()[]", "");
    static const juce::StringArray keys {
        "C", "C#", "Db", "D", "D#", "Eb", "E", "F", "F#", "Gb", "G", "G#", "Ab", "A", "A#", "Bb", "B"
    };

    for (int i = 0; i < tokens.size(); ++i)
    {
        const auto raw = tokens[i];
        const auto lower = raw.toLowerCase();

        for (const auto& k : keys)
        {
            const auto kl = k.toLowerCase();
            if (lower == kl + "min" || lower == kl + "m" || lower == kl + "minor")
                return k + " Minor";
            if (lower == kl + "maj" || lower == kl + "major")
                return k + " Major";
            if (lower == kl && i + 1 < tokens.size())
            {
                const auto next = tokens[i + 1].toLowerCase();
                if (next == "min" || next == "minor")
                    return k + " Minor";
                if (next == "maj" || next == "major")
                    return k + " Major";
            }
        }
    }

    return "--";
}

juce::String LocalCacheSource::extractTokenMatch(const juce::String& name, const juce::StringArray& candidates)
{
    const auto lowerName = name.toLowerCase();
    for (const auto& candidate : candidates)
    {
        if (lowerName.contains(candidate.toLowerCase()))
            return candidate;
    }
    return "--";
}

bool LocalCacheSource::matchesFilter(const SampleItem& item, const SearchFilter& filter)
{
    if (filter.queryText.trim().isNotEmpty())
    {
        const auto q = filter.queryText.trim().toLowerCase();
        const bool matchText = item.title.toLowerCase().contains(q)
                            || item.instrument.toLowerCase().contains(q)
                            || item.category.toLowerCase().contains(q)
                            || item.musicalKey.toLowerCase().contains(q);
        if (!matchText)
            return false;
    }

    if (filter.musicalKey != "All" && !item.musicalKey.equalsIgnoreCase(filter.musicalKey))
        return false;

    const bool hasBpmRange = (filter.minBpm > 0 || filter.maxBpm < 300);
    if (hasBpmRange)
    {
        if (item.bpm <= 0 || item.bpm < filter.minBpm || item.bpm > filter.maxBpm)
            return false;
    }

    if (filter.instrument != "All" && !item.instrument.equalsIgnoreCase(filter.instrument))
        return false;

    if (filter.category != "All" && !item.category.equalsIgnoreCase(filter.category))
        return false;

    return true;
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

    // 2 compases a 120 BPM = 4.0 segundos exactos a 44100 Hz
    constexpr double sampleRate = 44100.0;
    constexpr int numSamples = 44100 * 4;
    juce::AudioBuffer<float> buffer(2, numSamples);

    // Acorde C menor (C4, Eb4, G4) con envolvente ritmica a corcheas
    constexpr double freqs[3] = { 261.6256, 311.1270, 391.9954 };
    constexpr double beatFreq = 4.0; // 4 pulsos por segundo (corcheas a 120 BPM)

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
