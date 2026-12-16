#pragma once

#include "SampleSource.h"

namespace taker
{

class OpenverseSource final : public ISampleSource
{
public:
    juce::String getName() const override;
    bool isOnlineSource() const noexcept override { return true; }
    SourceStatus getStatus() const override;
    SourceStatus getLastSearchStatus() const override;
    std::vector<SampleItem> search(const SearchFilter& filter) override;

private:
    SourceStatus lastStatus { true, false, "Openverse", "API publica lista (sin API Key requerida)" };
};

} // namespace taker
