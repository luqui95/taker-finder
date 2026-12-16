#include "SampleRowComponent.h"
#include "TakerLookAndFeel.h"

namespace taker
{

void SampleRowComponent::PlayButton::paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown)
{
    const auto bounds = getLocalBounds().toFloat().reduced(2.0f);

    juce::Colour bg = playing ? palette::accentRed : palette::bgControl;
    if (isButtonDown)
        bg = bg.brighter(0.2f);
    else if (isMouseOverButton)
        bg = playing ? palette::accentRedHover : palette::bgRowHover;

    g.setColour(bg);
    g.fillEllipse(bounds);

    g.setColour(playing ? palette::accentRedHover : palette::borderSubtle);
    g.drawEllipse(bounds, 1.0f);

    g.setColour(palette::textPrimary);
    const float cx = bounds.getCentreX();
    const float cy = bounds.getCentreY();

    if (playing)
    {
        g.fillRoundedRectangle(cx - 4.5f, cy - 5.0f, 3.0f, 10.0f, 1.0f);
        g.fillRoundedRectangle(cx + 1.5f, cy - 5.0f, 3.0f, 10.0f, 1.0f);
    }
    else
    {
        juce::Path tri;
        tri.addTriangle(cx - 3.5f, cy - 5.5f, cx - 3.5f, cy + 5.5f, cx + 5.5f, cy);
        g.fillPath(tri);
    }
}

SampleRowComponent::SampleRowComponent()
{
    playButton.setTooltip("Preescuchar / Pausar");
    playButton.onClick = [this]
    {
        if (onPlayToggle && rowIndex >= 0)
            onPlayToggle(rowIndex);
    };
    addAndMakeVisible(playButton);

    downloadButton.setTooltip("Descargar a carpeta local para arrastrar al Playlist de FL Studio");
    downloadButton.onClick = [this]
    {
        if (onDownloadRow && rowIndex >= 0)
            onDownloadRow(rowIndex);
    };
    addChildComponent(downloadButton);

    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void SampleRowComponent::setSampleData(const SampleItem& item, int rowIdx, bool isSelected, bool isPlaying)
{
    currentItem = item;
    rowIndex = rowIdx;
    selected = isSelected;
    playButton.setActivePlaying(isPlaying);

    const bool isLocal = currentItem.hasValidLocalFile();
    downloadButton.setVisible(!isLocal && currentItem.canDownloadRemote());
    if (downloadButton.isVisible())
    {
        downloadButton.setEnabled(!currentItem.isDownloading);
        downloadButton.setButtonText(currentItem.isDownloading ? "BAJANDO..." : "DESCARGAR");
    }

    repaint();
}

juce::String SampleRowComponent::formatDuration(double seconds)
{
    if (seconds <= 0.0)
        return "--:--";

    const int totalSecs = juce::roundToInt(seconds);
    const int mins = totalSecs / 60;
    const int secs = totalSecs % 60;
    return juce::String(mins) + ":" + juce::String(secs).paddedLeft('0', 2);
}

void SampleRowComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().reduced(4, 2).toFloat();

    const auto bg = selected ? palette::bgRowSelected
                  : hovered  ? palette::bgRowHover
                             : palette::bgRow;
    g.setColour(bg);
    g.fillRoundedRectangle(bounds, 6.0f);

    g.setColour(selected ? palette::accentRed : palette::borderSubtle);
    g.drawRoundedRectangle(bounds, 6.0f, selected ? 1.2f : 0.8f);

    auto content = getLocalBounds().reduced(10, 6);
    content.removeFromLeft(42);

    auto actionArea = content.removeFromRight(104);
    dragBadgeBounds = actionArea.reduced(2, 5);

    if (currentItem.hasValidLocalFile())
    {
        g.setColour(palette::accentRedMuted);
        g.fillRoundedRectangle(dragBadgeBounds.toFloat(), 4.0f);
        g.setColour(palette::accentRed);
        g.drawRoundedRectangle(dragBadgeBounds.toFloat(), 4.0f, 1.0f);

        g.setFont(juce::FontOptions().withHeight(11.0f).withStyle("Bold"));
        g.setColour(palette::textPrimary);
        g.drawText("DRAG -> FL", dragBadgeBounds, juce::Justification::centred, false);
    }
    else if (!currentItem.canDownloadRemote())
    {
        g.setColour(palette::bgControl);
        g.fillRoundedRectangle(dragBadgeBounds.toFloat(), 4.0f);
        g.setColour(palette::borderSubtle);
        g.drawRoundedRectangle(dragBadgeBounds.toFloat(), 4.0f, 1.0f);

        g.setFont(juce::FontOptions().withHeight(11.0f).withStyle("Bold"));
        g.setColour(palette::textMuted);
        g.drawText("NO FILE", dragBadgeBounds, juce::Justification::centred, false);
    }

    content.removeFromRight(8);
    auto durArea = content.removeFromRight(48);
    g.setFont(juce::FontOptions().withHeight(12.0f));
    g.setColour(palette::textSecondary);
    g.drawText(formatDuration(currentItem.durationSeconds), durArea, juce::Justification::centredRight, false);

    content.removeFromRight(8);
    auto typeArea = content.removeFromRight(80);
    const juce::String typeText = (currentItem.sampleType != "--") ? currentItem.sampleType : currentItem.category;
    g.setColour(typeText != "--" ? palette::textSecondary : palette::textMuted);
    g.drawText(typeText, typeArea, juce::Justification::centred, true);

    content.removeFromRight(6);
    auto instArea = content.removeFromRight(78);
    g.setColour(currentItem.instrument != "--" ? palette::textSecondary : palette::textMuted);
    g.drawText(currentItem.instrument, instArea, juce::Justification::centred, true);

    content.removeFromRight(6);
    auto keyArea = content.removeFromRight(76);
    g.setColour(currentItem.musicalKey != "--" ? palette::textPrimary : palette::textMuted);
    g.drawText(currentItem.musicalKey, keyArea, juce::Justification::centred, true);

    content.removeFromRight(6);
    auto bpmArea = content.removeFromRight(64);
    const juce::String bpmText = currentItem.bpm > 0 ? (juce::String(currentItem.bpm) + " BPM") : "-- BPM";
    g.setColour(currentItem.bpm > 0 ? palette::textPrimary : palette::textMuted);
    g.drawText(bpmText, bpmArea, juce::Justification::centred, false);

    content.removeFromRight(10);

    auto titleArea = content.removeFromTop(content.getHeight() / 2 + 2);
    g.setFont(juce::FontOptions().withHeight(13.5f).withStyle("Bold"));
    g.setColour(palette::textPrimary);
    g.drawText(currentItem.title, titleArea, juce::Justification::bottomLeft, true);

    g.setFont(juce::FontOptions().withHeight(11.0f));
    g.setColour(palette::textSecondary);
    const juce::String extStr = currentItem.fileExtension.isNotEmpty()
                              ? currentItem.fileExtension.toUpperCase()
                              : currentItem.localFile.getFileExtension().toUpperCase().substring(1);
    const juce::String subtitle = currentItem.sourceName
        + "  |  " + currentItem.licenseName
        + (extStr.isNotEmpty() ? ("  |  " + extStr) : "")
        + (currentItem.author.isNotEmpty() ? ("  |  " + currentItem.author) : "");
    g.drawText(subtitle, content, juce::Justification::topLeft, true);
}

void SampleRowComponent::resized()
{
    auto area = getLocalBounds().reduced(10, 6);
    auto playArea = area.removeFromLeft(34).withSizeKeepingCentre(30, 30);
    playButton.setBounds(playArea);

    auto actionArea = area.removeFromRight(104).reduced(2, 5);
    downloadButton.setBounds(actionArea);
}

void SampleRowComponent::mouseEnter(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    hovered = true;
    repaint();
}

void SampleRowComponent::mouseExit(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    hovered = false;
    repaint();
}

void SampleRowComponent::mouseDown(const juce::MouseEvent& event)
{
    juce::ignoreUnused(event);
    externalDragStarted = false;
    if (onSelectRow && rowIndex >= 0)
        onSelectRow(rowIndex);
}

void SampleRowComponent::mouseDrag(const juce::MouseEvent& event)
{
    if (externalDragStarted)
        return;

    if (event.getDistanceFromDragStart() < 5)
        return;

    if (!currentItem.hasValidLocalFile())
        return;

    externalDragStarted = true;

    juce::StringArray files;
    files.add(currentItem.localFile.getFullPathName());

    // canMoveFiles = false para copiar el archivo al Playlist de FL Studio sin moverlo de la cache
    juce::DragAndDropContainer::performExternalDragDropOfFiles(
        files,
        false,
        this,
        [safeThis = juce::Component::SafePointer<SampleRowComponent>(this)]()
        {
            if (safeThis != nullptr)
                safeThis->externalDragStarted = false;
        });
}

void SampleRowComponent::mouseUp(const juce::MouseEvent& event)
{
    if (!externalDragStarted && event.getDistanceFromDragStart() < 5)
    {
        if (onPlayToggle && rowIndex >= 0 && !dragBadgeBounds.contains(event.getPosition()))
            onPlayToggle(rowIndex);
    }
    externalDragStarted = false;
}

} // namespace taker
