#include "TakerLookAndFeel.h"

namespace taker
{

TakerLookAndFeel::TakerLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, palette::bgPrimary);
    setColour(juce::TextButton::buttonColourId, palette::bgControl);
    setColour(juce::TextButton::buttonOnColourId, palette::accentRed);
    setColour(juce::TextButton::textColourOffId, palette::textPrimary);
    setColour(juce::TextButton::textColourOnId, palette::textPrimary);

    setColour(juce::ComboBox::backgroundColourId, palette::bgControl);
    setColour(juce::ComboBox::textColourId, palette::textPrimary);
    setColour(juce::ComboBox::outlineColourId, palette::borderSubtle);
    setColour(juce::ComboBox::arrowColourId, palette::textSecondary);

    setColour(juce::PopupMenu::backgroundColourId, palette::bgPanel);
    setColour(juce::PopupMenu::textColourId, palette::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, palette::accentRed);
    setColour(juce::PopupMenu::highlightedTextColourId, palette::textPrimary);

    setColour(juce::TextEditor::backgroundColourId, palette::bgControl);
    setColour(juce::TextEditor::textColourId, palette::textPrimary);
    setColour(juce::TextEditor::outlineColourId, palette::borderSubtle);
    setColour(juce::TextEditor::focusedOutlineColourId, palette::accentRed);
    setColour(juce::CaretComponent::caretColourId, palette::accentRed);

    setColour(juce::ListBox::backgroundColourId, palette::bgPrimary);
    setColour(juce::ListBox::outlineColourId, palette::borderSubtle);

    setColour(juce::Slider::trackColourId, palette::borderSubtle);
    setColour(juce::Slider::thumbColourId, palette::accentRed);
}

void TakerLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                            juce::Button& button,
                                            const juce::Colour& backgroundColour,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto base = button.getToggleState() ? palette::accentRed : backgroundColour;

    if (shouldDrawButtonAsDown)
        base = base.brighter(0.18f);
    else if (shouldDrawButtonAsHighlighted)
        base = button.getToggleState() ? palette::accentRedHover : base.brighter(0.10f);

    g.setColour(base);
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(button.getToggleState() ? palette::accentRedHover : palette::borderSubtle);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

void TakerLookAndFeel::drawButtonText(juce::Graphics& g,
                                      juce::TextButton& button,
                                      bool shouldDrawButtonAsHighlighted,
                                      bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
    g.setFont(juce::FontOptions().withHeight(12.5f).withStyle("Bold"));
    g.setColour(button.isEnabled() ? palette::textPrimary : palette::textMuted);
    g.drawText(button.getButtonText(), button.getLocalBounds().reduced(6, 2), juce::Justification::centred, true);
}

void TakerLookAndFeel::drawComboBox(juce::Graphics& g,
                                    int width,
                                    int height,
                                    bool isButtonDown,
                                    int buttonX,
                                    int buttonY,
                                    int buttonW,
                                    int buttonH,
                                    juce::ComboBox& box)
{
    juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH);
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);

    g.setColour(palette::bgControl);
    g.fillRoundedRectangle(bounds, 5.0f);

    g.setColour(box.hasKeyboardFocus(true) ? palette::accentRed : palette::borderSubtle);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float>(width - 14);
    const float cy = static_cast<float>(height) * 0.5f;
    arrow.startNewSubPath(cx - 4.0f, cy - 2.0f);
    arrow.lineTo(cx, cy + 3.0f);
    arrow.lineTo(cx + 4.0f, cy - 2.0f);

    g.setColour(palette::textSecondary);
    g.strokePath(arrow, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void TakerLookAndFeel::fillTextEditorBackground(juce::Graphics& g,
                                                int width,
                                                int height,
                                                juce::TextEditor& editor)
{
    juce::ignoreUnused(editor);
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(palette::bgControl);
    g.fillRoundedRectangle(bounds, 5.0f);
}

void TakerLookAndFeel::drawTextEditorOutline(juce::Graphics& g,
                                             int width,
                                             int height,
                                             juce::TextEditor& editor)
{
    const auto bounds = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
    g.setColour(editor.hasKeyboardFocus(true) ? palette::accentRed : palette::borderSubtle);
    g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
}

void TakerLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                        int x,
                                        int y,
                                        int width,
                                        int height,
                                        float sliderPos,
                                        float minSliderPos,
                                        float maxSliderPos,
                                        juce::Slider::SliderStyle style,
                                        juce::Slider& slider)
{
    juce::ignoreUnused(minSliderPos, maxSliderPos, slider);
    if (style != juce::Slider::LinearHorizontal)
        return;

    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float left = static_cast<float>(x);
    const float right = static_cast<float>(x + width);

    g.setColour(palette::borderSubtle);
    g.fillRoundedRectangle(left, cy - 2.0f, right - left, 4.0f, 2.0f);

    g.setColour(palette::accentRed);
    g.fillRoundedRectangle(left, cy - 2.0f, juce::jmax(0.0f, sliderPos - left), 4.0f, 2.0f);

    g.setColour(palette::textPrimary);
    g.fillEllipse(sliderPos - 5.5f, cy - 5.5f, 11.0f, 11.0f);
}

void TakerLookAndFeel::drawScrollbar(juce::Graphics& g,
                                     juce::ScrollBar& scrollbar,
                                     int x,
                                     int y,
                                     int width,
                                     int height,
                                     bool isScrollbarVertical,
                                     int thumbStartPosition,
                                     int thumbSize,
                                     bool isMouseOver,
                                     bool isMouseDown)
{
    juce::ignoreUnused(scrollbar);
    g.setColour(palette::bgPrimary);
    g.fillRect(x, y, width, height);

    const auto thumbColour = (isMouseOver || isMouseDown) ? palette::accentRed : palette::borderSubtle;
    g.setColour(thumbColour);

    if (isScrollbarVertical)
        g.fillRoundedRectangle(static_cast<float>(x + 2), static_cast<float>(thumbStartPosition),
                               static_cast<float>(width - 4), static_cast<float>(thumbSize), 3.0f);
    else
        g.fillRoundedRectangle(static_cast<float>(thumbStartPosition), static_cast<float>(y + 2),
                               static_cast<float>(thumbSize), static_cast<float>(height - 4), 3.0f);
}

} // namespace taker
