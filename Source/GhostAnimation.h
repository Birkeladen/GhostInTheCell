#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

// Handles ghost animation state and frame management
class GhostAnimation
{
public:
    GhostAnimation();
    
    void loadFrames();
    void update(float intensity, float audioLevel);
    void updateFramePlayback();
    
    juce::Image getCurrentFrame() const;
    juce::Image getFrame(int frameIndex) const;
    bool isLoaded() const { return framesLoaded; }
    int getFrameCount() const { return static_cast<int>(ghostFrames.size()); }
    
    // State accessors
    bool getIsSinging() const { return isSinging; }
    bool getInTransition() const { return inTransition; }
    double getCurrentIntensity() const { return currentIntensity; }
    juce::String getCurrentEmotion() const { return currentEmotion; }
    
    // Audio level with hysteresis
    void updateAudioLevel(float level);
    float getSmoothedAudioLevel() const { return audioLevelSmoothed; }
    
private:
    juce::String getEmotionFromIntensity(float intensity);
    
    // Animation frames
    std::vector<juce::Image> ghostFrames;
    int currentFrame = 0;
    bool framesLoaded = false;
    bool idleReverse = false;
    
    // State
    bool isSinging = false;
    bool wasSinging = false;
    bool inTransition = false;
    int transitionFrameDelay = 0;
    
    double currentIntensity = 0.0;
    juce::String currentEmotion = "sad";
    juce::String previousEmotion = "sad";
    
    // Audio level
    float audioLevelSmoothed = 0.0f;
    static constexpr float SINGING_THRESHOLD = 0.5f;
    static constexpr float SINGING_RELEASE_THRESHOLD = 0.2f;
};
