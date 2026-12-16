#pragma once

#include <juce_core/juce_core.h>

namespace taker
{

struct AnalysisResult
{
    bool success = false;
    int detectedBpm = 0;
    juce::String detectedKey;
    float confidence = 0.0f;
    juce::String diagnosticMessage;
};

/**
 * Interfaz preparada para la futura deteccion automatica offline
 * de BPM (onset/autocorrelacion) y tonalidad (cromagrama via juce::dsp::FFT)
 * en un hilo secundario sin bloquear el audio thread.
 */
class IAudioAnalyzer
{
public:
    virtual ~IAudioAnalyzer() = default;
    virtual AnalysisResult analyzeFile(const juce::File& audioFile) = 0;
};

} // namespace taker
