#pragma once

#include "SampleItem.h"
#include "SearchFilter.h"
#include <vector>

namespace taker
{

struct SourceStatus
{
    bool available = false;
    juce::String sourceName;
    juce::String summary;
};

class ISampleSource
{
public:
    virtual ~ISampleSource() = default;

    virtual juce::String getName() const = 0;
    virtual SourceStatus getStatus() const = 0;
    virtual std::vector<SampleItem> search(const SearchFilter& filter) = 0;
};

} // namespace taker
