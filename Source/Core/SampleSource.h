#pragma once

#include "SampleItem.h"
#include "SearchFilter.h"
#include <vector>

namespace taker
{

struct SourceStatus
{
    bool available = false;
    bool hadError = false;
    juce::String sourceName;
    juce::String summary;
};

class ISampleSource
{
public:
    virtual ~ISampleSource() = default;

    virtual juce::String getName() const = 0;
    virtual bool isOnlineSource() const noexcept { return false; }
    virtual SourceStatus getStatus() const = 0;
    virtual SourceStatus getLastSearchStatus() const { return getStatus(); }
    virtual juce::String getDownloadAuthHeaders() const { return {}; }
    virtual std::vector<SampleItem> search(const SearchFilter& filter) = 0;
};

} // namespace taker
