#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Core/SearchFilter.h"
#include <functional>

namespace taker
{

class FilterBarComponent final : public juce::Component
{
public:
    FilterBarComponent();

    void paint(juce::Graphics& g) override;
    void resized() override;

    SearchFilter getCurrentFilter() const;

    std::function<void(bool immediate)> onSearchRequested;
    std::function<void()> onChooseFolder;
    std::function<void()> onOpenFolder;
    std::function<void()> onCreateDiagnosticWav;
    std::function<void()> onOpenCredentials;

private:
    static void populateCombo(juce::ComboBox& box, const juce::StringArray& items);

    juce::TextEditor searchBox;
    juce::TextButton searchBtn       { "Buscar" };
    juce::ComboBox sourceCombo;
    juce::ComboBox sampleTypeCombo;
    juce::ComboBox keyCombo;
    juce::TextEditor minBpmEditor;
    juce::TextEditor maxBpmEditor;
    juce::ComboBox instrumentCombo;
    juce::ComboBox categoryCombo;

    juce::TextButton apiKeysBtn      { "API Keys" };
    juce::TextButton chooseFolderBtn { "Carpeta" };
    juce::TextButton openFolderBtn   { "Abrir" };
    juce::TextButton testWavBtn      { "Test WAV" };
    juce::TextButton clearBtn        { "Limpiar" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterBarComponent)
};

} // namespace taker
