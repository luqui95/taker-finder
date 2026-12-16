#pragma once

#include "SampleSource.h"

namespace taker
{

class WikimediaCommonsSource final : public ISampleSource
{
public:
    juce::String getName() const override;
    bool isOnlineSource() const noexcept override { return true; }
    SourceStatus getStatus() const override;
    SourceStatus getLastSearchStatus() const override;
    std::vector<SampleItem> search(const SearchFilter& filter) override;

private:
    SourceStatus lastStatus { true, false, "Wikimedia", "API publica de Wikimedia Commons lista (sin API Key)" };
};

} // namespace taker
