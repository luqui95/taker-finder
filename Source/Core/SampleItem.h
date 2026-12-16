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
    juce::String sourceName;     // e.g. "Local Cache", "Looperman"
    int bpm = 0;                 // 0 = desconocido / sin analizar
    juce::String musicalKey;     // e.g. "C Minor", "Am", o "--" si se desconoce
    juce::String instrument;     // e.g. "Synth", "Drums", "Guitar", "--"
    juce::String category;       // e.g. "Trap", "Lo-Fi", "Loop", "One-Shot"
    double durationSeconds = 0.0;
    juce::File localFile;
    juce::String sourceUrl;
    bool isCached = false;
    AnalysisStatus analysisStatus = AnalysisStatus::Unanalyzed;

    bool hasValidLocalFile() const noexcept
    {
        return localFile.existsAsFile();
    }
};

} // namespace taker
