#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace KeyStudio
{

namespace Theme
{
    // Soothing midnight-slate DAW palette (easy on the eyes for long sessions)
    inline const juce::Colour bgDark          { 0xFF0C0F14 };
    inline const juce::Colour bgPanel         { 0xFF141821 };
    inline const juce::Colour bgRecessed      { 0xFF0F131B };
    inline const juce::Colour bgElevated      { 0xFF1C2230 };
    inline const juce::Colour borderSubtle    { 0xFF262E3F };
    inline const juce::Colour borderHighlight { 0xFF39455E };

    inline const juce::Colour textPrimary     { 0xFFEDF2F7 };
    inline const juce::Colour textSecondary   { 0xFF9AA5B8 };
    inline const juce::Colour textMuted       { 0xFF647187 };

    // Soft, musical studio accents
    inline const juce::Colour accentViolet    { 0xFF7B68EE };
    inline const juce::Colour accentVioletLt  { 0xFFA594F9 };
    inline const juce::Colour accentCyan      { 0xFF4CC9F0 };
    inline const juce::Colour accentBlue      { 0xFF4895EF };
    inline const juce::Colour statusGreen     { 0xFF2EC4B6 };
    inline const juce::Colour statusAmber     { 0xFFF4A261 };
    inline const juce::Colour statusRed       { 0xFFE76F51 };
}

class KeyStudioLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KeyStudioLookAndFeel();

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
                      int width, int height,
                      bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override;

    void drawToggleButton(juce::Graphics& g,
                          juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    juce::Font getComboBoxFont(juce::ComboBox& box) override;
    juce::Font getTextButtonFont(juce::TextButton& button, int buttonHeight) override;
};

} // namespace KeyStudio
