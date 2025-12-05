#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class CarvedLabelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    CarvedLabelLookAndFeel() = default;
    
    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        auto bounds = label.getLocalBounds().toFloat();
        auto text = label.getText();
        auto font = label.getFont();
        
        g.setFont(font);
        g.setColour(juce::Colour(0xff6EFAEE));  // Teal color
        g.drawText(text, bounds, label.getJustificationType(), false);
    }
};

class DeepCarvedLabelLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DeepCarvedLabelLookAndFeel() = default;
    
    void drawLabel(juce::Graphics& g, juce::Label& label) override
    {
        auto bounds = label.getLocalBounds().toFloat();
        auto text = label.getText();
        auto font = label.getFont();
        
        g.setFont(font);
        g.setColour(juce::Colour(0xff6EFAEE));  // Teal color
        g.drawText(text, bounds, label.getJustificationType(), false);
    }
};
