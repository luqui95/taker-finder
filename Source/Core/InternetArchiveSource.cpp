#include "InternetArchiveSource.h"
#include "SampleMetadataHelper.h"
#include "Net/HttpClient.h"

namespace taker
{

juce::String InternetArchiveSource::getName() const
{
    return "Archive.org";
}

SourceStatus InternetArchiveSource::getStatus() const
{
    return { true, false, getName(), "API publica de Internet Archive lista (sin API Key)" };
}

SourceStatus InternetArchiveSource::getLastSearchStatus() const
{
    return lastStatus;
}

double InternetArchiveSource::parseArchiveDuration(const juce::String& rawLength)
{
    const auto trimmed = rawLength.trim();
    if (trimmed.isEmpty())
        return 0.0;

    if (trimmed.containsChar(':'))
    {
        const auto parts = juce::StringArray::fromTokens(trimmed, ":", "");
        if (parts.size() == 2)
            return parts[0].getDoubleValue() * 60.0 + parts[1].getDoubleValue();
        if (parts.size() == 3)
            return parts[0].getDoubleValue() * 3600.0 + parts[1].getDoubleValue() * 60.0 + parts[2].getDoubleValue();
    }

    return trimmed.getDoubleValue();
}

std::vector<SampleItem> InternetArchiveSource::search(const SearchFilter& filter)
{
    std::vector<SampleItem> results;

    if (filter.sourceName != "All" && !filter.sourceName.equalsIgnoreCase(getName()))
        return results;

    const auto terms = SampleMetadataHelper::buildCombinedSearchQuery(filter);
    const juce::String solrQuery = "mediatype:audio AND (format:Wave OR format:MP3 OR format:\"Ogg Vorbis\" OR format:FLAC) AND (" + terms + ")";

    juce::URL searchUrl("https://archive.org/advancedsearch.php");
    searchUrl = searchUrl.withParameter("q", solrQuery)
                         .withParameter("fl[]", "identifier")
                         .withParameter("fl[]", "title")
                         .withParameter("fl[]", "creator")
                         .withParameter("fl[]", "licenseurl")
                         .withParameter("rows", "6")
                         .withParameter("page", "1")
                         .withParameter("output", "json");

    const auto resp = HttpClient::getJson(searchUrl, {}, 10000);
    if (!resp.ok)
    {
        lastStatus = { false, true, getName(), resp.errorMessage };
        return results;
    }

    const auto* rootObj = resp.json.getDynamicObject();
    const auto* responseObj = rootObj != nullptr ? rootObj->getProperty("response").getDynamicObject() : nullptr;
    const auto* docsArr = responseObj != nullptr ? responseObj->getProperty("docs").getArray() : nullptr;

    if (docsArr == nullptr || docsArr->isEmpty())
    {
        lastStatus = { true, false, getName(), "Archive.org: 0 resultados" };
        return results;
    }

    static const juce::StringArray supportedExts { "wav", "flac", "mp3", "ogg" };
    int rawCount = 0;

    for (const auto& docVar : *docsArr)
    {
        const auto* doc = docVar.getDynamicObject();
        if (doc == nullptr)
            continue;

        const auto identifier = doc->getProperty("identifier").toString().trim();
        if (identifier.isEmpty())
            continue;

        const juce::URL metaUrl("https://archive.org/metadata/" + juce::URL::addEscapeChars(identifier, false));
        const auto metaResp = HttpClient::getJson(metaUrl, {}, 8000);
        if (!metaResp.ok)
            continue;

        const auto* metaRoot = metaResp.json.getDynamicObject();
        const auto* filesArr = metaRoot != nullptr ? metaRoot->getProperty("files").getArray() : nullptr;
        if (filesArr == nullptr)
            continue;

        juce::String chosenFile;
        juce::String chosenExt;
        double chosenDuration = 0.0;
        int bestPriority = 99;

        for (const auto& fVar : *filesArr)
        {
            const auto* fObj = fVar.getDynamicObject();
            if (fObj == nullptr)
                continue;

            const auto fileName = fObj->getProperty("name").toString().trim();
            if (!fileName.containsChar('.'))
                continue;
            const auto ext = fileName.fromLastOccurrenceOf(".", false, false).toLowerCase();
            const int extIdx = supportedExts.indexOf(ext);
            if (extIdx < 0)
                continue;

            const juce::int64 fileSize = fObj->getProperty("size").toString().getLargeIntValue();
            if (fileSize > 35LL * 1024LL * 1024LL)
                continue;

            if (extIdx < bestPriority)
            {
                bestPriority = extIdx;
                chosenFile = fileName;
                chosenExt = ext;
                chosenDuration = parseArchiveDuration(fObj->getProperty("length").toString());
                if (bestPriority == 0)
                    break;
            }
        }

        if (chosenFile.isEmpty())
            continue;

        ++rawCount;
        SampleItem item;
        item.id = identifier;
        item.title = doc->getProperty("title").toString().trim();
        if (item.title.isEmpty())
            item.title = identifier;

        item.author = doc->getProperty("creator").toString().trim();
        if (item.author.isEmpty())
            item.author = "Internet Archive";

        item.sourceName = getName();
        item.sourceUrl = "https://archive.org/details/" + identifier;
        const juce::String directUrl = "https://archive.org/download/"
            + juce::URL::addEscapeChars(identifier, false) + "/"
            + juce::URL::addEscapeChars(chosenFile, false);
        item.previewUrl = directUrl;
        item.downloadUrl = directUrl;
        item.fileExtension = chosenExt;
        item.durationSeconds = chosenDuration;

        item.licenseUrl = doc->getProperty("licenseurl").toString().trim();
        item.licenseName = item.licenseUrl.containsIgnoreCase("creativecommons.org/publicdomain/zero") ? "CC0"
                         : item.licenseUrl.containsIgnoreCase("creativecommons.org/licenses/by")     ? "CC-BY"
                         : item.licenseUrl.isNotEmpty()                                            ? "Ver Licencia"
                                                                                                   : "Archive.org";

        const auto textMeta = item.title + " " + chosenFile;
        item.bpm = SampleMetadataHelper::extractBpmFromText(textMeta);
        item.musicalKey = SampleMetadataHelper::extractKeyFromText(textMeta);
        item.instrument = SampleMetadataHelper::extractTokenMatch(textMeta, SampleMetadataHelper::knownInstruments());
        item.sampleType = SampleMetadataHelper::extractSampleTypeFromText(textMeta);
        item.category = SampleMetadataHelper::extractTokenMatch(textMeta, SampleMetadataHelper::knownCategories());
        item.analysisStatus = (item.bpm > 0 || item.musicalKey != "--") ? AnalysisStatus::MetadataOnly : AnalysisStatus::Unanalyzed;

        if ((filter.hasActiveBpmFilter() || filter.musicalKey != "All")
            && !SampleMetadataHelper::matchesFilter(item, filter, false))
        {
            continue;
        }

        results.push_back(std::move(item));
    }

    if (results.empty() && rawCount > 0 && (filter.hasActiveBpmFilter() || filter.musicalKey != "All"))
        lastStatus = { true, false, getName(), "Archive.org: " + juce::String(rawCount) + " audios sin BPM/Key en metadatos" };
    else
        lastStatus = { true, false, getName(), "Archive.org: " + juce::String(results.size()) + " resultados" };

    return results;
}

} // namespace taker
