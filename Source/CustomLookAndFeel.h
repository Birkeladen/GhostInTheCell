#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>

class MoogLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MoogLookAndFeel();
    ~MoogLookAndFeel() override = default;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                         juce::Slider& slider) override;

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                     int buttonX, int buttonY, int buttonW, int buttonH,
                     juce::ComboBox& box) override;

    juce::Font getLabelFont(juce::Label& label) override;

    // Centralized label drawing so we can apply a glow effect to all Labels
    void drawLabel(juce::Graphics& g, juce::Label& label) override;

private:
    // Holds the compiled-in knob image (loaded from BinaryData in the .cpp constructor)
    juce::Image knobImage;
    juce::Font creepsterFont;
};
