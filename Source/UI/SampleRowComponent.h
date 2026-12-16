#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Core/SampleItem.h"
#include <functional>

namespace taker
{

class SampleRowComponent final : public juce::Component
{
public:
    SampleRowComponent();

    void setSampleData(const SampleItem& item, int rowIdx, bool isSelected, bool isPlaying);

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseEnter(const juce::MouseEvent& event) override;
    void mouseExit(const juce::MouseEvent& event) override;
    void mouseDown(const juce::MouseEvent& event) override;
    void mouseDrag(const juce::MouseEvent& event) override;
    void mouseUp(const juce::MouseEvent& event) override;

    std::function<void(int)> onSelectRow;
    std::function<void(int)> onPlayToggle;
    std::function<void(int)> onDownloadRow;

private:
    class PlayButton final : public juce::Button
    {
    public:
        PlayButton() : juce::Button("Play") {}
        void setActivePlaying(bool shouldBePlaying) { playing = shouldBePlaying; repaint(); }
        void paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override;

    private:
        bool playing = false;
    };

    static juce::String formatDuration(double seconds);

    SampleItem currentItem;
    int rowIndex = -1;
    bool selected = false;
    bool hovered = false;
    bool externalDragStarted = false;

    PlayButton playButton;
    juce::TextButton downloadButton { "DESCARGAR" };
    juce::Rectangle<int> dragBadgeBounds;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SampleRowComponent)
};

} // namespace taker
