#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class RotatedImageComponent : public juce::Component
{
public:
    RotatedImageComponent() = default;
    
    void setImage(const juce::Image& img) { image = img; repaint(); }
    void setRotation(float degrees) { rotationDegrees = degrees; repaint(); }
    
    void paint(juce::Graphics& g) override
    {
        if (!image.isValid()) return;
        
        auto bounds = getLocalBounds().toFloat();
        auto center = bounds.getCentre();
        
        // Apply rotation around center
        juce::AffineTransform transform = juce::AffineTransform::rotation(
            juce::degreesToRadians(rotationDegrees), center.x, center.y);
        
        g.addTransform(transform);
        g.drawImage(image, bounds);
    }
    
private:
    juce::Image image;
    float rotationDegrees = 0.0f;
};
