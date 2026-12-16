#pragma once

#include <juce_core/juce_core.h>

namespace taker
{

struct SourceCredentials
{
    juce::String freesoundApiKey;
    juce::String freesoundOAuthToken;

    bool hasFreesoundApiKey() const noexcept
    {
        return freesoundApiKey.trim().isNotEmpty();
    }

    bool hasFreesoundOAuth() const noexcept
    {
        return freesoundOAuthToken.trim().isNotEmpty();
    }

    static juce::File getCredentialsFile();
    static SourceCredentials load();
    juce::Result save() const;
};

} // namespace taker
