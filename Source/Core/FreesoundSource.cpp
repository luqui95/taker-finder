#include "FreesoundSource.h"
#include "SampleMetadataHelper.h"
#include "Net/HttpClient.h"

namespace taker
{

FreesoundSource::FreesoundSource(SourceCredentials initialCreds)
    : credentials(std::move(initialCreds))
{
}

void FreesoundSource::setCredentials(const SourceCredentials& newCreds)
{
    const juce::ScopedLock sl(credsLock);
    credentials = newCreds;
}

SourceCredentials FreesoundSource::getCredentials() const
{
    const juce::ScopedLock sl(credsLock);
    return credentials;
}

juce::String FreesoundSource::getName() const
{
    return "Freesound";
}

SourceStatus FreesoundSource::getStatus() const
{
    const auto creds = getCredentials();
    if (!creds.hasFreesoundApiKey())
    {
        return {
            false,
            false,
            getName(),
            "Freesound requiere API Key gratuita (configurala en 'API Keys')"
        };
    }

    return {
        true,
        false,
        getName(),
        creds.hasFreesoundOAuth()
            ? "Freesound conectado (API Key + OAuth2 para originales)"
            : "Freesound conectado (API Key activa; descargas HQ MP3 sin OAuth2)"
    };
}

SourceStatus FreesoundSource::getLastSearchStatus() const
{
    return lastStatus;
}

juce::String FreesoundSource::getDownloadAuthHeaders() const
{
    const auto creds = getCredentials();
    if (creds.hasFreesoundOAuth())
        return "Authorization: Bearer " + creds.freesoundOAuthToken + "\r\n";
    return {};
}

juce::String FreesoundSource::toFreesoundTonality(const juce::String& uiKey)
{
    if (uiKey == "All" || uiKey.trim().isEmpty())
        return {};

    // Normalizar bemoles a sostenidos usados por Freesound/Essentia
    auto normalized = uiKey.trim()
        .replace("Db ", "C# ")
        .replace("Eb ", "D# ")
        .replace("Gb ", "F# ")
        .replace("Ab ", "G# ")
        .replace("Bb ", "A# ");

    normalized = normalized.replace("Major", "major").replace("Minor", "minor");
    return normalized;
}

juce::String FreesoundSource::formatLicenseShort(const juce::String& licenseUrlOrName)
{
    const auto low = licenseUrlOrName.toLowerCase();
    if (low.contains("zero") || low.contains("cc0") || low.contains("creative commons 0"))
        return "CC0";
    if (low.contains("by-nc"))
        return "CC-BY-NC";
    if (low.contains("/by/") || low.contains("attribution"))
        return "CC-BY";
    if (low.contains("sampling"))
        return "Sampling+";
    return licenseUrlOrName.isNotEmpty() ? licenseUrlOrName : "Freesound";
}

std::vector<SampleItem> FreesoundSource::search(const SearchFilter& filter)
{
    std::vector<SampleItem> results;

    if (filter.sourceName != "All" && !filter.sourceName.equalsIgnoreCase(getName()))
        return results;

    const auto creds = getCredentials();
    if (!creds.hasFreesoundApiKey())
    {
        lastStatus = getStatus();
        return results;
    }

    juce::StringArray solrFilters;
    if (filter.hasActiveBpmFilter())
        solrFilters.add("bpm:[" + juce::String(filter.minBpm) + " TO " + juce::String(filter.maxBpm) + "]");

    const auto tonality = toFreesoundTonality(filter.musicalKey);
    if (tonality.isNotEmpty())
        solrFilters.add("tonality:\"" + tonality + "\"");

    if (filter.instrument != "All")
        solrFilters.add("tag:" + filter.instrument.toLowerCase());

    if (filter.sampleType != "All")
    {
        if (filter.sampleType == "Loops") solrFilters.add("tag:loop");
        else if (filter.sampleType == "Melodies") solrFilters.add("tag:melody");
        else if (filter.sampleType == "Vocals") solrFilters.add("tag:vocal");
        else if (filter.sampleType == "One-Shots") solrFilters.add("tag:one-shot");
        else if (filter.sampleType == "FX") solrFilters.add("tag:fx");
    }

    if (filter.category != "All")
        solrFilters.add("tag:" + filter.category.toLowerCase());

    const juce::String query = filter.queryText.trim().isNotEmpty()
                             ? filter.queryText.trim()
                             : SampleMetadataHelper::buildCombinedSearchQuery(filter);

    juce::URL url("https://freesound.org/apiv2/search/text/");
    url = url.withParameter("query", query)
             .withParameter("fields", "id,name,username,duration,tags,license,previews,type,url,bpm,tonality")
             .withParameter("page_size", "20")
             .withParameter("token", creds.freesoundApiKey);

    if (!solrFilters.isEmpty())
        url = url.withParameter("filter", solrFilters.joinIntoString(" "));

    auto resp = HttpClient::getJson(url, {}, 12000);
    if (!resp.ok && resp.statusCode == 400 && !solrFilters.isEmpty())
    {
        // Reintento limpio si algun descriptor de analisis no estuviera disponible en el indice
        juce::URL fallbackUrl("https://freesound.org/apiv2/search/text/");
        fallbackUrl = fallbackUrl.withParameter("query", SampleMetadataHelper::buildCombinedSearchQuery(filter))
                                 .withParameter("fields", "id,name,username,duration,tags,license,previews,type,url")
                                 .withParameter("page_size", "20")
                                 .withParameter("token", creds.freesoundApiKey);
        resp = HttpClient::getJson(fallbackUrl, {}, 12000);
    }

    if (!resp.ok)
    {
        const auto msg = (resp.statusCode == 401 || resp.statusCode == 403)
                       ? "Freesound: API Key invalida o expirada (revisa 'API Keys')"
                       : resp.errorMessage;
        lastStatus = { false, true, getName(), msg };
        return results;
    }

    const auto* rootObj = resp.json.getDynamicObject();
    const auto* arr = rootObj != nullptr ? rootObj->getProperty("results").getArray() : nullptr;
    if (arr == nullptr)
    {
        lastStatus = { true, false, getName(), "Freesound: 0 resultados" };
        return results;
    }

    for (const auto& entry : *arr)
    {
        const auto* obj = entry.getDynamicObject();
        if (obj == nullptr)
            continue;

        const auto id = obj->getProperty("id").toString();
        const auto* previewsObj = obj->getProperty("previews").getDynamicObject();
        juce::String previewUrl;
        juce::String previewExt = "mp3";

        if (previewsObj != nullptr)
        {
            previewUrl = previewsObj->getProperty("preview-hq-mp3").toString();
            if (previewUrl.isEmpty())
            {
                previewUrl = previewsObj->getProperty("preview-hq-ogg").toString();
                previewExt = "ogg";
            }
            if (previewUrl.isEmpty())
            {
                previewUrl = previewsObj->getProperty("preview-lq-mp3").toString();
                previewExt = "mp3";
            }
        }

        if (previewUrl.isEmpty())
            continue;

        SampleItem item;
        item.id = id;
        item.title = obj->getProperty("name").toString().trim();
        item.author = obj->getProperty("username").toString().trim();
        item.sourceName = getName();
        item.sourceUrl = obj->getProperty("url").toString();
        item.durationSeconds = static_cast<double>(obj->getProperty("duration"));
        item.previewUrl = previewUrl;

        const auto origType = obj->getProperty("type").toString().trim().toLowerCase();
        if (creds.hasFreesoundOAuth() && origType.isNotEmpty())
        {
            item.downloadUrl = "https://freesound.org/apiv2/sounds/" + id + "/download/";
            item.fileExtension = origType;
            item.requiresOAuthForMaster = false;
        }
        else
        {
            item.downloadUrl = previewUrl;
            item.fileExtension = previewExt;
            item.requiresOAuthForMaster = true;
        }

        item.licenseUrl = obj->getProperty("license").toString().trim();
        item.licenseName = formatLicenseShort(item.licenseUrl);

        juce::String tagText = item.title;
        if (const auto* tagsArr = obj->getProperty("tags").getArray())
        {
            for (const auto& t : *tagsArr)
                tagText += " " + t.toString();
        }

        const double apiBpm = static_cast<double>(obj->getProperty("bpm"));
        item.bpm = (apiBpm >= 40.0 && apiBpm <= 250.0)
                 ? juce::roundToInt(apiBpm)
                 : SampleMetadataHelper::extractBpmFromText(tagText);

        const auto apiTonality = obj->getProperty("tonality").toString().trim();
        if (apiTonality.isNotEmpty())
        {
            item.musicalKey = apiTonality.replace("major", "Major").replace("minor", "Minor");
        }
        else
        {
            item.musicalKey = SampleMetadataHelper::extractKeyFromText(tagText);
        }

        item.instrument = SampleMetadataHelper::extractTokenMatch(tagText, SampleMetadataHelper::knownInstruments());
        item.sampleType = SampleMetadataHelper::extractSampleTypeFromText(tagText);
        if (item.sampleType == "--" && filter.sampleType != "All")
            item.sampleType = filter.sampleType;
        item.category = SampleMetadataHelper::extractTokenMatch(tagText, SampleMetadataHelper::knownCategories());
        item.analysisStatus = (item.bpm > 0 || item.musicalKey != "--") ? AnalysisStatus::MetadataOnly : AnalysisStatus::Unanalyzed;

        results.push_back(std::move(item));
    }

    lastStatus = { true, false, getName(), "Freesound: " + juce::String(results.size()) + " resultados" };
    return results;
}

} // namespace taker
