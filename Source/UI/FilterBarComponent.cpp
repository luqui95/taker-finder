#include "FilterBarComponent.h"
#include "TakerLookAndFeel.h"

namespace taker
{

FilterBarComponent::FilterBarComponent()
{
    searchBox.setTextToShowWhenEmpty("Buscar loops, instrumentos, BPM, tonalidad...", palette::textMuted);
    searchBox.setJustification(juce::Justification::centredLeft);
    searchBox.onTextChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(searchBox);

    populateCombo(sourceCombo, { "All", "Local Cache", "Looperman" });
    sourceCombo.onChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(sourceCombo);

    populateCombo(keyCombo, {
        "All",
        "C Major", "C Minor", "C# Minor", "D Major", "D Minor",
        "Eb Major", "E Minor", "F Major", "F Minor", "F# Minor",
        "G Major", "G Minor", "Ab Major", "A Minor", "Bb Major", "B Minor"
    });
    keyCombo.onChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(keyCombo);

    minBpmEditor.setTextToShowWhenEmpty("BPM Min", palette::textMuted);
    minBpmEditor.setInputRestrictions(3, "0123456789");
    minBpmEditor.setJustification(juce::Justification::centred);
    minBpmEditor.onTextChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(minBpmEditor);

    maxBpmEditor.setTextToShowWhenEmpty("BPM Max", palette::textMuted);
    maxBpmEditor.setInputRestrictions(3, "0123456789");
    maxBpmEditor.setJustification(juce::Justification::centred);
    maxBpmEditor.onTextChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(maxBpmEditor);

    populateCombo(instrumentCombo, {
        "All", "Drums", "Kick", "Snare", "HiHat", "808", "Bass", "Synth", "Piano", "Keys", "Guitar", "Vocal", "Pad", "Lead", "FX"
    });
    instrumentCombo.onChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(instrumentCombo);

    populateCombo(categoryCombo, {
        "All", "Trap", "HipHop", "LoFi", "Drill", "House", "Techno", "RnB", "Pop", "Loop", "One-Shot"
    });
    categoryCombo.onChange = [this] { notifyFilterChanged(); };
    addAndMakeVisible(categoryCombo);

    chooseFolderBtn.setTooltip("Seleccionar carpeta local de samples");
    chooseFolderBtn.onClick = [this] { if (onChooseFolder) onChooseFolder(); };
    addAndMakeVisible(chooseFolderBtn);

    openFolderBtn.setTooltip("Abrir carpeta de cache en el Explorador");
    openFolderBtn.onClick = [this] { if (onOpenFolder) onOpenFolder(); };
    addAndMakeVisible(openFolderBtn);

    testWavBtn.setTooltip("Generar un WAV real de prueba en cache para comprobar audio y Drag & Drop a FL Studio");
    testWavBtn.setColour(juce::TextButton::buttonColourId, palette::accentRedMuted);
    testWavBtn.onClick = [this] { if (onCreateDiagnosticWav) onCreateDiagnosticWav(); };
    addAndMakeVisible(testWavBtn);

    refreshBtn.setTooltip("Reescanear carpeta local");
    refreshBtn.onClick = [this] { if (onRefresh) onRefresh(); };
    addAndMakeVisible(refreshBtn);

    clearBtn.setTooltip("Restablecer filtros");
    clearBtn.onClick = [this]
    {
        searchBox.clear();
        sourceCombo.setSelectedId(1, juce::dontSendNotification);
        keyCombo.setSelectedId(1, juce::dontSendNotification);
        minBpmEditor.clear();
        maxBpmEditor.clear();
        instrumentCombo.setSelectedId(1, juce::dontSendNotification);
        categoryCombo.setSelectedId(1, juce::dontSendNotification);
        notifyFilterChanged();
    };
    addAndMakeVisible(clearBtn);
}

void FilterBarComponent::populateCombo(juce::ComboBox& box, const juce::StringArray& items)
{
    box.clear(juce::dontSendNotification);
    for (int i = 0; i < items.size(); ++i)
        box.addItem(items[i], i + 1);
    box.setSelectedId(1, juce::dontSendNotification);
}

void FilterBarComponent::paint(juce::Graphics& g)
{
    g.setColour(palette::bgPanel);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);

    g.setColour(palette::borderSubtle);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 8.0f, 1.0f);
}

void FilterBarComponent::resized()
{
    auto area = getLocalBounds().reduced(10);

    // Fila superior: Buscador + botones de gestion local
    auto topRow = area.removeFromTop(32);
    clearBtn.setBounds(topRow.removeFromRight(72));
    topRow.removeFromRight(6);
    refreshBtn.setBounds(topRow.removeFromRight(82));
    topRow.removeFromRight(6);
    testWavBtn.setBounds(topRow.removeFromRight(82));
    topRow.removeFromRight(6);
    openFolderBtn.setBounds(topRow.removeFromRight(64));
    topRow.removeFromRight(6);
    chooseFolderBtn.setBounds(topRow.removeFromRight(76));
    topRow.removeFromRight(10);
    searchBox.setBounds(topRow);

    area.removeFromTop(8);

    // Fila inferior: Filtros (Source, Key, BPM Min, BPM Max, Instrumento, Categoria)
    auto filterRow = area.removeFromTop(30);
    const int gap = 8;

    sourceCombo.setBounds(filterRow.removeFromLeft(122));
    filterRow.removeFromLeft(gap);

    keyCombo.setBounds(filterRow.removeFromLeft(116));
    filterRow.removeFromLeft(gap);

    minBpmEditor.setBounds(filterRow.removeFromLeft(74));
    filterRow.removeFromLeft(6);
    maxBpmEditor.setBounds(filterRow.removeFromLeft(74));
    filterRow.removeFromLeft(gap);

    const int remainingW = filterRow.getWidth() - gap;
    const int halfW = juce::jmax(100, remainingW / 2);
    instrumentCombo.setBounds(filterRow.removeFromLeft(halfW));
    filterRow.removeFromLeft(gap);
    categoryCombo.setBounds(filterRow);
}

SearchFilter FilterBarComponent::getCurrentFilter() const
{
    SearchFilter filter;
    filter.queryText = searchBox.getText();
    filter.sourceName = sourceCombo.getText();
    filter.musicalKey = keyCombo.getText();
    filter.minBpm = minBpmEditor.getText().isNotEmpty() ? minBpmEditor.getText().getIntValue() : 0;
    filter.maxBpm = maxBpmEditor.getText().isNotEmpty() ? maxBpmEditor.getText().getIntValue() : 300;
    if (filter.maxBpm < filter.minBpm)
        filter.maxBpm = 300;
    filter.instrument = instrumentCombo.getText();
    filter.category = categoryCombo.getText();
    return filter;
}

void FilterBarComponent::notifyFilterChanged()
{
    if (onFilterChanged)
        onFilterChanged();
}

} // namespace taker
