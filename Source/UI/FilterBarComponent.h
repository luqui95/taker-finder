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

    std::function<void()> onFilterChanged;
    std::function<void()> onChooseFolder;
    std::function<void()> onOpenFolder;
    std::function<void()> onCreateDiagnosticWav;
    std::function<void()> onRefresh;

private:
    void notifyFilterChanged();
    static void populateCombo(juce::ComboBox& box, const juce::StringArray& items);

    juce::TextEditor searchBox;
    juce::ComboBox sourceCombo;
    juce::ComboBox keyCombo;
    juce::TextEditor minBpmEditor;
    juce::TextEditor maxBpmEditor;
    juce::ComboBox instrumentCombo;
    juce::ComboBox categoryCombo;

    juce::TextButton chooseFolderBtn { "Carpeta" };
    juce::TextButton openFolderBtn   { "Abrir" };
    juce::TextButton testWavBtn      { "Test WAV" };
    juce::TextButton refreshBtn      { "Refrescar" };
    juce::TextButton clearBtn        { "Limpiar" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FilterBarComponent)
};

} // namespace taker
