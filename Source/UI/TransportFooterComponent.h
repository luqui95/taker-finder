#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Audio/PreviewPlayer.h"
#include <functional>

namespace taker
{

class TransportFooterComponent final : public juce::Component
{
public:
    TransportFooterComponent();

    void paint(juce::Graphics& g) override;
    void resized() override;

    void updateFromPlayer(const PreviewPlayer& player);

    std::function<void()> onPlayPause;
    std::function<void()> onStop;
    std::function<void(bool)> onLoopChanged;
    std::function<void(float)> onGainChanged;

private:
    static juce::String formatTime(double seconds);

    juce::TextButton playPauseBtn { "Play" };
    juce::TextButton stopBtn      { "Stop" };
    juce::TextButton loopBtn      { "Loop" };
    juce::Slider volumeSlider;

    juce::String trackTitle { "Ningun sample seleccionado" };
    juce::String timeDisplay { "0:00 / 0:00" };
    double progress = 0.0;
    bool playing = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TransportFooterComponent)
};

} // namespace taker
