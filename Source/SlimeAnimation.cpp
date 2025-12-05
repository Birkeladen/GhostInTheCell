#include "SlimeAnimation.h"
#include "BinaryData.h"

SlimeAnimation::SlimeAnimation()
{
}

void SlimeAnimation::loadFrames()
{
    slimeFrames.clear();
    
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe001_jpg, BinaryData::ezgifframe001_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe002_jpg, BinaryData::ezgifframe002_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe003_jpg, BinaryData::ezgifframe003_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe004_jpg, BinaryData::ezgifframe004_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe005_jpg, BinaryData::ezgifframe005_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe006_jpg, BinaryData::ezgifframe006_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe007_jpg, BinaryData::ezgifframe007_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe008_jpg, BinaryData::ezgifframe008_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe009_jpg, BinaryData::ezgifframe009_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe010_jpg, BinaryData::ezgifframe010_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe011_jpg, BinaryData::ezgifframe011_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe012_jpg, BinaryData::ezgifframe012_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe013_jpg, BinaryData::ezgifframe013_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe014_jpg, BinaryData::ezgifframe014_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe015_jpg, BinaryData::ezgifframe015_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe016_jpg, BinaryData::ezgifframe016_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe017_jpg, BinaryData::ezgifframe017_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe018_jpg, BinaryData::ezgifframe018_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe019_jpg, BinaryData::ezgifframe019_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe020_jpg, BinaryData::ezgifframe020_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe021_jpg, BinaryData::ezgifframe021_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe022_jpg, BinaryData::ezgifframe022_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe023_jpg, BinaryData::ezgifframe023_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe024_jpg, BinaryData::ezgifframe024_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe025_jpg, BinaryData::ezgifframe025_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe026_jpg, BinaryData::ezgifframe026_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe027_jpg, BinaryData::ezgifframe027_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe028_jpg, BinaryData::ezgifframe028_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe029_jpg, BinaryData::ezgifframe029_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe030_jpg, BinaryData::ezgifframe030_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe031_jpg, BinaryData::ezgifframe031_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe032_jpg, BinaryData::ezgifframe032_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe033_jpg, BinaryData::ezgifframe033_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe034_jpg, BinaryData::ezgifframe034_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe035_jpg, BinaryData::ezgifframe035_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe036_jpg, BinaryData::ezgifframe036_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe037_jpg, BinaryData::ezgifframe037_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe038_jpg, BinaryData::ezgifframe038_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe039_jpg, BinaryData::ezgifframe039_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe040_jpg, BinaryData::ezgifframe040_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe041_jpg, BinaryData::ezgifframe041_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe042_jpg, BinaryData::ezgifframe042_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe043_jpg, BinaryData::ezgifframe043_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe044_jpg, BinaryData::ezgifframe044_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe045_jpg, BinaryData::ezgifframe045_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe046_jpg, BinaryData::ezgifframe046_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe047_jpg, BinaryData::ezgifframe047_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe048_jpg, BinaryData::ezgifframe048_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe049_jpg, BinaryData::ezgifframe049_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe050_jpg, BinaryData::ezgifframe050_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe051_jpg, BinaryData::ezgifframe051_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe052_jpg, BinaryData::ezgifframe052_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe053_jpg, BinaryData::ezgifframe053_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe054_jpg, BinaryData::ezgifframe054_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe055_jpg, BinaryData::ezgifframe055_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe056_jpg, BinaryData::ezgifframe056_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe057_jpg, BinaryData::ezgifframe057_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe058_jpg, BinaryData::ezgifframe058_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe059_jpg, BinaryData::ezgifframe059_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe060_jpg, BinaryData::ezgifframe060_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe061_jpg, BinaryData::ezgifframe061_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe062_jpg, BinaryData::ezgifframe062_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe063_jpg, BinaryData::ezgifframe063_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe064_jpg, BinaryData::ezgifframe064_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe065_jpg, BinaryData::ezgifframe065_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe066_jpg, BinaryData::ezgifframe066_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe067_jpg, BinaryData::ezgifframe067_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe068_jpg, BinaryData::ezgifframe068_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe069_jpg, BinaryData::ezgifframe069_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe070_jpg, BinaryData::ezgifframe070_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe071_jpg, BinaryData::ezgifframe071_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe072_jpg, BinaryData::ezgifframe072_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe073_jpg, BinaryData::ezgifframe073_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe074_jpg, BinaryData::ezgifframe074_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe075_jpg, BinaryData::ezgifframe075_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe076_jpg, BinaryData::ezgifframe076_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe077_jpg, BinaryData::ezgifframe077_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe078_jpg, BinaryData::ezgifframe078_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe079_jpg, BinaryData::ezgifframe079_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe080_jpg, BinaryData::ezgifframe080_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe081_jpg, BinaryData::ezgifframe081_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe082_jpg, BinaryData::ezgifframe082_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe083_jpg, BinaryData::ezgifframe083_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe084_jpg, BinaryData::ezgifframe084_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe085_jpg, BinaryData::ezgifframe085_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe086_jpg, BinaryData::ezgifframe086_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe087_jpg, BinaryData::ezgifframe087_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe088_jpg, BinaryData::ezgifframe088_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe089_jpg, BinaryData::ezgifframe089_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe090_jpg, BinaryData::ezgifframe090_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe091_jpg, BinaryData::ezgifframe091_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe092_jpg, BinaryData::ezgifframe092_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe093_jpg, BinaryData::ezgifframe093_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe094_jpg, BinaryData::ezgifframe094_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe095_jpg, BinaryData::ezgifframe095_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe096_jpg, BinaryData::ezgifframe096_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe097_jpg, BinaryData::ezgifframe097_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe098_jpg, BinaryData::ezgifframe098_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe099_jpg, BinaryData::ezgifframe099_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe100_jpg, BinaryData::ezgifframe100_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe101_jpg, BinaryData::ezgifframe101_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe102_jpg, BinaryData::ezgifframe102_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe103_jpg, BinaryData::ezgifframe103_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe104_jpg, BinaryData::ezgifframe104_jpgSize));
    slimeFrames.push_back(juce::ImageCache::getFromMemory(BinaryData::ezgifframe105_jpg, BinaryData::ezgifframe105_jpgSize));

    framesLoaded = !slimeFrames.empty();
}

void SlimeAnimation::update(bool isSinging)
{
    if (!framesLoaded)
        return;
        
    // Frames 0-52 = idle, Frames 53-104 = sound playing
    if (isSinging)
    {
        if (currentFrameLeft < 53 || currentFrameLeft >= 104)
            currentFrameLeft = 53;
        else
            currentFrameLeft++;
        if (currentFrameLeft > 104)
            currentFrameLeft = 53;
            
        if (currentFrameRight < 53 || currentFrameRight >= 104)
            currentFrameRight = 58;
        else
            currentFrameRight++;
        if (currentFrameRight > 104)
            currentFrameRight = 53;
    }
    else
    {
        if (currentFrameLeft > 52)
            currentFrameLeft = 0;
        else
            currentFrameLeft = (currentFrameLeft + 1) % 53;
            
        if (currentFrameRight > 52)
            currentFrameRight = 10;
        else
            currentFrameRight = (currentFrameRight + 1) % 53;
    }
}

juce::Image SlimeAnimation::getLeftFrame() const
{
    if (framesLoaded && currentFrameLeft < static_cast<int>(slimeFrames.size()))
        return slimeFrames[currentFrameLeft];
    return juce::Image();
}

juce::Image SlimeAnimation::getRightFrame() const
{
    if (framesLoaded && currentFrameRight < static_cast<int>(slimeFrames.size()))
        return slimeFrames[currentFrameRight];
    return juce::Image();
}
