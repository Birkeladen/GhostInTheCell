#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

class LeverComponent : public juce::Component,
                       private juce::Timer
{
public:
    LeverComponent()
    {
        // Load all 7 lever frames
        frames[0] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe1_png, BinaryData::ezgifframe1_pngSize);
        frames[1] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe2_png, BinaryData::ezgifframe2_pngSize);
        frames[2] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe3_png, BinaryData::ezgifframe3_pngSize);
        frames[3] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe4_png, BinaryData::ezgifframe4_pngSize);
        frames[4] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe5_png, BinaryData::ezgifframe5_pngSize);
        frames[5] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe6_png, BinaryData::ezgifframe6_pngSize);
        frames[6] = juce::ImageCache::getFromMemory(BinaryData::ezgifframe7_png, BinaryData::ezgifframe7_pngSize);
        

    }
    
    ~LeverComponent() override { stopTimer(); }
    
    void paint(juce::Graphics& g) override
    {
        if (frames[currentFrame].isValid())
        {
            g.drawImage(frames[currentFrame], getLocalBounds().toFloat());
        }
        

    }
    
    void mouseDown(const juce::MouseEvent&) override
    {
        // Toggle the lever
        if (!isAnimating)
        {
            isOn = !isOn;
            isAnimating = true;
            startTimerHz(30);  // 30 FPS animation
        }
    }
    
    void setOn(bool shouldBeOn)
    {
        if (isOn != shouldBeOn && !isAnimating)
        {
            isOn = shouldBeOn;
            isAnimating = true;
            startTimerHz(30);
        }
    }
    
    bool getIsOn() const { return isOn; }
    
    // Callback when lever finishes toggling ON
    std::function<void()> onLeverOn;
    // Callback when lever finishes toggling OFF
    std::function<void()> onLeverOff;

private:
    void timerCallback() override
    {
        if (isOn)
        {
            // Animate from frame 0 to 6
            if (currentFrame < 6)
            {
                currentFrame++;
                repaint();
            }
            else
            {
                isAnimating = false;
                stopTimer();
                if (onLeverOn) onLeverOn();
            }
        }
        else
        {
            // Animate from frame 6 to 0
            if (currentFrame > 0)
            {
                currentFrame--;
                repaint();
            }
            else
            {
                isAnimating = false;
                stopTimer();
                if (onLeverOff) onLeverOff();
            }
        }
    }
    
    juce::Image frames[7];
    int currentFrame = 0;
    bool isOn = false;
    bool isAnimating = false;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LeverComponent)
};
