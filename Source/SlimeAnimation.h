#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

// Handles slime animation frames
class SlimeAnimation
{
public:
    SlimeAnimation();
    
    void loadFrames();
    void update(bool isSinging);
    
    juce::Image getLeftFrame() const;
    juce::Image getRightFrame() const;
    bool isLoaded() const { return framesLoaded; }
    
private:
    std::vector<juce::Image> slimeFrames;
    int currentFrameLeft = 0;
    int currentFrameRight = 0;
    bool framesLoaded = false;
};
