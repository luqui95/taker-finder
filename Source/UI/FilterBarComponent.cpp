#include "FilterBarComponent.h"
#include "TakerLookAndFeel.h"
#include "Core/SampleMetadataHelper.h"

namespace taker
{

FilterBarComponent::FilterBarComponent()
{
    searchBox.setTextToShowWhenEmpty("Buscar loops, instrumentos, melodias, vocals... (Enter para buscar)", palette::textMuted);
    searchBox.setJustification(juce::Justification::centredLeft);
    searchBox.onReturnKey = [this]
    {
        if (onSearchRequested)
            onSearchRequested(true);
    };
    searchBox.onTextChange = [this]
    {
        if (onSearchRequested)
            onSearchRequested(false);
    };
    addAndMakeVisible(searchBox);

    searchBtn.setToggleState(true, juce::dontSendNotification);
    searchBtn.setTooltip("Ejecutar busqueda multifuente");
    searchBtn.onClick = [this]
    {
        if (onSearchRequested)
            onSearchRequested(true);
    };
    addAndMakeVisible(searchBtn);

    populateCombo(sourceCombo, { "All", "Openverse", "Freesound", "Wikimedia", "Archive.org", "Local Cache", "Looperman" });
    sourceCombo.onChange = [this] { if (onSearchRequested) onSearchRequested(true); };
    addAndMakeVisible(sourceCombo);

    populateCombo(sampleTypeCombo, { "All", "Loops", "Melodies", "Vocals", "One-Shots", "FX" });
    sampleTypeCombo.onChange = [this] { if (onSearchRequested) onSearchRequested(true); };
    addAndMakeVisible(sampleTypeCombo);

    populateCombo(keyCombo, {
        "All",
        "C Major", "C Minor", "C# Minor", "D Major", "D Minor",
        "Eb Major", "E Minor", "F Major", "F Minor", "F# Minor",
        "G Major", "G Minor", "Ab Major", "A Minor", "Bb Major", "B Minor"
    });
    keyCombo.onChange = [this] { if (onSearchRequested) onSearchRequested(true); };
    addAndMakeVisible(keyCombo);

    minBpmEditor.setTextToShowWhenEmpty("BPM Min", palette::textMuted);
    minBpmEditor.setInputRestrictions(3, "0123456789");
    minBpmEditor.setJustification(juce::Justification::centred);
    minBpmEditor.onReturnKey = [this] { if (onSearchRequested) onSearchRequested(true); };
    minBpmEditor.onTextChange = [this] { if (onSearchRequested) onSearchRequested(false); };
    addAndMakeVisible(minBpmEditor);

    maxBpmEditor.setTextToShowWhenEmpty("BPM Max", palette::textMuted);
    maxBpmEditor.setInputRestrictions(3, "0123456789");
    maxBpmEditor.setJustification(juce::Justification::centred);
    maxBpmEditor.onReturnKey = [this] { if (onSearchRequested) onSearchRequested(true); };
    maxBpmEditor.onTextChange = [this] { if (onSearchRequested) onSearchRequested(false); };
    addAndMakeVisible(maxBpmEditor);

    juce::StringArray instruments { "All" };
    instruments.addArray(SampleMetadataHelper::knownInstruments());
    populateCombo(instrumentCombo, instruments);
    instrumentCombo.onChange = [this] { if (onSearchRequested) onSearchRequested(true); };
    addAndMakeVisible(instrumentCombo);

    juce::StringArray categories { "All" };
    categories.addArray(SampleMetadataHelper::knownCategories());
    populateCombo(categoryCombo, categories);
    categoryCombo.onChange = [this] { if (onSearchRequested) onSearchRequested(true); };
    addAndMakeVisible(categoryCombo);

    apiKeysBtn.setTooltip("Configurar API Key gratuita de Freesound");
    apiKeysBtn.onClick = [this] { if (onOpenCredentials) onOpenCredentials(); };
    addAndMakeVisible(apiKeysBtn);

    chooseFolderBtn.setTooltip("Seleccionar carpeta local de descargas y cache");
    chooseFolderBtn.onClick = [this] { if (onChooseFolder) onChooseFolder(); };
    addAndMakeVisible(chooseFolderBtn);

    openFolderBtn.setTooltip("Abrir carpeta local en el Explorador");
    openFolderBtn.onClick = [this] { if (onOpenFolder) onOpenFolder(); };
    addAndMakeVisible(openFolderBtn);

    testWavBtn.setTooltip("Generar un WAV real local para probar audio y Drag & Drop a FL Studio");
    testWavBtn.setColour(juce::TextButton::buttonColourId, palette::accentRedMuted);
    testWavBtn.onClick = [this] { if (onCreateDiagnosticWav) onCreateDiagnosticWav(); };
    addAndMakeVisible(testWavBtn);

    clearBtn.setTooltip("Restablecer filtros");
    clearBtn.onClick = [this]
    {
        searchBox.clear();
        sourceCombo.setSelectedId(1, juce::dontSendNotification);
        sampleTypeCombo.setSelectedId(1, juce::dontSendNotification);
        keyCombo.setSelectedId(1, juce::dontSendNotification);
        minBpmEditor.clear();
        maxBpmEditor.clear();
        instrumentCombo.setSelectedId(1, juce::dontSendNotification);
        categoryCombo.setSelectedId(1, juce::dontSendNotification);
        if (onSearchRequested)
            onSearchRequested(true);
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

    // Fila superior: Buscador + Buscar + API Keys + Carpeta + Abrir + Test WAV + Limpiar
    auto topRow = area.removeFromTop(32);
    clearBtn.setBounds(topRow.removeFromRight(66));
    topRow.removeFromRight(5);
    testWavBtn.setBounds(topRow.removeFromRight(76));
    topRow.removeFromRight(5);
    openFolderBtn.setBounds(topRow.removeFromRight(56));
    topRow.removeFromRight(5);
    chooseFolderBtn.setBounds(topRow.removeFromRight(68));
    topRow.removeFromRight(5);
    apiKeysBtn.setBounds(topRow.removeFromRight(74));
    topRow.removeFromRight(6);
    searchBtn.setBounds(topRow.removeFromRight(72));
    topRow.removeFromRight(8);
    searchBox.setBounds(topRow);

    area.removeFromTop(8);

    // Fila inferior: Source, Tipo, Key, BPM Min, BPM Max, Instrumento, Estilo
    auto filterRow = area.removeFromTop(30);
    const int gap = 6;

    sourceCombo.setBounds(filterRow.removeFromLeft(118));
    filterRow.removeFromLeft(gap);

    sampleTypeCombo.setBounds(filterRow.removeFromLeft(104));
    filterRow.removeFromLeft(gap);

    keyCombo.setBounds(filterRow.removeFromLeft(108));
    filterRow.removeFromLeft(gap);

    minBpmEditor.setBounds(filterRow.removeFromLeft(66));
    filterRow.removeFromLeft(4);
    maxBpmEditor.setBounds(filterRow.removeFromLeft(66));
    filterRow.removeFromLeft(gap);

    const int remainingW = filterRow.getWidth() - gap;
    const int halfW = juce::jmax(90, remainingW / 2);
    instrumentCombo.setBounds(filterRow.removeFromLeft(halfW));
    filterRow.removeFromLeft(gap);
    categoryCombo.setBounds(filterRow);
}

SearchFilter FilterBarComponent::getCurrentFilter() const
{
    SearchFilter filter;
    filter.queryText = searchBox.getText();
    filter.sourceName = sourceCombo.getText();
    filter.sampleType = sampleTypeCombo.getText();
    filter.musicalKey = keyCombo.getText();
    filter.minBpm = minBpmEditor.getText().isNotEmpty() ? minBpmEditor.getText().getIntValue() : 0;
    filter.maxBpm = maxBpmEditor.getText().isNotEmpty() ? maxBpmEditor.getText().getIntValue() : 300;
    if (filter.maxBpm < filter.minBpm)
        filter.maxBpm = 300;
    filter.instrument = instrumentCombo.getText();
    filter.category = categoryCombo.getText();
    return filter;
}

} // namespace taker
