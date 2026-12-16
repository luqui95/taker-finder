#include "TransportFooterComponent.h"
#include "TakerLookAndFeel.h"
#include <cmath>

namespace taker
{

TransportFooterComponent::TransportFooterComponent()
{
    playPauseBtn.onClick = [this] { if (onPlayPause) onPlayPause(); };
    addAndMakeVisible(playPauseBtn);

    stopBtn.onClick = [this] { if (onStop) onStop(); };
    addAndMakeVisible(stopBtn);

    loopBtn.setClickingTogglesState(true);
    loopBtn.setToggleState(true, juce::dontSendNotification);
    loopBtn.onClick = [this]
    {
        if (onLoopChanged)
            onLoopChanged(loopBtn.getToggleState());
    };
    addAndMakeVisible(loopBtn);

    volumeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    volumeSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    volumeSlider.setRange(0.0, 1.2, 0.01);
    volumeSlider.setValue(0.85, juce::dontSendNotification);
    volumeSlider.setTooltip("Volumen de preescucha");
    volumeSlider.onValueChange = [this]
    {
        if (onGainChanged)
            onGainChanged(static_cast<float>(volumeSlider.getValue()));
    };
    addAndMakeVisible(volumeSlider);
}

juce::String TransportFooterComponent::formatTime(double seconds)
{
    if (seconds <= 0.0)
        return "0:00";
    const int total = juce::roundToInt(seconds);
    return juce::String(total / 60) + ":" + juce::String(total % 60).paddedLeft('0', 2);
}

void TransportFooterComponent::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(palette::bgPanel);
    g.fillRoundedRectangle(bounds, 8.0f);

    g.setColour(palette::borderSubtle);
    g.drawRoundedRectangle(bounds.reduced(0.5f), 8.0f, 1.0f);

    // Barra de progreso arriba del footer
    const auto barArea = getLocalBounds().reduced(12, 0).removeFromTop(4).translated(0, 5).toFloat();
    g.setColour(palette::bgControl);
    g.fillRoundedRectangle(barArea, 2.0f);

    if (progress > 0.0)
    {
        auto fill = barArea.withWidth(barArea.getWidth() * static_cast<float>(juce::jlimit(0.0, 1.0, progress)));
        g.setColour(palette::accentRed);
        g.fillRoundedRectangle(fill, 2.0f);
    }

    auto infoArea = getLocalBounds().reduced(12, 8);
    infoArea.removeFromTop(6);
    infoArea.removeFromLeft(210);
    infoArea.removeFromRight(130);

    auto timeArea = infoArea.removeFromRight(95);
    g.setFont(juce::FontOptions().withHeight(12.0f));
    g.setColour(palette::textSecondary);
    g.drawText(timeDisplay, timeArea, juce::Justification::centredRight, false);

    infoArea.removeFromRight(8);
    g.setFont(juce::FontOptions().withHeight(13.0f).withStyle("Bold"));
    g.setColour(playing ? palette::textPrimary : palette::textSecondary);
    g.drawText(trackTitle, infoArea, juce::Justification::centredLeft, true);
}

void TransportFooterComponent::resized()
{
    auto area = getLocalBounds().reduced(12, 8);
    area.removeFromTop(8);

    playPauseBtn.setBounds(area.removeFromLeft(66));
    area.removeFromLeft(6);
    stopBtn.setBounds(area.removeFromLeft(58));
    area.removeFromLeft(6);
    loopBtn.setBounds(area.removeFromLeft(58));

    volumeSlider.setBounds(area.removeFromRight(120));
}

void TransportFooterComponent::updateFromPlayer(const PreviewPlayer& player)
{
    const bool nowPlaying = player.isPlaying();
    const double pos = player.getCurrentPositionSeconds();
    const double len = player.getLengthInSeconds();
    const double norm = player.getNormalizedProgress();
    const auto file = player.getCurrentFile();

    const juce::String newTitle = file.existsAsFile()
        ? file.getFileNameWithoutExtension()
        : "Selecciona un sample para preescuchar";
    const juce::String newTime = formatTime(pos) + " / " + formatTime(len);

    if (loopBtn.getToggleState() != player.isLooping())
        loopBtn.setToggleState(player.isLooping(), juce::dontSendNotification);

    if (std::abs(volumeSlider.getValue() - static_cast<double>(player.getGain())) > 0.02)
        volumeSlider.setValue(static_cast<double>(player.getGain()), juce::dontSendNotification);

    if (nowPlaying != playing || newTitle != trackTitle || newTime != timeDisplay || std::abs(norm - progress) > 0.002)
    {
        playing = nowPlaying;
        trackTitle = newTitle;
        timeDisplay = newTime;
        progress = norm;
        playPauseBtn.setButtonText(playing ? "Pause" : "Play");
        playPauseBtn.setToggleState(playing, juce::dontSendNotification);
        repaint();
    }
}

} // namespace taker
