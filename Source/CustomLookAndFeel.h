#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>

class MoogLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MoogLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, juce::Colour(0xff0a0a0f));
    }
    
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                         float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                         juce::Slider& slider) override
    {
        auto radius = juce::jmin(width / 2, height / 2) - 8.0f;
        auto centreX = x + width * 0.5f;
        auto centreY = y + height * 0.5f;
        auto rx = centreX - radius;
        auto ry = centreY - radius;
        auto rw = radius * 2.0f;
        auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        
        // Ghostly outer glow
        g.setColour(juce::Colour(0x308744F2));
        g.fillEllipse(rx - 3, ry - 3, rw + 6, rw + 6);
        
        // Outer shadow
        g.setColour(juce::Colour(0x60000000));
        g.fillEllipse(rx + 2, ry + 2, rw, rw);
        
        // Weathered metal ring
        juce::ColourGradient gradient(
            juce::Colour(0xff3a3540), centreX, ry,
            juce::Colour(0xff2a2530), centreX, ry + rw,
            false);
        g.setGradientFill(gradient);
        g.fillEllipse(rx, ry, rw, rw);
        
        // Rust/age spots
        g.setColour(juce::Colour(0x20ff8844));
        g.fillEllipse(rx + rw * 0.2f, ry + rw * 0.3f, rw * 0.15f, rw * 0.15f);
        g.fillEllipse(rx + rw * 0.7f, ry + rw * 0.6f, rw * 0.1f, rw * 0.1f);
        
        // Inner shadow
        g.setColour(juce::Colour(0x80000000));
        g.fillEllipse(rx + 4, ry + 4, rw - 8, rw - 8);
        
        // Inner circle (dark)
        g.setColour(juce::Colour(0xff1a1520));
        g.fillEllipse(rx + 5, ry + 5, rw - 10, rw - 10);
        
        // Ghostly highlight
        g.setColour(juce::Colour(0x158744F2));
        g.fillEllipse(rx + 7, ry + 7, rw * 0.25f, rw * 0.25f);
        
        // Value arc (purple ghost glow)
        juce::Path valueArc;
        valueArc.addCentredArc(centreX, centreY, radius - 2, radius - 2,
                              0.0f, rotaryStartAngle, angle, true);
        
        g.setColour(juce::Colour(0xff8744F2));
        g.strokePath(valueArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved,
                                                     juce::PathStrokeType::rounded));
        
        // Pointer (rusty metal)
        juce::Path pointer;
        auto pointerLength = radius * 0.55f;
        auto pointerThickness = 2.5f;
        pointer.addRectangle(-pointerThickness * 0.5f, -radius + 10, pointerThickness, pointerLength);
        pointer.applyTransform(juce::AffineTransform::rotation(angle).translated(centreX, centreY));
        
        g.setColour(juce::Colour(0xff8744F2));
        g.fillPath(pointer);
        
        // Pointer glow
        g.setColour(juce::Colour(0x508744F2));
        g.fillEllipse(centreX - 8, centreY - 8, 16, 16);
        
        // Center dot (glowing) - larger for the one knob
        g.setColour(juce::Colour(0xff8744F2));
        g.fillEllipse(centreX - 5, centreY - 5, 10, 10);
        
        // Extra glow for intensity
        g.setColour(juce::Colour(0x308744F2));
        g.fillEllipse(centreX - 10, centreY - 10, 20, 20);
    }
    
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                     int buttonX, int buttonY, int buttonW, int buttonH,
                     juce::ComboBox& box) override
    {
        auto cornerSize = 5.0f;
        juce::Rectangle<int> boxBounds(0, 0, width, height);
        
        // Weathered background
        g.setColour(juce::Colour(0xff2a2530));
        g.fillRoundedRectangle(boxBounds.toFloat(), cornerSize);
        
        // Ghostly border
        g.setColour(box.hasKeyboardFocus(true) ? juce::Colour(0xff8744F2) : juce::Colour(0xff8744F2).withAlpha(0.4f));
        g.drawRoundedRectangle(boxBounds.toFloat().reduced(0.5f, 0.5f), cornerSize, 1.5f);
        
        // Arrow
        juce::Rectangle<int> arrowZone(width - 20, 0, 20, height);
        juce::Path path;
        path.startNewSubPath(arrowZone.getX() + 5.0f, arrowZone.getCentreY() - 2.0f);
        path.lineTo(arrowZone.getCentreX(), arrowZone.getCentreY() + 3.0f);
        path.lineTo(arrowZone.getRight() - 5.0f, arrowZone.getCentreY() - 2.0f);
        
        g.setColour(juce::Colour(0xff8744F2));
        g.strokePath(path, juce::PathStrokeType(2.0f));
    }
    
    juce::Font getLabelFont(juce::Label& label) override
    {
        return juce::Font(11.0f, juce::Font::bold);
    }
};
