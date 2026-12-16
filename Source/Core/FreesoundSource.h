#pragma once

#include "SampleSource.h"
#include "SourceCredentials.h"

namespace taker
{

class FreesoundSource final : public ISampleSource
{
public:
    explicit FreesoundSource(SourceCredentials initialCreds = {});

    void setCredentials(const SourceCredentials& newCreds);
    SourceCredentials getCredentials() const;

    juce::String getName() const override;
    bool isOnlineSource() const noexcept override { return true; }
    SourceStatus getStatus() const override;
    SourceStatus getLastSearchStatus() const override;
    juce::String getDownloadAuthHeaders() const override;
    std::vector<SampleItem> search(const SearchFilter& filter) override;

private:
    static juce::String toFreesoundTonality(const juce::String& uiKey);
    static juce::String formatLicenseShort(const juce::String& licenseUrlOrName);

    mutable juce::CriticalSection credsLock;
    SourceCredentials credentials;
    SourceStatus lastStatus { false, false, "Freesound", "Requiere API Key gratuita de Freesound (boton 'API Keys')" };
};

} // namespace taker
