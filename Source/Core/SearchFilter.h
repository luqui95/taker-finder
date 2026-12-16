#pragma once

#include <juce_core/juce_core.h>

namespace taker
{

struct SearchFilter
{
    juce::String queryText;
    juce::String musicalKey = "All";
    int minBpm = 0;
    int maxBpm = 300;
    juce::String instrument = "All";
    juce::String sampleType = "All";
    juce::String category = "All";
    juce::String sourceName = "All";

    bool hasActiveBpmFilter() const noexcept
    {
        return minBpm > 0 || maxBpm < 300;
    }
};

} // namespace taker
