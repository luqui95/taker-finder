#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace taker
{

namespace palette
{
    inline const juce::Colour bgPrimary       { 0xFF0A0A0C };
    inline const juce::Colour bgPanel         { 0xFF121217 };
    inline const juce::Colour bgControl       { 0xFF191920 };
    inline const juce::Colour bgRow           { 0xFF14141A };
    inline const juce::Colour bgRowHover      { 0xFF1D1D25 };
    inline const juce::Colour bgRowSelected   { 0xFF241418 };
    inline const juce::Colour borderSubtle    { 0xFF282834 };
    inline const juce::Colour textPrimary     { 0xFFF5F5F7 };
    inline const juce::Colour textSecondary   { 0xFF9A9AA8 };
    inline const juce::Colour textMuted       { 0xFF666674 };
    inline const juce::Colour accentRed       { 0xFFE5192B };
    inline const juce::Colour accentRedHover  { 0xFFFF2B3E };
    inline const juce::Colour accentRedMuted  { 0x33E5192B };
}

class TakerLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TakerLookAndFeel();

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override;

    void drawButtonText(juce::Graphics& g,
                        juce::TextButton& button,
                        bool shouldDrawButtonAsHighlighted,
                        bool shouldDrawButtonAsDown) override;

    void drawComboBox(juce::Graphics& g,
                      int width,
                      int height,
                      bool isButtonDown,
                      int buttonX,
                      int buttonY,
                      int buttonW,
                      int buttonH,
                      juce::ComboBox& box) override;

    void fillTextEditorBackground(juce::Graphics& g,
                                  int width,
                                  int height,
                                  juce::TextEditor& editor) override;

    void drawTextEditorOutline(juce::Graphics& g,
                               int width,
                               int height,
                               juce::TextEditor& editor) override;

    void drawLinearSlider(juce::Graphics& g,
                          int x,
                          int y,
                          int width,
                          int height,
                          float sliderPos,
                          float minSliderPos,
                          float maxSliderPos,
                          juce::Slider::SliderStyle style,
                          juce::Slider& slider) override;

    void drawScrollbar(juce::Graphics& g,
                       juce::ScrollBar& scrollbar,
                       int x,
                       int y,
                       int width,
                       int height,
                       bool isScrollbarVertical,
                       int thumbStartPosition,
                       int thumbSize,
                       bool isMouseOver,
                       bool isMouseDown) override;
};

} // namespace taker
