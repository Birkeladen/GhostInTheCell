#include "GhostAnimation.h"
#include "BinaryData.h"

GhostAnimation::GhostAnimation()
{
}

void GhostAnimation::loadFrames()
{
    ghostFrames.clear();
    
    // Load all 111 ghost animation frames
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0001_png, BinaryData::ghost_nometa_out0001_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0002_png, BinaryData::ghost_nometa_out0002_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0003_png, BinaryData::ghost_nometa_out0003_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0004_png, BinaryData::ghost_nometa_out0004_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0005_png, BinaryData::ghost_nometa_out0005_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0006_png, BinaryData::ghost_nometa_out0006_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0007_png, BinaryData::ghost_nometa_out0007_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0008_png, BinaryData::ghost_nometa_out0008_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0009_png, BinaryData::ghost_nometa_out0009_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0010_png, BinaryData::ghost_nometa_out0010_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0011_png, BinaryData::ghost_nometa_out0011_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0012_png, BinaryData::ghost_nometa_out0012_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0013_png, BinaryData::ghost_nometa_out0013_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0014_png, BinaryData::ghost_nometa_out0014_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0015_png, BinaryData::ghost_nometa_out0015_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0016_png, BinaryData::ghost_nometa_out0016_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0017_png, BinaryData::ghost_nometa_out0017_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0018_png, BinaryData::ghost_nometa_out0018_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0019_png, BinaryData::ghost_nometa_out0019_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0020_png, BinaryData::ghost_nometa_out0020_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0021_png, BinaryData::ghost_nometa_out0021_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0022_png, BinaryData::ghost_nometa_out0022_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0023_png, BinaryData::ghost_nometa_out0023_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0024_png, BinaryData::ghost_nometa_out0024_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0025_png, BinaryData::ghost_nometa_out0025_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0026_png, BinaryData::ghost_nometa_out0026_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0027_png, BinaryData::ghost_nometa_out0027_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0028_png, BinaryData::ghost_nometa_out0028_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0029_png, BinaryData::ghost_nometa_out0029_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0030_png, BinaryData::ghost_nometa_out0030_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0031_png, BinaryData::ghost_nometa_out0031_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0032_png, BinaryData::ghost_nometa_out0032_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0033_png, BinaryData::ghost_nometa_out0033_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0034_png, BinaryData::ghost_nometa_out0034_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0035_png, BinaryData::ghost_nometa_out0035_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0036_png, BinaryData::ghost_nometa_out0036_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0037_png, BinaryData::ghost_nometa_out0037_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0038_png, BinaryData::ghost_nometa_out0038_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0039_png, BinaryData::ghost_nometa_out0039_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0040_png, BinaryData::ghost_nometa_out0040_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0041_png, BinaryData::ghost_nometa_out0041_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0042_png, BinaryData::ghost_nometa_out0042_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0043_png, BinaryData::ghost_nometa_out0043_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0044_png, BinaryData::ghost_nometa_out0044_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0045_png, BinaryData::ghost_nometa_out0045_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0046_png, BinaryData::ghost_nometa_out0046_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0047_png, BinaryData::ghost_nometa_out0047_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0048_png, BinaryData::ghost_nometa_out0048_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0049_png, BinaryData::ghost_nometa_out0049_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0050_png, BinaryData::ghost_nometa_out0050_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0051_png, BinaryData::ghost_nometa_out0051_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0052_png, BinaryData::ghost_nometa_out0052_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0053_png, BinaryData::ghost_nometa_out0053_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0054_png, BinaryData::ghost_nometa_out0054_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0055_png, BinaryData::ghost_nometa_out0055_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0056_png, BinaryData::ghost_nometa_out0056_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0057_png, BinaryData::ghost_nometa_out0057_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0058_png, BinaryData::ghost_nometa_out0058_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0059_png, BinaryData::ghost_nometa_out0059_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0060_png, BinaryData::ghost_nometa_out0060_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0061_png, BinaryData::ghost_nometa_out0061_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0062_png, BinaryData::ghost_nometa_out0062_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0063_png, BinaryData::ghost_nometa_out0063_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0064_png, BinaryData::ghost_nometa_out0064_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0065_png, BinaryData::ghost_nometa_out0065_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0066_png, BinaryData::ghost_nometa_out0066_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0067_png, BinaryData::ghost_nometa_out0067_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0068_png, BinaryData::ghost_nometa_out0068_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0069_png, BinaryData::ghost_nometa_out0069_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0070_png, BinaryData::ghost_nometa_out0070_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0071_png, BinaryData::ghost_nometa_out0071_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0072_png, BinaryData::ghost_nometa_out0072_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0073_png, BinaryData::ghost_nometa_out0073_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0074_png, BinaryData::ghost_nometa_out0074_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0075_png, BinaryData::ghost_nometa_out0075_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0076_png, BinaryData::ghost_nometa_out0076_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0077_png, BinaryData::ghost_nometa_out0077_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0078_png, BinaryData::ghost_nometa_out0078_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0079_png, BinaryData::ghost_nometa_out0079_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0080_png, BinaryData::ghost_nometa_out0080_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0081_png, BinaryData::ghost_nometa_out0081_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0082_png, BinaryData::ghost_nometa_out0082_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0083_png, BinaryData::ghost_nometa_out0083_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0084_png, BinaryData::ghost_nometa_out0084_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0085_png, BinaryData::ghost_nometa_out0085_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0086_png, BinaryData::ghost_nometa_out0086_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0087_png, BinaryData::ghost_nometa_out0087_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0088_png, BinaryData::ghost_nometa_out0088_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0089_png, BinaryData::ghost_nometa_out0089_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0090_png, BinaryData::ghost_nometa_out0090_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0091_png, BinaryData::ghost_nometa_out0091_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0092_png, BinaryData::ghost_nometa_out0092_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0093_png, BinaryData::ghost_nometa_out0093_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0094_png, BinaryData::ghost_nometa_out0094_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0095_png, BinaryData::ghost_nometa_out0095_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0096_png, BinaryData::ghost_nometa_out0096_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0097_png, BinaryData::ghost_nometa_out0097_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0098_png, BinaryData::ghost_nometa_out0098_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0099_png, BinaryData::ghost_nometa_out0099_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0100_png, BinaryData::ghost_nometa_out0100_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0101_png, BinaryData::ghost_nometa_out0101_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0102_png, BinaryData::ghost_nometa_out0102_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0103_png, BinaryData::ghost_nometa_out0103_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0104_png, BinaryData::ghost_nometa_out0104_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0105_png, BinaryData::ghost_nometa_out0105_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0106_png, BinaryData::ghost_nometa_out0106_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0107_png, BinaryData::ghost_nometa_out0107_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0108_png, BinaryData::ghost_nometa_out0108_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0109_png, BinaryData::ghost_nometa_out0109_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0110_png, BinaryData::ghost_nometa_out0110_pngSize));
    ghostFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ghost_nometa_out0111_png, BinaryData::ghost_nometa_out0111_pngSize));

    if (!ghostFrames.empty())
    {
        framesLoaded = true;
        DBG("Loaded " << ghostFrames.size() << " ghost frames");
    }
}

juce::Image GhostAnimation::getCurrentFrame() const
{
    if (framesLoaded && currentFrame < static_cast<int>(ghostFrames.size()))
        return ghostFrames[currentFrame];
    return juce::Image();
}

juce::Image GhostAnimation::getFrame(int frameIndex) const
{
    if (framesLoaded && frameIndex >= 0 && frameIndex < static_cast<int>(ghostFrames.size()))
        return ghostFrames[frameIndex];
    return juce::Image();
}

juce::String GhostAnimation::getEmotionFromIntensity(float intensity)
{
    if (intensity < 0.25f)
        return "sad";
    else if (intensity < 0.75f)
        return "happy";
    else
        return "angry";
}

void GhostAnimation::updateAudioLevel(float level)
{
    const float attackRate = 0.9f;
    const float releaseRate = 0.85f;

    if (level > audioLevelSmoothed)
        audioLevelSmoothed = audioLevelSmoothed * (1.0f - attackRate) + level * attackRate;
    else
        audioLevelSmoothed = audioLevelSmoothed * releaseRate;
}

void GhostAnimation::update(float intensity, float audioLevel)
{
    juce::String newEmotion = getEmotionFromIntensity(intensity);

    if (newEmotion != currentEmotion)
    {
        previousEmotion = currentEmotion;
        currentEmotion = newEmotion;
        inTransition = true;
        idleReverse = false;

        if (previousEmotion == "sad" && currentEmotion == "happy")
            currentFrame = 34;
        else if (previousEmotion == "happy" && currentEmotion == "angry")
            currentFrame = 81;
        else if (previousEmotion == "angry" && currentEmotion == "happy")
            currentFrame = 81;
        else if (previousEmotion == "happy" && currentEmotion == "sad")
            currentFrame = 34;
        else
            inTransition = false;
    }

    wasSinging = isSinging;
    if (isSinging)
        isSinging = audioLevel > SINGING_RELEASE_THRESHOLD;
    else
        isSinging = audioLevel > SINGING_THRESHOLD;

    currentIntensity = intensity;
}


void GhostAnimation::updateFramePlayback()
{
    if (!framesLoaded || ghostFrames.empty())
        return;

    // Frame ranges (0-indexed)
    // sad idle: 0-4, sad sing: 6-14, sad idle variation 2: 15-33 (PING PONG)
    // sad to happy transition: 34-38
    // happy idle: 39-74 (PING PONG), happy sing: 75-80
    // happy to angry transition: 81-84
    // angry idle: 85-101 (PING PONG), angry sing: 102-110

    if (inTransition)
    {
        transitionFrameDelay++;
        if (transitionFrameDelay >= 3)
        {
            transitionFrameDelay = 0;

            if (previousEmotion == "sad" && currentEmotion == "happy")
            {
                currentFrame++;
                if (currentFrame > 38)
                {
                    inTransition = false;
                    currentFrame = 39;
                }
            }
            else if (previousEmotion == "happy" && currentEmotion == "angry")
            {
                currentFrame++;
                if (currentFrame > 84)
                {
                    inTransition = false;
                    currentFrame = 85;
                }
            }
            else if (previousEmotion == "angry" && currentEmotion == "happy")
            {
                currentFrame--;
                if (currentFrame < 81)
                {
                    inTransition = false;
                    currentFrame = 39;
                }
            }
            else if (previousEmotion == "happy" && currentEmotion == "sad")
            {
                currentFrame--;
                if (currentFrame < 34)
                {
                    inTransition = false;
                    currentFrame = 0;
                }
            }
        }
        return;
    }

    // Normal playback based on emotion and singing state
    if (currentEmotion == "sad")
    {
        if (isSinging)
        {
            if (currentFrame < 6 || currentFrame > 14)
                currentFrame = 6;
            else
                currentFrame++;
            if (currentFrame > 14)
                currentFrame = 6;
        }
        else
        {
            if (currentFrame < 15 || currentFrame > 33)
            {
                currentFrame = 15;
                idleReverse = false;
            }
            else
            {
                if (!idleReverse)
                {
                    currentFrame++;
                    if (currentFrame >= 33)
                        idleReverse = true;
                }
                else
                {
                    currentFrame--;
                    if (currentFrame <= 15)
                        idleReverse = false;
                }
            }
        }
    }
    else if (currentEmotion == "happy")
    {
        if (isSinging)
        {
            if (currentFrame < 75 || currentFrame > 80)
                currentFrame = 75;
            else if (currentFrame == 75)
                currentFrame = 76;
            else
            {
                currentFrame++;
                if (currentFrame > 80)
                    currentFrame = 76;
            }
        }
        else
        {
            if (currentFrame < 39 || currentFrame > 74)
            {
                currentFrame = 39;
                idleReverse = false;
            }
            else
            {
                if (!idleReverse)
                {
                    currentFrame++;
                    if (currentFrame >= 74)
                        idleReverse = true;
                }
                else
                {
                    currentFrame--;
                    if (currentFrame <= 39)
                        idleReverse = false;
                }
            }
        }
    }
    else if (currentEmotion == "angry")
    {
        if (isSinging)
        {
            if (currentFrame < 102 || currentFrame > 110)
                currentFrame = 102;
            else
                currentFrame++;
            if (currentFrame > 110)
                currentFrame = 102;
        }
        else
        {
            if (currentFrame < 85 || currentFrame > 101)
            {
                currentFrame = 85;
                idleReverse = false;
            }
            else
            {
                if (!idleReverse)
                {
                    currentFrame++;
                    if (currentFrame >= 101)
                        idleReverse = true;
                }
                else
                {
                    currentFrame--;
                    if (currentFrame <= 85)
                        idleReverse = false;
                }
            }
        }
    }

    // Clamp frame
    currentFrame = juce::jlimit(0, static_cast<int>(ghostFrames.size()) - 1, currentFrame);
}
