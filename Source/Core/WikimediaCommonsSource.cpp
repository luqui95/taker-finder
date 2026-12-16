#include "WikimediaCommonsSource.h"
#include "SampleMetadataHelper.h"
#include "Net/HttpClient.h"

namespace taker
{

juce::String WikimediaCommonsSource::getName() const
{
    return "Wikimedia";
}

SourceStatus WikimediaCommonsSource::getStatus() const
{
    return { true, false, getName(), "API publica de Wikimedia Commons lista (sin API Key)" };
}

SourceStatus WikimediaCommonsSource::getLastSearchStatus() const
{
    return lastStatus;
}

std::vector<SampleItem> WikimediaCommonsSource::search(const SearchFilter& filter)
{
    std::vector<SampleItem> results;

    if (filter.sourceName != "All" && !filter.sourceName.equalsIgnoreCase(getName()))
        return results;

    const auto queryTerms = SampleMetadataHelper::buildCombinedSearchQuery(filter) + " filetype:audio";

    juce::URL url("https://commons.wikimedia.org/w/api.php");
    url = url.withParameter("action", "query")
             .withParameter("format", "json")
             .withParameter("generator", "search")
             .withParameter("gsrnamespace", "6")
             .withParameter("gsrlimit", "20")
             .withParameter("gsrsearch", queryTerms)
             .withParameter("prop", "imageinfo")
             .withParameter("iiprop", "url|size|mime|extmetadata");

    const auto resp = HttpClient::getJson(url);
    if (!resp.ok)
    {
        lastStatus = { false, true, getName(), resp.errorMessage };
        return results;
    }

    const auto* rootObj = resp.json.getDynamicObject();
    const auto* queryObj = rootObj != nullptr ? rootObj->getProperty("query").getDynamicObject() : nullptr;
    const auto* pagesObj = queryObj != nullptr ? queryObj->getProperty("pages").getDynamicObject() : nullptr;

    if (pagesObj == nullptr)
    {
        lastStatus = { true, false, getName(), "Wikimedia: 0 resultados" };
        return results;
    }

    static const juce::StringArray supportedExts { "wav", "aif", "aiff", "flac", "ogg", "mp3" };
    int rawCount = 0;

    for (const auto& kv : pagesObj->getProperties())
    {
        const auto* pageObj = kv.value.getDynamicObject();
        if (pageObj == nullptr)
            continue;

        const auto* infoArr = pageObj->getProperty("imageinfo").getArray();
        if (infoArr == nullptr || infoArr->isEmpty())
            continue;

        const auto* infoObj = (*infoArr)[0].getDynamicObject();
        if (infoObj == nullptr)
            continue;

        const auto fileUrl = infoObj->getProperty("url").toString().trim();
        if (fileUrl.isEmpty())
            continue;

        const auto subPath = juce::URL(fileUrl).getSubPath();
        const auto ext = subPath.containsChar('.') ? subPath.fromLastOccurrenceOf(".", false, false).toLowerCase() : juce::String{};
        if (!supportedExts.contains(ext))
            continue;

        ++rawCount;
        SampleItem item;
        item.id = pageObj->getProperty("pageid").toString();

        auto rawTitle = pageObj->getProperty("title").toString();
        if (rawTitle.startsWithIgnoreCase("File:"))
            rawTitle = rawTitle.substring(5);
        const int dotPos = rawTitle.lastIndexOfChar('.');
        if (dotPos > 0)
            rawTitle = rawTitle.substring(0, dotPos);
        item.title = rawTitle.trim();

        item.sourceName = getName();
        item.sourceUrl = infoObj->getProperty("descriptionurl").toString();
        item.previewUrl = fileUrl;
        item.downloadUrl = fileUrl;
        item.fileExtension = ext;
        item.author = "Wikimedia Contributor";
        item.licenseName = "Wikimedia";

        if (const auto* metaObj = infoObj->getProperty("extmetadata").getDynamicObject())
        {
            if (const auto* artistObj = metaObj->getProperty("Artist").getDynamicObject())
            {
                const auto artist = SampleMetadataHelper::stripHtmlTags(artistObj->getProperty("value").toString());
                if (artist.isNotEmpty())
                    item.author = artist;
            }
            if (const auto* licObj = metaObj->getProperty("LicenseShortName").getDynamicObject())
            {
                const auto lic = SampleMetadataHelper::stripHtmlTags(licObj->getProperty("value").toString());
                if (lic.isNotEmpty())
                    item.licenseName = lic;
            }
            if (const auto* licUrlObj = metaObj->getProperty("LicenseUrl").getDynamicObject())
                item.licenseUrl = licUrlObj->getProperty("value").toString().trim();
        }

        item.bpm = SampleMetadataHelper::extractBpmFromText(item.title);
        item.musicalKey = SampleMetadataHelper::extractKeyFromText(item.title);
        item.instrument = SampleMetadataHelper::extractTokenMatch(item.title, SampleMetadataHelper::knownInstruments());
        item.sampleType = SampleMetadataHelper::extractSampleTypeFromText(item.title);
        item.category = SampleMetadataHelper::extractTokenMatch(item.title, SampleMetadataHelper::knownCategories());
        item.analysisStatus = (item.bpm > 0 || item.musicalKey != "--") ? AnalysisStatus::MetadataOnly : AnalysisStatus::Unanalyzed;

        if ((filter.hasActiveBpmFilter() || filter.musicalKey != "All")
            && !SampleMetadataHelper::matchesFilter(item, filter, false))
        {
            continue;
        }

        results.push_back(std::move(item));
    }

    if (results.empty() && rawCount > 0 && (filter.hasActiveBpmFilter() || filter.musicalKey != "All"))
        lastStatus = { true, false, getName(), "Wikimedia: " + juce::String(rawCount) + " audios sin BPM/Key en metadatos" };
    else
        lastStatus = { true, false, getName(), "Wikimedia: " + juce::String(results.size()) + " resultados" };

    return results;
}

} // namespace taker
