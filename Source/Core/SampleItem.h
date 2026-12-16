#pragma once

#include <juce_core/juce_core.h>

namespace taker
{

enum class AnalysisStatus
{
    Unanalyzed = 0,
    MetadataOnly,
    Analyzed
};

struct SampleItem
{
    juce::String id;
    juce::String title;
    juce::String author;
    juce::String sourceName;        // e.g. "Local Cache", "Openverse", "Freesound", "Wikimedia", "Archive.org"
    int bpm = 0;                    // 0 = desconocido / sin analizar
    juce::String musicalKey = "--"; // e.g. "C Minor", o "--" si se desconoce
    juce::String instrument = "--"; // e.g. "Synth", "Drums", "Piano", o "--"
    juce::String sampleType = "--"; // e.g. "Loops", "Melodies", "Vocals", "One-Shots", "FX", o "--"
    juce::String category = "--";   // Estilo / genero, o "--" si se desconoce
    double durationSeconds = 0.0;

    juce::File localFile;
    juce::String sourceUrl;
    juce::String previewUrl;
    juce::String downloadUrl;
    juce::String fileExtension;
    juce::String licenseName = "Desconocida";
    juce::String licenseUrl;

    bool isCached = false;
    bool isDownloading = false;
    bool requiresOAuthForMaster = false;
    AnalysisStatus analysisStatus = AnalysisStatus::Unanalyzed;

    bool hasValidLocalFile() const noexcept
    {
        return localFile.existsAsFile() && localFile.getSize() > 0;
    }

    bool hasRemotePreview() const noexcept
    {
        return previewUrl.trim().isNotEmpty();
    }

    bool canDownloadRemote() const noexcept
    {
        return downloadUrl.trim().isNotEmpty();
    }
};

} // namespace taker
