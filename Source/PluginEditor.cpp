#include "PluginEditor.h"

TakerFinderAudioProcessorEditor::TakerFinderAudioProcessorEditor(TakerFinderAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);

    setResizable(true, true);
    setResizeLimits(820, 520, 1600, 1000);
    setSize(980, 640);

    filterBar.onSearchRequested = [this](bool immediate) { requestSearch(immediate); };
    filterBar.onChooseFolder = [this] { chooseCacheDirectory(); };
    filterBar.onOpenFolder = [this] { openCacheDirectory(); };
    filterBar.onCreateDiagnosticWav = [this] { generateDiagnosticWav(); };
    filterBar.onOpenCredentials = [this] { openCredentialsDialog(); };
    addAndMakeVisible(filterBar);

    sampleListBox.setRowHeight(56);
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

    credentialsDialog.onSave = [this](const taker::SourceCredentials& creds)
    {
        const auto res = audioProcessor.saveCredentials(creds);
        credentialsDialog.setVisible(false);
        if (res.failed())
            statusBannerText = "Error guardando credenciales: " + res.getErrorMessage();
        else
            executeSearch();
        repaint();
    };
    credentialsDialog.onCancel = [this]
    {
        credentialsDialog.setVisible(false);
    };
    addChildComponent(credentialsDialog);

    executeSearch();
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
    g.setColour(isSearching ? taker::palette::accentRedHover : taker::palette::textSecondary);
    g.drawText(statusBannerText, header, juce::Justification::centredRight, true);

    // Cabecera de columnas encima de la lista
    bounds.removeFromTop(88);
    auto colHeader = bounds.removeFromTop(24).reduced(10, 0);
    g.setFont(juce::FontOptions().withHeight(10.5f).withStyle("Bold"));
    g.setColour(taker::palette::textMuted);

    colHeader.removeFromLeft(42);
    g.drawText("ACCION / FL", colHeader.removeFromRight(104), juce::Justification::centred, false);
    colHeader.removeFromRight(8);
    g.drawText("TIME", colHeader.removeFromRight(48), juce::Justification::centredRight, false);
    colHeader.removeFromRight(8);
    g.drawText("TIPO", colHeader.removeFromRight(80), juce::Justification::centred, false);
    colHeader.removeFromRight(6);
    g.drawText("INST", colHeader.removeFromRight(78), juce::Justification::centred, false);
    colHeader.removeFromRight(6);
    g.drawText("KEY", colHeader.removeFromRight(76), juce::Justification::centred, false);
    colHeader.removeFromRight(6);
    g.drawText("BPM", colHeader.removeFromRight(64), juce::Justification::centred, false);
    colHeader.removeFromRight(10);
    g.drawText("SAMPLE / FUENTE / LICENCIA", colHeader, juce::Justification::centredLeft, false);

    if (results.empty())
    {
        auto listArea = sampleListBox.getBounds().reduced(24);
        g.setColour(taker::palette::bgPanel);
        g.fillRoundedRectangle(listArea.toFloat(), 8.0f);
        g.setColour(taker::palette::borderSubtle);
        g.drawRoundedRectangle(listArea.toFloat(), 8.0f, 1.0f);

        g.setFont(juce::FontOptions().withHeight(13.5f).withStyle("Bold"));
        g.setColour(taker::palette::textPrimary);
        g.drawFittedText(emptyStateText, listArea.reduced(30), juce::Justification::centred, 8);
    }
}

void TakerFinderAudioProcessorEditor::resized()
{
    credentialsDialog.setBounds(getLocalBounds());

    auto area = getLocalBounds().reduced(14, 10);
    area.removeFromTop(48);

    filterBar.setBounds(area.removeFromTop(80));
    area.removeFromTop(28);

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
        const bool isThisPlaying = player.isPlaying()
            && ((activePreviewItemId.isNotEmpty() && activePreviewItemId == item.id)
                || (item.hasValidLocalFile() && player.getCurrentFile() == item.localFile));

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
        row->onDownloadRow = [this](int idx)
        {
            downloadSampleAtRow(idx);
        };
    }

    return row;
}

void TakerFinderAudioProcessorEditor::timerCallback()
{
    transportFooter.updateFromPlayer(audioProcessor.getPreviewPlayer());

    if (pendingSearchTicks > 0)
    {
        --pendingSearchTicks;
        if (pendingSearchTicks == 0)
        {
            pendingSearchTicks = -1;
            executeSearch();
        }
    }
}

void TakerFinderAudioProcessorEditor::requestSearch(bool immediate)
{
    if (immediate)
    {
        pendingSearchTicks = -1;
        executeSearch();
    }
    else
    {
        pendingSearchTicks = 8; // ~400ms debounce al escribir
    }
}

void TakerFinderAudioProcessorEditor::executeSearch()
{
    const auto filter = filterBar.getCurrentFilter();
    isSearching = true;
    statusBannerText = "Buscando en fuentes configuradas...";

    if (results.empty())
    {
        emptyStateText = "Consultando bibliotecas de audio oficiales...";
        repaint();
    }

    auto safeThis = juce::Component::SafePointer<TakerFinderAudioProcessorEditor>(this);
    audioProcessor.searchSamplesAsync(filter, [safeThis, filter](std::vector<taker::SampleItem> newResults, juce::String summary)
    {
        if (safeThis == nullptr)
            return;

        safeThis->isSearching = false;
        safeThis->results = std::move(newResults);
        safeThis->selectedRow = safeThis->results.empty() ? -1 : 0;

        const auto cacheDir = safeThis->audioProcessor.getLocalCacheSource().getCacheDirectory().getFullPathName();
        safeThis->statusBannerText = juce::String(safeThis->results.size()) + " resultados  |  " + summary;

        if (safeThis->results.empty())
        {
            if (filter.sourceName == "Looperman")
            {
                safeThis->emptyStateText = safeThis->audioProcessor.getLoopermanSource().getStatus().summary;
            }
            else if (filter.sourceName == "Freesound" && !safeThis->audioProcessor.getCredentials().hasFreesoundApiKey())
            {
                safeThis->emptyStateText =
                    "Freesound requiere una API Key gratuita oficial.\n\n"
                    "Pulsa el boton 'API Keys' arriba para configurarla y habilitar busquedas con filtro nativo de BPM y Key.";
            }
            else
            {
                safeThis->emptyStateText =
                    "Sin coincidencias para los filtros actuales.\n\n"
                    + summary
                    + "\n\nCache local: " + cacheDir
                    + "\nPodes probar otros terminos, quitar filtros de BPM/Key, o pulsar 'Test WAV' para probar Drag & Drop a FL Studio.";
            }
        }

        safeThis->sampleListBox.setVisible(!safeThis->results.empty());
        safeThis->sampleListBox.updateContent();
        safeThis->sampleListBox.repaint();
        safeThis->repaint();
    });
}

void TakerFinderAudioProcessorEditor::playSampleAtRow(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= static_cast<int>(results.size()))
        return;

    selectedRow = rowIndex;
    const auto item = results[static_cast<size_t>(rowIndex)];
    auto& player = audioProcessor.getPreviewPlayer();

    if (activePreviewItemId == item.id && player.hasLoadedFile())
    {
        player.togglePlayPause();
        sampleListBox.updateContent();
        transportFooter.updateFromPlayer(player);
        return;
    }

    activePreviewItemId = item.id;
    if (!item.hasValidLocalFile())
    {
        statusBannerText = "Cargando preview: " + item.title + "...";
        repaint();
    }

    auto safeThis = juce::Component::SafePointer<TakerFinderAudioProcessorEditor>(this);
    audioProcessor.previewSampleAsync(item, [safeThis, item](juce::Result res)
    {
        if (safeThis == nullptr)
            return;

        if (res.failed())
            safeThis->statusBannerText = "Preview fallida (" + item.title + "): " + res.getErrorMessage();
        else
            safeThis->statusBannerText = "Reproduciendo: " + item.title + " (" + item.sourceName + ")";

        safeThis->sampleListBox.updateContent();
        safeThis->transportFooter.updateFromPlayer(safeThis->audioProcessor.getPreviewPlayer());
        safeThis->repaint();
    });
}

void TakerFinderAudioProcessorEditor::downloadSampleAtRow(int rowIndex)
{
    if (rowIndex < 0 || rowIndex >= static_cast<int>(results.size()))
        return;

    auto& item = results[static_cast<size_t>(rowIndex)];
    if (item.hasValidLocalFile() || item.isDownloading)
        return;

    item.isDownloading = true;
    const auto itemId = item.id;
    const auto itemTitle = item.title;
    statusBannerText = "Descargando '" + itemTitle + "' a cache local...";
    sampleListBox.updateContent();
    repaint();

    auto safeThis = juce::Component::SafePointer<TakerFinderAudioProcessorEditor>(this);
    audioProcessor.downloadSampleAsync(item, [safeThis, itemId, itemTitle](juce::Result res, juce::File savedFile)
    {
        if (safeThis == nullptr)
            return;

        for (auto& r : safeThis->results)
        {
            if (r.id == itemId)
            {
                r.isDownloading = false;
                if (res.wasOk() && savedFile.existsAsFile())
                {
                    r.localFile = savedFile;
                    r.isCached = true;
                }
                break;
            }
        }

        if (res.wasOk())
            safeThis->statusBannerText = "Descargado y listo para arrastrar a FL Studio: " + savedFile.getFileName();
        else
            safeThis->statusBannerText = "Error descargando '" + itemTitle + "': " + res.getErrorMessage();

        safeThis->sampleListBox.updateContent();
        safeThis->repaint();
    });
}

void TakerFinderAudioProcessorEditor::chooseCacheDirectory()
{
    const auto currentDir = audioProcessor.getLocalCacheSource().getCacheDirectory();
    activeFileChooser = std::make_shared<juce::FileChooser>(
        "Selecciona la carpeta local de descargas y cache para TAKER FINDER",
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
                safeThis->executeSearch();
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
    executeSearch();
}

void TakerFinderAudioProcessorEditor::openCredentialsDialog()
{
    credentialsDialog.loadFrom(audioProcessor.getCredentials());
    credentialsDialog.setVisible(true);
    credentialsDialog.toFront(true);
}
