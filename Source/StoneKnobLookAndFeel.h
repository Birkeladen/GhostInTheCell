#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

// Custom LookAndFeel that draws knobs using the stone button images
class StoneKnobLookAndFeel : public juce::LookAndFeel_V4
{
public:
    enum class KnobSize { Master, Secondary, Tertiary, Small, Tiny };
    
    StoneKnobLookAndFeel(KnobSize size = KnobSize::Secondary)
        : knobSize(size)
    {
        loadKnobImage();
    }
    
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider&) override
    {
        auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y), 
                                              static_cast<float>(width), static_cast<float>(height));
        auto centre = bounds.getCentre();
        
        // Calculate rotation angle based on slider position
        auto angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
        
        if (knobImage.isValid())
        {
            // Rotate the entire image around its center
            auto transform = juce::AffineTransform::rotation(angle, 
                static_cast<float>(knobImage.getWidth()) / 2.0f, 
                static_cast<float>(knobImage.getHeight()) / 2.0f);
            
            // Scale to fit bounds
            float scale = juce::jmin(bounds.getWidth() / static_cast<float>(knobImage.getWidth()),
                                     bounds.getHeight() / static_cast<float>(knobImage.getHeight()));
            
            transform = transform.scaled(scale, scale);
            transform = transform.translated(centre.x - (static_cast<float>(knobImage.getWidth()) * scale) / 2.0f,
                                             centre.y - (static_cast<float>(knobImage.getHeight()) * scale) / 2.0f);
            
            g.drawImageTransformed(knobImage, transform);
        }
        else
        {
            // Fallback stone background
            drawStoneFallback(g, bounds);
        }
    }
    
    void setKnobSize(KnobSize size)
    {
        knobSize = size;
        loadKnobImage();
    }

private:
    KnobSize knobSize;
    juce::Image knobImage;
    
    void loadKnobImage()
    {
        switch (knobSize)
        {
            case KnobSize::Master:
                knobImage = juce::ImageCache::getFromMemory(BinaryData::button1_png, BinaryData::button1_pngSize);
                break;
            case KnobSize::Secondary:
                knobImage = juce::ImageCache::getFromMemory(BinaryData::button2_png, BinaryData::button2_pngSize);
                break;
            case KnobSize::Tertiary:
                knobImage = juce::ImageCache::getFromMemory(BinaryData::button3_png, BinaryData::button3_pngSize);
                break;
            case KnobSize::Small:
                knobImage = juce::ImageCache::getFromMemory(BinaryData::button4_png, BinaryData::button4_pngSize);
                break;
            case KnobSize::Tiny:
                knobImage = juce::ImageCache::getFromMemory(BinaryData::button5_png, BinaryData::button5_pngSize);
                break;
        }
    }
    
    void drawStoneFallback(juce::Graphics& g, juce::Rectangle<float> bounds)
    {
        // Stone colors
        g.setGradientFill(juce::ColourGradient(
            juce::Colour(0xff2B3033), bounds.getX(), bounds.getY(),
            juce::Colour(0xff212526), bounds.getRight(), bounds.getBottom(), false));
        g.fillEllipse(bounds);
        
        // Dark edge
        g.setColour(juce::Colour(0xff0F1314));
        g.drawEllipse(bounds.reduced(1.0f), 2.0f);
    }
};
