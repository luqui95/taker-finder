#include "OpenverseSource.h"
#include "SampleMetadataHelper.h"
#include "Net/HttpClient.h"

namespace taker
{

juce::String OpenverseSource::getName() const
{
    return "Openverse";
}

SourceStatus OpenverseSource::getStatus() const
{
    return { true, false, getName(), "API publica de Openverse lista (sin API Key)" };
}

SourceStatus OpenverseSource::getLastSearchStatus() const
{
    return lastStatus;
}

std::vector<SampleItem> OpenverseSource::search(const SearchFilter& filter)
{
    std::vector<SampleItem> results;

    if (filter.sourceName != "All" && !filter.sourceName.equalsIgnoreCase(getName()))
        return results;

    juce::URL url("https://api.openverse.org/v1/audio/");
    url = url.withParameter("q", SampleMetadataHelper::buildCombinedSearchQuery(filter))
             .withParameter("page_size", "20");

    if (filter.sampleType == "FX")
        url = url.withParameter("category", "sound_effect");
    else if (filter.sampleType == "Loops" || filter.sampleType == "Melodies" || filter.sampleType == "Vocals")
        url = url.withParameter("category", "music");

    const auto resp = HttpClient::getJson(url);
    if (!resp.ok)
    {
        lastStatus = { false, true, getName(), resp.errorMessage };
        return results;
    }

    const auto* rootObj = resp.json.getDynamicObject();
    if (rootObj == nullptr)
    {
        lastStatus = { false, true, getName(), "Respuesta inesperada de Openverse" };
        return results;
    }

    const auto* arr = rootObj->getProperty("results").getArray();
    if (arr == nullptr)
    {
        lastStatus = { true, false, getName(), "Openverse: 0 resultados" };
        return results;
    }

    int rawCount = 0;
    for (const auto& entry : *arr)
    {
        const auto* obj = entry.getDynamicObject();
        if (obj == nullptr)
            continue;

        const auto audioUrl = obj->getProperty("audio_url").toString().trim();
        if (audioUrl.isEmpty())
            continue;

        ++rawCount;
        SampleItem item;
        item.id = obj->getProperty("id").toString();
        item.title = obj->getProperty("title").toString().trim();
        if (item.title.isEmpty())
            item.title = "Openverse Audio " + item.id.substring(0, 8);

        item.author = obj->getProperty("creator").toString().trim();
        if (item.author.isEmpty())
            item.author = "Unknown";

        item.sourceName = getName();
        item.sourceUrl = obj->getProperty("foreign_landing_url").toString();
        item.previewUrl = audioUrl;
        item.downloadUrl = audioUrl;

        item.fileExtension = obj->getProperty("filetype").toString().trim().toLowerCase();
        if (item.fileExtension.isEmpty())
        {
            const auto subPath = juce::URL(audioUrl).getSubPath();
            const auto pathExt = subPath.containsChar('.') ? subPath.fromLastOccurrenceOf(".", false, false).toLowerCase() : juce::String{};
            item.fileExtension = (pathExt.length() >= 2 && pathExt.length() <= 5) ? pathExt : "mp3";
        }

        const double durationMs = static_cast<double>(obj->getProperty("duration"));
        item.durationSeconds = durationMs > 0.0 ? (durationMs / 1000.0) : 0.0;

        const auto lic = obj->getProperty("license").toString().toUpperCase();
        const auto licVer = obj->getProperty("license_version").toString();
        item.licenseName = lic.isNotEmpty() ? ("CC " + lic + (licVer.isNotEmpty() ? (" " + licVer) : "")) : "Openverse";
        item.licenseUrl = obj->getProperty("license_url").toString();

        juce::String tagText = item.title;
        if (const auto* tagsArr = obj->getProperty("tags").getArray())
        {
            for (const auto& t : *tagsArr)
            {
                if (const auto* tObj = t.getDynamicObject())
                    tagText += " " + tObj->getProperty("name").toString();
            }
        }

        item.bpm = SampleMetadataHelper::extractBpmFromText(tagText);
        item.musicalKey = SampleMetadataHelper::extractKeyFromText(tagText);
        item.instrument = SampleMetadataHelper::extractTokenMatch(tagText, SampleMetadataHelper::knownInstruments());
        item.sampleType = SampleMetadataHelper::extractSampleTypeFromText(tagText);
        if (item.sampleType == "--")
        {
            const auto cat = obj->getProperty("category").toString();
            if (cat == "sound_effect")
                item.sampleType = "FX";
        }
        item.category = SampleMetadataHelper::extractTokenMatch(tagText, SampleMetadataHelper::knownCategories());
        item.analysisStatus = (item.bpm > 0 || item.musicalKey != "--") ? AnalysisStatus::MetadataOnly : AnalysisStatus::Unanalyzed;

        const bool filterStrictBpmOrKey = filter.hasActiveBpmFilter() || filter.musicalKey != "All";
        if (filterStrictBpmOrKey && !SampleMetadataHelper::matchesFilter(item, filter, false))
            continue;

        results.push_back(std::move(item));
    }

    if (results.empty() && rawCount > 0 && (filter.hasActiveBpmFilter() || filter.musicalKey != "All"))
    {
        lastStatus = {
            true,
            false,
            getName(),
            "Openverse devolvio " + juce::String(rawCount) + " audios, pero sin BPM/Key en metadatos (usa Freesound para filtro estricto)"
        };
    }
    else
    {
        lastStatus = { true, false, getName(), "Openverse: " + juce::String(results.size()) + " resultados" };
    }

    return results;
}

} // namespace taker
