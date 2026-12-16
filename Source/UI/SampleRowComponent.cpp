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
    setMouseCursor(juce::MouseCursor::PointingHandCursor);
}

void SampleRowComponent::setSampleData(const SampleItem& item, int rowIdx, bool isSelected, bool isPlaying)
{
    currentItem = item;
    rowIndex = rowIdx;
    selected = isSelected;
    playButton.setActivePlaying(isPlaying);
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

    // Zona de texto a la derecha del boton Play
    auto content = getLocalBounds().reduced(10, 6);
    content.removeFromLeft(42); // espacio para playButton

    // Zona derecha: Drag handle + Duracion + Source
    auto dragArea = content.removeFromRight(102);
    dragBadgeBounds = dragArea.reduced(2, 5);

    const bool canDrag = currentItem.hasValidLocalFile();
    g.setColour(canDrag ? palette::accentRedMuted : palette::bgControl);
    g.fillRoundedRectangle(dragBadgeBounds.toFloat(), 4.0f);
    g.setColour(canDrag ? palette::accentRed : palette::borderSubtle);
    g.drawRoundedRectangle(dragBadgeBounds.toFloat(), 4.0f, 1.0f);

    g.setFont(juce::FontOptions().withHeight(11.0f).withStyle("Bold"));
    g.setColour(canDrag ? palette::textPrimary : palette::textMuted);
    g.drawText(canDrag ? "DRAG -> FL" : "NO FILE", dragBadgeBounds, juce::Justification::centred, false);

    content.removeFromRight(10);
    auto durArea = content.removeFromRight(52);
    g.setFont(juce::FontOptions().withHeight(12.0f));
    g.setColour(palette::textSecondary);
    g.drawText(formatDuration(currentItem.durationSeconds), durArea, juce::Justification::centredRight, false);

    content.removeFromRight(10);
    auto catArea = content.removeFromRight(88);
    g.setColour(palette::textSecondary);
    g.drawText(currentItem.category, catArea, juce::Justification::centred, true);

    content.removeFromRight(8);
    auto instArea = content.removeFromRight(84);
    g.setColour(palette::textSecondary);
    g.drawText(currentItem.instrument, instArea, juce::Justification::centred, true);

    content.removeFromRight(8);
    auto keyArea = content.removeFromRight(80);
    g.setColour(currentItem.musicalKey != "--" ? palette::textPrimary : palette::textMuted);
    g.drawText(currentItem.musicalKey, keyArea, juce::Justification::centred, true);

    content.removeFromRight(8);
    auto bpmArea = content.removeFromRight(68);
    const juce::String bpmText = currentItem.bpm > 0 ? (juce::String(currentItem.bpm) + " BPM") : "-- BPM";
    g.setColour(currentItem.bpm > 0 ? palette::textPrimary : palette::textMuted);
    g.drawText(bpmText, bpmArea, juce::Justification::centred, false);

    content.removeFromRight(12);

    // Titulo y subtitulo
    auto titleArea = content.removeFromTop(content.getHeight() / 2 + 2);
    g.setFont(juce::FontOptions().withHeight(13.5f).withStyle("Bold"));
    g.setColour(palette::textPrimary);
    g.drawText(currentItem.title, titleArea, juce::Justification::bottomLeft, true);

    g.setFont(juce::FontOptions().withHeight(11.0f));
    g.setColour(palette::textSecondary);
    const juce::String subtitle = currentItem.sourceName + "  |  " + currentItem.localFile.getFileExtension().toUpperCase().substring(1);
    g.drawText(subtitle, content, juce::Justification::topLeft, true);
}

void SampleRowComponent::resized()
{
    auto area = getLocalBounds().reduced(10, 6);
    auto playArea = area.removeFromLeft(34).withSizeKeepingCentre(30, 30);
    playButton.setBounds(playArea);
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

    // canMoveFiles = false para copiar el WAV al Playlist de FL Studio sin borrar la cache local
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
