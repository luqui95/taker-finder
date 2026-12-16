#pragma once

#include "SampleSource.h"
#include <juce_audio_formats/juce_audio_formats.h>

namespace taker
{

class LocalCacheSource final : public ISampleSource
{
public:
    LocalCacheSource();

    juce::String getName() const override;
    SourceStatus getStatus() const override;
    std::vector<SampleItem> search(const SearchFilter& filter) override;

    void setCacheDirectory(const juce::File& directory);
    juce::File getCacheDirectory() const;

    /**
     * Genera un archivo WAV real de diagnostico en la carpeta de cache
     * para comprobar preescucha de audio y Drag & Drop hacia FL Studio
     * sin simular resultados remotos.
     */
    juce::Result createDiagnosticTestWav();

private:
    static juce::File getDefaultCacheDirectory();
    SampleItem buildItemFromFile(const juce::File& file);
    static int extractBpmFromName(const juce::String& name);
    static juce::String extractKeyFromName(const juce::String& name);
    static juce::String extractTokenMatch(const juce::String& name, const juce::StringArray& candidates);
    static bool matchesFilter(const SampleItem& item, const SearchFilter& filter);

    juce::File cacheDirectory;
    juce::AudioFormatManager formatManager;
};

} // namespace taker
