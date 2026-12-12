#include "KeyStudioLookAndFeel.h"

namespace KeyStudio
{

KeyStudioLookAndFeel::KeyStudioLookAndFeel()
{
    setColour(juce::ResizableWindow::backgroundColourId, Theme::bgDark);
    setColour(juce::Label::textColourId, Theme::textPrimary);
    setColour(juce::TextButton::buttonColourId, Theme::bgElevated);
    setColour(juce::TextButton::textColourOffId, Theme::textPrimary);
    setColour(juce::TextButton::textColourOnId, Theme::textPrimary);
    setColour(juce::ComboBox::backgroundColourId, Theme::bgRecessed);
    setColour(juce::ComboBox::textColourId, Theme::textPrimary);
    setColour(juce::ComboBox::outlineColourId, Theme::borderSubtle);
    setColour(juce::ComboBox::arrowColourId, Theme::textSecondary);
    setColour(juce::PopupMenu::backgroundColourId, Theme::bgElevated);
    setColour(juce::PopupMenu::textColourId, Theme::textPrimary);
    setColour(juce::PopupMenu::highlightedBackgroundColourId, Theme::accentViolet.withAlpha(0.85f));
    setColour(juce::TextEditor::backgroundColourId, Theme::bgRecessed);
    setColour(juce::TextEditor::textColourId, Theme::textPrimary);
    setColour(juce::TextEditor::outlineColourId, Theme::borderSubtle);
    setColour(juce::TextEditor::focusedOutlineColourId, Theme::accentViolet);
    setColour(juce::AlertWindow::backgroundColourId, Theme::bgPanel);
    setColour(juce::AlertWindow::textColourId, Theme::textPrimary);
    setColour(juce::AlertWindow::outlineColourId, Theme::borderSubtle);
    setColour(juce::ProgressBar::backgroundColourId, Theme::bgRecessed);
    setColour(juce::ProgressBar::foregroundColourId, Theme::accentViolet);
}

void KeyStudioLookAndFeel::drawButtonBackground(juce::Graphics& g,
                                                juce::Button& button,
                                                const juce::Colour& backgroundColour,
                                                bool shouldDrawButtonAsHighlighted,
                                                bool shouldDrawButtonAsDown)
{
    auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
    auto baseColour = backgroundColour;

    if (!button.isEnabled())
        baseColour = Theme::bgRecessed;
    else if (shouldDrawButtonAsDown)
        baseColour = baseColour.darker(0.18f);
    else if (shouldDrawButtonAsHighlighted)
        baseColour = baseColour.brighter(0.10f);

    juce::ColourGradient grad(baseColour.brighter(0.06f), bounds.getTopLeft(),
                              baseColour.darker(0.10f), bounds.getBottomLeft(), false);
    g.setGradientFill(grad);
    g.fillRoundedRectangle(bounds, 8.0f);

    if (button.isEnabled())
    {
        g.setColour(juce::Colours::white.withAlpha(shouldDrawButtonAsHighlighted ? 0.12f : 0.06f));
        g.drawHorizontalLine(static_cast<int>(bounds.getY() + 1.0f),
                               bounds.getX() + 7.0f, bounds.getRight() - 7.0f);
    }

    g.setColour(button.isEnabled()
                    ? (shouldDrawButtonAsHighlighted ? Theme::borderHighlight : Theme::borderSubtle)
                    : Theme::borderSubtle.withAlpha(0.35f));
    g.drawRoundedRectangle(bounds, 8.0f, 1.0f);
}

void KeyStudioLookAndFeel::drawButtonText(juce::Graphics& g,
                                          juce::TextButton& button,
                                          bool /*shouldDrawButtonAsHighlighted*/,
                                          bool /*shouldDrawButtonAsDown*/)
{
    const auto font = getTextButtonFont(button, button.getHeight());
    g.setFont(font);
    g.setColour(button.isEnabled() ? Theme::textPrimary : Theme::textMuted);

    const int leftIndent = juce::jmin(12, button.proportionOfWidth(0.15f));
    const int rightIndent = leftIndent;
    const int textWidth = button.getWidth() - leftIndent - rightIndent;

    if (textWidth > 0)
        g.drawFittedText(button.getButtonText(),
                         leftIndent, 0, textWidth, button.getHeight(),
                         juce::Justification::centred, 1);
}

void KeyStudioLookAndFeel::drawComboBox(juce::Graphics& g,
                                        int width, int height,
                                        bool /*isButtonDown*/,
                                        int buttonX, int buttonY, int buttonW, int buttonH,
                                        juce::ComboBox& box)
{
    auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f,
                                         static_cast<float>(height) - 1.0f);

    g.setColour(box.isEnabled() ? box.findColour(juce::ComboBox::backgroundColourId)
                                : Theme::bgRecessed.withAlpha(0.6f));
    g.fillRoundedRectangle(bounds, 7.0f);

    g.setColour(box.hasKeyboardFocus(true) ? Theme::accentViolet : Theme::borderSubtle);
    g.drawRoundedRectangle(bounds, 7.0f, 1.0f);

    juce::Path arrow;
    const float cx = static_cast<float>(buttonX) + static_cast<float>(buttonW) * 0.5f;
    const float cy = static_cast<float>(buttonY) + static_cast<float>(buttonH) * 0.5f;
    arrow.addTriangle(cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour(box.isEnabled() ? Theme::textSecondary : Theme::textMuted);
    g.fillPath(arrow);
}

void KeyStudioLookAndFeel::drawToggleButton(juce::Graphics& g,
                                            juce::ToggleButton& button,
                                            bool shouldDrawButtonAsHighlighted,
                                            bool /*shouldDrawButtonAsDown*/)
{
    const float pillW = 38.0f;
    const float pillH = 21.0f;
    const float pillX = 2.0f;
    const float pillY = (static_cast<float>(button.getHeight()) - pillH) * 0.5f;
    auto pill = juce::Rectangle<float>(pillX, pillY, pillW, pillH);

    const bool on = button.getToggleState();
    g.setColour(on ? Theme::accentViolet : Theme::bgRecessed);
    g.fillRoundedRectangle(pill, pillH * 0.5f);

    g.setColour(on ? Theme::accentVioletLt.withAlpha(0.65f)
                   : (shouldDrawButtonAsHighlighted ? Theme::borderHighlight : Theme::borderSubtle));
    g.drawRoundedRectangle(pill, pillH * 0.5f, 1.0f);

    const float knobD = 15.0f;
    const float knobX = on ? (pill.getRight() - knobD - 3.0f) : (pill.getX() + 3.0f);
    const float knobY = pill.getCentreY() - knobD * 0.5f;
    g.setColour(juce::Colours::white);
    g.fillEllipse(knobX, knobY, knobD, knobD);

    g.setColour(button.isEnabled() ? Theme::textPrimary : Theme::textMuted);
    g.setFont(juce::Font(13.0f));
    g.drawText(button.getButtonText(),
               juce::Rectangle<float>(pill.getRight() + 10.0f, 0.0f,
                                      static_cast<float>(button.getWidth()) - pill.getRight() - 12.0f,
                                      static_cast<float>(button.getHeight())),
               juce::Justification::centredLeft, true);
}

juce::Font KeyStudioLookAndFeel::getComboBoxFont(juce::ComboBox& /*box*/)
{
    return juce::Font(13.0f);
}

juce::Font KeyStudioLookAndFeel::getTextButtonFont(juce::TextButton& /*button*/, int /*buttonHeight*/)
{
    return juce::Font(12.5f, juce::Font::bold);
}

} // namespace KeyStudio
