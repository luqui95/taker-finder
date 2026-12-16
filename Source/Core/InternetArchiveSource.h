#pragma once

#include "SampleSource.h"

namespace taker
{

class InternetArchiveSource final : public ISampleSource
{
public:
    juce::String getName() const override;
    bool isOnlineSource() const noexcept override { return true; }
    SourceStatus getStatus() const override;
    SourceStatus getLastSearchStatus() const override;
    std::vector<SampleItem> search(const SearchFilter& filter) override;

private:
    static double parseArchiveDuration(const juce::String& rawLength);

    SourceStatus lastStatus { true, false, "Archive.org", "API publica de Internet Archive lista (sin API Key)" };
};

} // namespace taker
