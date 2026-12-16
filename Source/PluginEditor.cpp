#include "PluginEditor.h"

TakerFinderAudioProcessorEditor::TakerFinderAudioProcessorEditor(TakerFinderAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    setResizable(true, true);
    setResizeLimits(780, 500, 1600, 1000);
    setSize(960, 620);

    filterBar.onFilterChanged = [this] { refreshSearchResults(); };
    filterBar.onChooseFolder = [this] { chooseCacheDirectory(); };
    filterBar.onOpenFolder = [this] { openCacheDirectory(); };
    filterBar.onCreateDiagnosticWav = [this] { generateDiagnosticWav(); };
    filterBar.onRefresh = [this] { refreshSearchResults(); };
    addAndMakeVisible(filterBar);

    sampleListBox.setRowHeight(54);
    sampleListBox.setOutlineThickness(0);
    addAndMakeVisible(sampleListBox);

    transportFooter.onPlayPause = [this]
    {
        auto& player = audioProcessor.getPreviewPlayer();
        if (!player.hasLoadedFile() && selectedRow >= 0 && selectedRow < static_cast<int>(results.size()))
            playSampleAtRow(selectedRow);
        else
            player.togglePlayPause();
        sampleListBox.updateContent();
    };
    transportFooter.onStop = [this]
    {
        audioProcessor.getPreviewPlayer().stop();
        sampleListBox.updateContent();
    };
    transportFooter.onLoopChanged = [this](bool shouldLoop)
    {
        audioProcessor.getPreviewPlayer().setLooping(shouldLoop);
    };
    transportFooter.onGainChanged = [this](float gain)
    {
        audioProcessor.getPreviewPlayer().setGain(gain);
    };
    addAndMakeVisible(transportFooter);

    refreshSearchResults();
    startTimerHz(20);
}

TakerFinderAudioProcessorEditor::~TakerFinderAudioProcessorEditor()
{
    stopTimer();
    sampleListBox.setModel(nullptr);
    setLookAndFeel(nullptr);
}

void TakerFinderAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(taker::palette::bgPrimary);

    auto bounds = getLocalBounds().reduced(14, 10);
    auto header = bounds.removeFromTop(44);

    // Logo TAKER FINDER (Blanco + Rojo)
    g.setFont(juce::FontOptions().withHeight(22.0f).withStyle("Bold"));
    g.setColour(taker::palette::textPrimary);
    g.drawText("TAKER", header.removeFromLeft(78), juce::Justification::centredLeft, false);

    g.setColour(taker::palette::accentRed);
    g.drawText("FINDER", header.removeFromLeft(90), juce::Justification::centredLeft, false);

    // Badge VST3
    auto badge = header.removeFromLeft(48).reduced(2, 11).toFloat();
    g.setColour(taker::palette::accentRedMuted);
    g.fillRoundedRectangle(badge, 4.0f);
    g.setColour(taker::palette::accentRed);
    g.drawRoundedRectangle(badge, 4.0f, 1.0f);
    g.setFont(juce::FontOptions().withHeight(10.5f).withStyle("Bold"));
    g.setColour(taker::palette::textPrimary);
    g.drawText("VST3", badge, juce::Justification::centred, false);

    // Status Banner a la derecha del header
    header.removeFromLeft(14);
    g.setFont(juce::FontOptions().withHeight(11.5f));
    g.setColour(taker::palette::textSecondary);
    g.drawText(statusBannerText, header, juce::Justification::centredRight, true);

    // Cabecera de columnas encima de la lista
    bounds.removeFromTop(88); // espacio FilterBar + gap
    auto colHeader = bounds.removeFromTop(24).reduced(10, 0);
    g.setFont(juce::FontOptions().withHeight(10.5f).withStyle("Bold"));
    g.setColour(taker::palette::textMuted);

    colHeader.removeFromLeft(42);
    g.drawText("EXPORT", colHeader.removeFromRight(102), juce::Justification::centred, false);
    colHeader.removeFromRight(10);
    g.drawText("TIME", colHeader.removeFromRight(52), juce::Justification::centredRight, false);
    colHeader.removeFromRight(10);
    g.drawText("CATEGORY", colHeader.removeFromRight(88), juce::Justification::centred, false);
    colHeader.removeFromRight(8);
    g.drawText("INSTRUMENT", colHeader.removeFromRight(84), juce::Justification::centred, false);
    colHeader.removeFromRight(8);
    g.drawText("KEY", colHeader.removeFromRight(80), juce::Justification::centred, false);
    colHeader.removeFromRight(8);
    g.drawText("BPM", colHeader.removeFromRight(68), juce::Justification::centred, false);
    colHeader.removeFromRight(12);
    g.drawText("SAMPLE", colHeader, juce::Justification::centredLeft, false);

    // Mensaje honesto cuando la lista esta vacia
    if (results.empty())
    {
        auto listArea = sampleListBox.getBounds().reduced(24);
        g.setColour(taker::palette::bgPanel);
        g.fillRoundedRectangle(listArea.toFloat(), 8.0f);
        g.setColour(taker::palette::borderSubtle);
        g.drawRoundedRectangle(listArea.toFloat(), 8.0f, 1.0f);

        g.setFont(juce::FontOptions().withHeight(14.0f).withStyle("Bold"));
        g.setColour(taker::palette::textPrimary);
        g.drawFittedText(emptyStateText, listArea.reduced(30), juce::Justification::centred, 6);
    }
}

void TakerFinderAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(14, 10);
    area.removeFromTop(48); // header

    filterBar.setBounds(area.removeFromTop(80));
    area.removeFromTop(28); // espacio para encabezados de columnas

    transportFooter.setBounds(area.removeFromBottom(58));
    area.removeFromBottom(8);

    sampleListBox.setBounds(area);
}

int TakerFinderAudioProcessorEditor::getNumRows()
{
    return static_cast<int>(results.size());
}

void TakerFinderAudioProcessorEditor::paintListBoxItem(int rowNumber, juce::Graphics& g, int width, int height, bool rowIsSelected)
{
    juce::ignoreUnused(rowNumber, g, width, height, rowIsSelected);
}

juce::Component* TakerFinderAudioProcessorEditor::refreshComponentForRow(int rowNumber,
                                                                         bool isRowSelected,
                                                                         juce::Component* existingComponentToUpdate)
{
    auto* row = dynamic_cast<taker::SampleRowComponent*>(existingComponentToUpdate);
    if (row == nullptr)
        row = new taker::SampleRowComponent();

    if (rowNumber >= 0 && rowNumber < static_cast<int>(results.size()))
    {
        const auto& item = results[static_cast<size_t>(rowNumber)];
        const auto& player = audioProcessor.getPreviewPlayer();
        const bool isThisPlaying = player.isPlaying() && player.getCurrentFile() == item.localFile;

        row->setSampleData(item, rowNumber, isRowSelected || (rowNumber == selectedRow), isThisPlaying);
        row->onSelectRow = [this](int idx)
        {
            selectedRow = idx;
            sampleListBox.selectRow(idx);
        };
        row->onPlayToggle = [this](int idx)
        {
            playSampleAtRow(idx);
        };
    }

    return row;
}

void TakerFinderAudioProcessorEditor::timerCallback()
{
    transportFooter.updateFromPlayer(audioProcessor.getPreviewPlayer());
}

void TakerFinderAudioProcessorEditor::refreshSearchResults()
{
    const auto filter = filterBar.getCurrentFilter();
    results = audioProcessor.searchSamples(filter);
    selectedRow = results.empty() ? -1 : 0;

    updateStatusBanner();
    sampleListBox.setVisible(!results.empty());
    sampleListBox.updateContent();
    sampleListBox.repaint();
    repaint();
}

void TakerFinderAudioProcessorEditor::playSampleAtRow(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= static_cast<int>(results.size()))
        return;

    selectedRow = rowIndex;
    const auto& item = results[static_cast<size_t>(rowIndex)];
    auto& player = audioProcessor.getPreviewPlayer();

    if (player.getCurrentFile() == item.localFile && player.hasLoadedFile())
        player.togglePlayPause();
    else
        player.loadAndPlay(item.localFile);

    sampleListBox.updateContent();
    transportFooter.updateFromPlayer(player);
}

void TakerFinderAudioProcessorEditor::chooseCacheDirectory()
{
    const auto currentDir = audioProcessor.getLocalCacheSource().getCacheDirectory();
    activeFileChooser = std::make_shared<juce::FileChooser>(
        "Selecciona la carpeta local de samples para TAKER FINDER",
        currentDir);

    activeFileChooser->launchAsync(
        juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
        [safeThis = juce::Component::SafePointer<TakerFinderAudioProcessorEditor>(this)](const juce::FileChooser& chooser)
        {
            if (safeThis == nullptr)
                return;

            const auto chosen = chooser.getResult();
            if (chosen.isDirectory())
            {
                safeThis->audioProcessor.getLocalCacheSource().setCacheDirectory(chosen);
                safeThis->refreshSearchResults();
            }
            safeThis->activeFileChooser.reset();
        });
}

void TakerFinderAudioProcessorEditor::openCacheDirectory()
{
    const auto dir = audioProcessor.getLocalCacheSource().getCacheDirectory();
    if (!dir.exists())
        dir.createDirectory();
    dir.startAsProcess();
}

void TakerFinderAudioProcessorEditor::generateDiagnosticWav()
{
    const auto result = audioProcessor.getLocalCacheSource().createDiagnosticTestWav();
    if (result.failed())
        statusBannerText = "Error: " + result.getErrorMessage();
    refreshSearchResults();
}

void TakerFinderAudioProcessorEditor::updateStatusBanner()
{
    const auto filter = filterBar.getCurrentFilter();
    const auto cacheDir = audioProcessor.getLocalCacheSource().getCacheDirectory().getFullPathName();
    const auto loopermanStatus = audioProcessor.getLoopermanSource().getStatus();

    if (filter.sourceName == "Looperman")
    {
        statusBannerText = "Looperman: sin API publica (scraping deshabilitado)";
        emptyStateText = loopermanStatus.summary;
        return;
    }

    statusBannerText = juce::String(results.size()) + " samples reales  |  Cache: " + cacheDir;

    if (results.empty())
    {
        emptyStateText =
            "No hay archivos de audio que coincidan en tu carpeta de cache:\n" + cacheDir
            + "\n\nAgrega archivos WAV/MP3/FLAC/AIFF/OGG reales en esa carpeta, elige otra con 'Carpeta',\n"
            + "o pulsa 'Test WAV' para generar un loop WAV real y probar preescucha + Drag & Drop a FL Studio.";
    }
}
