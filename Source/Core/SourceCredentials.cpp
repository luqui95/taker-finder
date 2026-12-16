#include "SourceCredentials.h"

namespace taker
{

juce::File SourceCredentials::getCredentialsFile()
{
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("TakerFinder")
        .getChildFile("credentials.json");
}

SourceCredentials SourceCredentials::load()
{
    SourceCredentials creds;

    const auto file = getCredentialsFile();
    if (file.existsAsFile())
    {
        const auto parsed = juce::JSON::parse(file);
        if (auto* obj = parsed.getDynamicObject())
        {
            creds.freesoundApiKey = obj->getProperty("freesoundApiKey").toString().trim();
            creds.freesoundOAuthToken = obj->getProperty("freesoundOAuthToken").toString().trim();
        }
    }

    if (creds.freesoundApiKey.isEmpty())
        creds.freesoundApiKey = juce::SystemStats::getEnvironmentVariable("TAKER_FREESOUND_API_KEY", "").trim();

    if (creds.freesoundOAuthToken.isEmpty())
        creds.freesoundOAuthToken = juce::SystemStats::getEnvironmentVariable("TAKER_FREESOUND_OAUTH_TOKEN", "").trim();

    return creds;
}

juce::Result SourceCredentials::save() const
{
    const auto file = getCredentialsFile();
    const auto dir = file.getParentDirectory();
    if (!dir.exists() && !dir.createDirectory())
        return juce::Result::fail("No se pudo crear carpeta de configuracion: " + dir.getFullPathName());

    auto* obj = new juce::DynamicObject();
    obj->setProperty("freesoundApiKey", freesoundApiKey.trim());
    obj->setProperty("freesoundOAuthToken", freesoundOAuthToken.trim());

    const juce::var root(obj);
    if (!file.replaceWithText(juce::JSON::toString(root, true)))
        return juce::Result::fail("No se pudo guardar credentials.json");

    return juce::Result::ok();
}

} // namespace taker
