#include "PluginProcessor.h"
#include "PluginEditor.h"

MoogVSTAudioProcessorEditor::MoogVSTAudioProcessorEditor(MoogVSTAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p),
      keyboardComponent(keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      forwardFFT(fftOrder),
      window(fftSize, juce::dsp::WindowingFunction<float>::hann)
{
    // Initialize FFT data
    std::fill(std::begin(fftData), std::end(fftData), 0.0f);
    std::fill(std::begin(scopeData), std::end(scopeData), 0.0f);
    // Load background and layer images
    auto uiDir = juce::File::getCurrentWorkingDirectory().getChildFile("UI elements");
    if (!uiDir.exists())
    {
        uiDir = juce::File::getCurrentWorkingDirectory().getParentDirectory().getChildFile("UI elements");
    }
    
    if (uiDir.exists())
    {
        auto bgFile = uiDir.getChildFile("background.png");
        auto barsFile = uiDir.getChildFile("Bars.png");
        auto spectrumFile = uiDir.getChildFile("Spectrum.png");
        
        if (bgFile.existsAsFile())
        {
            backgroundImage = juce::ImageFileFormat::loadFrom(bgFile);
            DBG("Loaded background: " << backgroundImage.getWidth() << "x" << backgroundImage.getHeight());
        }
        
        if (barsFile.existsAsFile())
        {
            barsImage = juce::ImageFileFormat::loadFrom(barsFile);
            DBG("Loaded bars: " << barsImage.getWidth() << "x" << barsImage.getHeight());
        }
        
        if (spectrumFile.existsAsFile())
        {
            spectrumImage = juce::ImageFileFormat::loadFrom(spectrumFile);
            DBG("Loaded spectrum: " << spectrumImage.getWidth() << "x" << spectrumImage.getHeight());
        }
    }
    
    // Set window size based on background image (scaled down to fit screen)
    if (backgroundImage.isValid())
    {
        // Scale down the 4096x2464 image to a reasonable size
        float scale = 0.3f; // 30% of original = ~1229x739
        int width = static_cast<int>(backgroundImage.getWidth() * scale);
        int height = static_cast<int>(backgroundImage.getHeight() * scale);
        
        // Add extra space for keyboard at the bottom
        int keyboardHeight = 100;
        setSize(width, height + keyboardHeight);
    }
    else
    {
        setSize(600, 700); // Fallback size
    }
    
    setLookAndFeel(&moogLookAndFeel);
    
    // Setup MIDI keyboard
    addAndMakeVisible(keyboardComponent);
    keyboardState.addListener(&audioProcessor.getMidiMessageCollector());
    
    // Setup THE ONE KNOB - Intensity (smooth drag, snap on release)
    ghostIntensitySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    ghostIntensitySlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    ghostIntensitySlider.setLookAndFeel(&moogLookAndFeel);
    ghostIntensitySlider.setRange(0.0, 1.0, 0.0); // Smooth continuous range
    ghostIntensitySlider.setValue(0.0);
    addAndMakeVisible(ghostIntensitySlider);
    
    ghostIntensityLabel.setText("INTENSITY", juce::dontSendNotification);
    ghostIntensityLabel.setJustificationType(juce::Justification::centred);
    ghostIntensityLabel.setColour(juce::Label::textColourId, juce::Colour(0xff8744F2));
    ghostIntensityLabel.setFont(juce::Font(18.0f, juce::Font::bold));
    addAndMakeVisible(ghostIntensityLabel);
    
    // Add mouse listener to snap on release with smooth animation
    ghostIntensitySlider.onDragEnd = [this]()
    {
        // Snap to nearest position: 0.0, 0.5, or 1.0
        float currentValue = ghostIntensitySlider.getValue();
        
        if (currentValue < 0.25f)
            snapTargetValue = 0.0f;
        else if (currentValue < 0.75f)
            snapTargetValue = 0.5f;
        else
            snapTargetValue = 1.0f;
        
        // Start smooth snap animation
        snapStartValue = currentValue;
        snapProgress = 0.0f;
        isSnapping = true;
    };
    
    // Load ghost image sequence
    auto videoDir = juce::File::getCurrentWorkingDirectory().getChildFile("videoconvert");
    if (!videoDir.exists())
    {
        videoDir = juce::File::getCurrentWorkingDirectory().getParentDirectory().getChildFile("videoconvert");
    }
    
    if (videoDir.exists())
    {
        // Load all frames (111 frames now with angry singing)
        for (int i = 1; i <= 111; ++i)
        {
            juce::String filename = juce::String::formatted("ghost_nometa_out%04d.png", i);
            auto imageFile = videoDir.getChildFile(filename);
            
            if (imageFile.existsAsFile())
            {
                auto image = juce::ImageFileFormat::loadFrom(imageFile);
                if (image.isValid())
                {
                    ghostFrames.push_back(image);
                }
            }
        }
        
        if (!ghostFrames.empty())
        {
            framesLoaded = true;
            DBG("Loaded " << ghostFrames.size() << " ghost frames");
        }
    }
    
    // Create attachment
    ghostIntensityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "GHOST_INTENSITY", ghostIntensitySlider);
    
    // Add listener for intensity changes
    ghostIntensitySlider.onValueChange = [this]()
    {
        // Emotion change will be handled in timerCallback
    };
    
    // Start animation timer at 30 FPS for smoother playback
    startTimer(33); // 33ms = ~30 FPS
}

MoogVSTAudioProcessorEditor::~MoogVSTAudioProcessorEditor()
{
    stopTimer();
    ghostFrames.clear();
    setLookAndFeel(nullptr);
}

juce::String MoogVSTAudioProcessorEditor::getEmotionFromIntensity(float intensity)
{
    // 3 discrete modes
    if (intensity < 0.25f)
        return "sad";
    else if (intensity < 0.75f)
        return "happy";
    else
        return "angry";
}

void MoogVSTAudioProcessorEditor::updateGhostAnimation(float intensity, float audioLevel)
{
    juce::String newEmotion = getEmotionFromIntensity(intensity);
    
    // Check if emotion changed
    if (newEmotion != currentEmotion)
    {
        previousEmotion = currentEmotion;
        currentEmotion = newEmotion;
        inTransition = true;
        idleReverse = false;
        
        // Start transition
        if (previousEmotion == "sad" && currentEmotion == "happy")
            currentFrame = 34; // Start sad to happy transition (frames 35-39, 0-indexed: 34-38)
        else if (previousEmotion == "happy" && currentEmotion == "angry")
            currentFrame = 81; // Start happy to angry transition (frames 82-85, 0-indexed: 81-84)
        else if (previousEmotion == "angry" && currentEmotion == "happy")
            currentFrame = 81; // Reverse transition
        else if (previousEmotion == "happy" && currentEmotion == "sad")
            currentFrame = 34; // Reverse transition
        else
            inTransition = false;
    }
    
    // Determine singing state based on volume with hysteresis
    wasSinging = isSinging;
    if (isSinging)
    {
        // Currently singing - use lower threshold to stop (prevents flickering)
        isSinging = audioLevel > SINGING_RELEASE_THRESHOLD;
    }
    else
    {
        // Not singing - use higher threshold to start
        isSinging = audioLevel > SINGING_THRESHOLD;
    }
    
    currentIntensity = intensity;
}

float MoogVSTAudioProcessorEditor::getAudioLevel()
{
    // Get current audio level from the processor
    // This is a simple approximation based on active notes
    float level = 0.0f;
    int activeNotes = 0;
    
    for (int i = 0; i < 128; ++i)
    {
        if (keyboardState.isNoteOn(1, i))
        {
            activeNotes++;
        }
    }
    
    if (activeNotes > 0)
        level = 1.0f; // Full level when any note is playing
    
    // Fast attack, slower release to prevent flickering
    const float attackRate = 0.9f;  // Very fast attack
    const float releaseRate = 0.85f; // Slower release
    
    if (level > audioLevelSmoothed)
        audioLevelSmoothed = audioLevelSmoothed * (1.0f - attackRate) + level * attackRate;
    else
        audioLevelSmoothed = audioLevelSmoothed * releaseRate;
    
    return audioLevelSmoothed;
}

void MoogVSTAudioProcessorEditor::timerCallback()
{
    animationFrame++;
    
    // Terminal text typing animation (slow typing effect)
    terminalFrameCounter++;
    if (terminalFrameCounter >= 6) // Type one character every 6 frames (~200ms)
    {
        terminalFrameCounter = 0;
        
        if (!showingOutput)
        {
            // Typing the command
            if (terminalCharIndex < ghostCommands[currentPromptIndex].command.length())
            {
                terminalCharIndex++;
                currentTerminalText = ghostCommands[currentPromptIndex].command.substring(0, terminalCharIndex);
            }
            else
            {
                // Command finished typing, show output
                showingOutput = true;
                outputWaitCounter = 0;
                currentOutputText = ghostCommands[currentPromptIndex].output;
            }
        }
        else
        {
            // Showing output, wait before next command
            outputWaitCounter++;
            if (outputWaitCounter > 25) // Wait ~1.5 seconds
            {
                currentPromptIndex = (currentPromptIndex + 1) % ghostCommands.size();
                terminalCharIndex = 0;
                currentTerminalText = "";
                currentOutputText = "";
                showingOutput = false;
            }
        }
    }
    
    // Handle smooth knob snapping animation
    if (isSnapping)
    {
        snapProgress += 0.15f; // Speed of snap animation
        
        if (snapProgress >= 1.0f)
        {
            // Finished snapping
            ghostIntensitySlider.setValue(snapTargetValue, juce::sendNotificationAsync);
            isSnapping = false;
        }
        else
        {
            // Smooth easing (ease-out cubic)
            float eased = 1.0f - std::pow(1.0f - snapProgress, 3.0f);
            float newValue = snapStartValue + (snapTargetValue - snapStartValue) * eased;
            ghostIntensitySlider.setValue(newValue, juce::sendNotificationAsync);
        }
    }
    
    // Get smoothed audio level
    float audioLevel = getAudioLevel();
    
    // Update frame based on emotion and audio level
    if (framesLoaded)
    {
        updateGhostAnimation(ghostIntensitySlider.getValue(), audioLevel);
        updateFramePlayback();
    }
    
    // Smooth singing darkness transition
    float targetDarkness = isSinging ? 1.0f : 0.0f;
    float darknessSpeed = isSinging ? 0.15f : 0.05f; // Fast in, slow out
    singingDarkness += (targetDarkness - singingDarkness) * darknessSpeed;
    
    // Feed audio samples to FFT
    auto& vizBuffer = audioProcessor.getVisualizationBuffer();
    if (vizBuffer.getNumSamples() > 0 && vizBuffer.getNumChannels() > 0)
    {
        auto* channelData = vizBuffer.getReadPointer(0);
        for (int i = 0; i < vizBuffer.getNumSamples(); ++i)
        {
            pushNextSampleIntoFifo(channelData[i]);
        }
    }
    
    repaint();
}

void MoogVSTAudioProcessorEditor::updateFramePlayback()
{
    if (!framesLoaded || ghostFrames.empty())
        return;
    
    // Frame ranges (0-indexed, so subtract 1 from your numbers)
    // sad idle: 0-4 (frames 1-5)
    // sad sing: 6-14 (frames 7-15)
    // sad idle variation 2: 15-33 (frames 16-34) - PING PONG
    // sad to happy transition: 34-38 (frames 35-39)
    // happy idle: 39-74 (frames 40-75) - PING PONG
    // happy sing: 75-80 (frames 76-81) - frame 76 ONCE, then loop 77-81
    // happy to angry transition: 81-84 (frames 82-85)
    // angry idle: 85-101 (frames 86-102) - PING PONG
    // angry sing: 102-110 (frames 103-111)
    
    // Handle transitions first (slower playback for smoothness)
    if (inTransition)
    {
        transitionFrameDelay++;
        
        // Only advance frame every 3 timer ticks (slower, smoother)
        if (transitionFrameDelay >= 3)
        {
            transitionFrameDelay = 0;
            
            if (previousEmotion == "sad" && currentEmotion == "happy")
            {
                // Sad to happy transition (frames 35-39)
                currentFrame++;
                if (currentFrame > 38)
                {
                    inTransition = false;
                    currentFrame = 39; // Start happy idle
                }
            }
            else if (previousEmotion == "happy" && currentEmotion == "angry")
            {
                // Happy to angry transition (frames 82-85)
                currentFrame++;
                if (currentFrame > 84)
                {
                    inTransition = false;
                    currentFrame = 85; // Start angry
                }
            }
            else
            {
                inTransition = false;
            }
        }
        return;
    }
    else
    {
        transitionFrameDelay = 0; // Reset when not in transition
    }
    
    // Handle each emotion state
    if (currentEmotion == "sad")
    {
        if (isSinging)
        {
            // Sad singing (frames 7-15, 0-indexed: 6-14)
            currentFrame++;
            if (currentFrame < 6 || currentFrame > 14)
                currentFrame = 6;
        }
        else
        {
            // Sad idle variation 2 (frames 16-34, 0-indexed: 15-33) - PING PONG
            if (idleReverse)
            {
                currentFrame--;
                if (currentFrame < 15)
                {
                    currentFrame = 15;
                    idleReverse = false;
                }
            }
            else
            {
                currentFrame++;
                if (currentFrame > 33)
                {
                    currentFrame = 33;
                    idleReverse = true;
                }
            }
            
            // Initialize if out of range
            if (currentFrame < 15 || currentFrame > 33)
                currentFrame = 15;
        }
    }
    else if (currentEmotion == "happy")
    {
        if (isSinging)
        {
            // Happy singing: frame 76 ONCE on entry, then loop 77-81
            if (!wasSinging)
            {
                // Just started singing - show frame 76
                currentFrame = 75; // 0-indexed frame 76
            }
            else
            {
                // Advance frame
                currentFrame++;
                
                // If we just finished showing frame 76 (now at 76), jump to 77
                if (currentFrame == 76)
                {
                    currentFrame = 76; // Stay at 77 (0-indexed)
                }
                // After frame 81, loop back to 77 (NOT 76)
                else if (currentFrame > 80)
                {
                    currentFrame = 76; // 0-indexed frame 77
                }
            }
        }
        else
        {
            // Happy idle (frames 40-75) - PING PONG
            if (idleReverse)
            {
                currentFrame--;
                if (currentFrame < 39)
                {
                    currentFrame = 39;
                    idleReverse = false;
                }
            }
            else
            {
                currentFrame++;
                if (currentFrame > 74)
                {
                    currentFrame = 74;
                    idleReverse = true;
                }
            }
            
            // Initialize if out of range
            if (currentFrame < 39 || currentFrame > 74)
                currentFrame = 39;
        }
    }
    else // angry
    {
        if (isSinging)
        {
            // Angry singing (frames 103-111)
            if (!wasSinging)
            {
                // Just started singing
                currentFrame = 102;
            }
            
            currentFrame++;
            if (currentFrame > 110)
                currentFrame = 102; // Loop singing
            
            // Initialize if out of range
            if (currentFrame < 102 || currentFrame > 110)
                currentFrame = 102;
        }
        else
        {
            // Angry idle (frames 86-102) - PING PONG
            if (idleReverse)
            {
                currentFrame--;
                if (currentFrame < 85)
                {
                    currentFrame = 85;
                    idleReverse = false;
                }
            }
            else
            {
                currentFrame++;
                if (currentFrame > 101)
                {
                    currentFrame = 101;
                    idleReverse = true;
                }
            }
            
            // Initialize if out of range
            if (currentFrame < 85 || currentFrame > 101)
                currentFrame = 85;
        }
    }
    
    // Clamp to valid range
    currentFrame = juce::jlimit(0, static_cast<int>(ghostFrames.size()) - 1, currentFrame);
}

void MoogVSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    
    // Fill with black first to prevent transparency issues
    g.fillAll(juce::Colours::black);
    
    // Calculate background area (exclude keyboard space at bottom)
    auto bgBounds = bounds;
    bgBounds.removeFromBottom(100); // Remove keyboard height
    
    // Layer 1: Ghost animation (very back, behind everything)
    // Gap in original 4096x2464 background: X=1405, W=1336, H=943
    // Ghost images: 1980x1080
    // Scale ghost to fit nicely in the cage without overwhelming
    
    float windowScale = 0.3f; // Window is 30% of original background
    float ghostScale = 0.85f; // Scale ghost to fit cage with some breathing room
    
    // Ghost dimensions in original background space
    float ghostOriginalWidth = 1980.0f * ghostScale;   // 1188px
    float ghostOriginalHeight = 1080.0f * ghostScale;  // 648px
    
    // Gap position in original background space
    float gapOriginalX = 1405.0f;
    float gapOriginalWidth = 1336.0f;
    float gapOriginalHeight = 943.0f;
    
    // Center ghost in gap (in original space)
    float ghostOriginalX = gapOriginalX + (gapOriginalWidth - ghostOriginalWidth) * 0.5f;
    float ghostOriginalY = (2464.0f - gapOriginalHeight) * 0.5f + (gapOriginalHeight - ghostOriginalHeight) * 0.5f;
    
    // Scale to window coordinates
    float ghostX = ghostOriginalX * windowScale;
    float ghostY = ghostOriginalY * windowScale - 15.0f; // Move up 15px
    float ghostWidth = ghostOriginalWidth * windowScale;
    float ghostHeight = ghostOriginalHeight * windowScale;
    
    auto ghostBounds = juce::Rectangle<float>(ghostX, ghostY, ghostWidth, ghostHeight);
    
    if (framesLoaded && currentFrame < ghostFrames.size())
    {
        g.drawImage(ghostFrames[currentFrame], ghostBounds, 
                   juce::RectanglePlacement::stretchToFit);
    }
    
    // Layer 1.5: Darker vignette on edges of ghost area (on top of ghost, below bars)
    if (framesLoaded)
    {
        // Left edge vignette - darker
        juce::ColourGradient leftVig(
            juce::Colour(0xc0000000), ghostBounds.getX(), ghostBounds.getCentreY(),
            juce::Colour(0x00000000), ghostBounds.getX() + ghostBounds.getWidth() * 0.35f, ghostBounds.getCentreY(), false);
        g.setGradientFill(leftVig);
        g.fillRect(ghostBounds.getX(), ghostBounds.getY(), ghostBounds.getWidth() * 0.35f, ghostBounds.getHeight());
        
        // Right edge vignette - darker
        juce::ColourGradient rightVig(
            juce::Colour(0xc0000000), ghostBounds.getRight(), ghostBounds.getCentreY(),
            juce::Colour(0x00000000), ghostBounds.getRight() - ghostBounds.getWidth() * 0.35f, ghostBounds.getCentreY(), false);
        g.setGradientFill(rightVig);
        g.fillRect(ghostBounds.getRight() - ghostBounds.getWidth() * 0.35f, ghostBounds.getY(), ghostBounds.getWidth() * 0.35f, ghostBounds.getHeight());
        
        // Top edge vignette - darker
        juce::ColourGradient topVig(
            juce::Colour(0x90000000), ghostBounds.getCentreX(), ghostBounds.getY(),
            juce::Colour(0x00000000), ghostBounds.getCentreX(), ghostBounds.getY() + ghostBounds.getHeight() * 0.3f, false);
        g.setGradientFill(topVig);
        g.fillRect(ghostBounds.getX(), ghostBounds.getY(), ghostBounds.getWidth(), ghostBounds.getHeight() * 0.3f);
        
        // Bottom edge vignette - darker
        juce::ColourGradient bottomVig(
            juce::Colour(0x90000000), ghostBounds.getCentreX(), ghostBounds.getBottom(),
            juce::Colour(0x00000000), ghostBounds.getCentreX(), ghostBounds.getBottom() - ghostBounds.getHeight() * 0.3f, false);
        g.setGradientFill(bottomVig);
        g.fillRect(ghostBounds.getX(), ghostBounds.getBottom() - ghostBounds.getHeight() * 0.3f, ghostBounds.getWidth(), ghostBounds.getHeight() * 0.3f);
    }
    
    // Layer 1.6: Ghostly particles (on top of vignette, below bars)
    if (framesLoaded)
    {
        juce::Random random(animationFrame);
        
        int numParticles = 15 + static_cast<int>(currentIntensity * 20);
        for (int i = 0; i < numParticles; ++i)
        {
            float particleX = ghostBounds.getX() + random.nextFloat() * ghostBounds.getWidth();
            float particleY = ghostBounds.getY() + random.nextFloat() * ghostBounds.getHeight();
            float particleSize = random.nextFloat() * 2.5f + 0.5f;
            float particleAlpha = random.nextFloat() * 0.3f + 0.1f;
            
            juce::Colour particleColor = juce::Colour(200 + random.nextInt(56), 
                                                      220 + random.nextInt(36), 
                                                      255);
            g.setColour(particleColor.withAlpha(particleAlpha));
            g.fillEllipse(particleX, particleY, particleSize, particleSize);
        }
        
        // Smooth darkness overlay when singing (no pulsing)
        if (singingDarkness > 0.01f)
        {
            float darknessAlpha = singingDarkness * 0.25f; // Max 25% darkness
            g.setColour(juce::Colours::black.withAlpha(darknessAlpha));
            g.fillRect(ghostBounds);
        }
    }
    
    // Reset graphics state after gradients
    g.setColour(juce::Colours::white);
    g.setOpacity(1.0f);
    
    // Layer 2: Bars (on top of ghost and vignette)
    if (barsImage.isValid())
    {
        g.setOpacity(1.0f);
        g.drawImage(barsImage, bgBounds.toFloat(), 
                   juce::RectanglePlacement::stretchToFit);
    }
    
    // Layer 3: Background image (on top of bars)
    if (backgroundImage.isValid())
    {
        g.setOpacity(1.0f);
        g.drawImage(backgroundImage, bgBounds.toFloat(), 
                   juce::RectanglePlacement::stretchToFit);
    }
    else
    {
        // Fallback: Pure black background
        g.fillAll(juce::Colour(0xff000000));
    }
    
    // Layer 3.5: Toony spectrogram in the transparent area of Spectrum.png
    // Transparent area: 533 wide x 310 high
    // Position: 1783px from left, 1924px from top (in original 4096x2464 space)
    float specWidth = 533.0f * windowScale;
    float specHeight = 310.0f * windowScale;
    
    float specOriginalX = 1783.0f;
    float specOriginalY = 1924.0f;
    
    float specX = specOriginalX * windowScale;
    float specY = specOriginalY * windowScale;
    
    auto spectrumArea = juce::Rectangle<float>(specX, specY, specWidth, specHeight);
    
    // Draw retro CRT spectrogram with 1980s arcade vibe
    {
        // Dark greenish background for the screen with slight vignette
        g.setColour(juce::Colour(0xff0a1612));
        g.fillRect(spectrumArea);
        
        // Terminal text at the top (tiny monospace font)
        g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 8.0f, juce::Font::plain));
        g.setColour(juce::Colour(0xff00ff44).withAlpha(0.85f));
        
        // Draw terminal command with typing cursor
        juce::String displayText = currentTerminalText;
        if (!showingOutput && terminalCharIndex < ghostCommands[currentPromptIndex].command.length())
        {
            // Add blinking cursor while typing
            if ((animationFrame / 15) % 2 == 0)
                displayText += "_";
        }
        
        g.drawText(displayText, 
                   spectrumArea.getX() + 5, spectrumArea.getY() + 3,
                   spectrumArea.getWidth() - 10, 10,
                   juce::Justification::left, false);
        
        // Draw output text below command (if showing)
        if (showingOutput && !currentOutputText.isEmpty())
        {
            g.setColour(juce::Colour(0xff00ff88).withAlpha(0.7f));
            g.drawText(currentOutputText, 
                       spectrumArea.getX() + 5, spectrumArea.getY() + 13,
                       spectrumArea.getWidth() - 10, 10,
                       juce::Justification::left, false);
        }
        
        // Subtle screen curvature vignette (darker at edges)
        juce::ColourGradient vignette(
            juce::Colour(0x00000000), spectrumArea.getCentreX(), spectrumArea.getCentreY(),
            juce::Colour(0x50000000), spectrumArea.getX(), spectrumArea.getY(), true);
        g.setGradientFill(vignette);
        g.fillRect(spectrumArea);
        
        // Reset for waveform drawing
        g.setColour(juce::Colours::white);
        
        // Draw waveform-style visualization
        juce::Path waveformPath;
        
        int numPoints = 150;
        float pointSpacing = spectrumArea.getWidth() / (numPoints - 1);
        
        // Build the waveform path
        for (int i = 0; i < numPoints; ++i)
        {
            int binIndex = static_cast<int>(std::pow(i / (float)numPoints, 1.2f) * (fftSize / 4));
            binIndex = juce::jlimit(0, fftSize / 2 - 1, binIndex);
            
            float magnitude = scopeData[binIndex];
            float amplitude = magnitude * spectrumArea.getHeight() * 0.35f;
            float variation = std::sin(i * 0.5f) * 0.3f + 1.0f;
            amplitude *= variation;
            
            float x = spectrumArea.getX() + i * pointSpacing;
            float y = spectrumArea.getCentreY() + (std::sin(i * 0.15f) * amplitude);
            
            if (i == 0)
                waveformPath.startNewSubPath(x, y);
            else
                waveformPath.lineTo(x, y);
        }
        
        // Phosphor glow with bloom effect (vibrant green)
        g.setColour(juce::Colour(0x4000ff00));
        g.strokePath(waveformPath, juce::PathStrokeType(8.0f));
        
        g.setColour(juce::Colour(0x7000ff22));
        g.strokePath(waveformPath, juce::PathStrokeType(5.0f));
        
        g.setColour(juce::Colour(0xaa00ff44));
        g.strokePath(waveformPath, juce::PathStrokeType(3.0f));
        
        // Core waveform (bright vibrant green with high contrast)
        g.setColour(juce::Colour(0xff00ff88));
        g.strokePath(waveformPath, juce::PathStrokeType(1.5f));
        
        // Phosphor trailing effect (short persistence)
        float trailAlpha = 0.15f + std::sin(animationFrame * 0.1f) * 0.05f;
        g.setColour(juce::Colour(0xff00ff44).withAlpha(trailAlpha));
        g.strokePath(waveformPath, juce::PathStrokeType(2.0f));
        
        // Horizontal center line with glow
        g.setColour(juce::Colour(0xff00ff44).withAlpha(0.3f));
        g.drawLine(spectrumArea.getX(), spectrumArea.getCentreY(), 
                   spectrumArea.getRight(), spectrumArea.getCentreY(), 1.5f);
        
        // Bottom indicator lines (like in the reference image)
        float bottomY = spectrumArea.getBottom() - 15.0f;
        int numIndicators = 30;
        float indicatorSpacing = spectrumArea.getWidth() / numIndicators;
        
        for (int i = 0; i < numIndicators; ++i)
        {
            float x = spectrumArea.getX() + i * indicatorSpacing;
            
            int binIndex = static_cast<int>((i / (float)numIndicators) * (fftSize / 8));
            binIndex = juce::jlimit(0, fftSize / 2 - 1, binIndex);
            float activity = scopeData[binIndex];
            
            float lineHeight = 3.0f + activity * 5.0f;
            
            // Phosphor glow on indicators
            g.setColour(juce::Colour(0xff00ff44).withAlpha(0.4f + activity * 0.3f));
            g.drawLine(x, bottomY, x, bottomY + lineHeight, 1.5f);
        }
        
        // Horizontal scanlines (visible CRT effect)
        for (int y = 0; y < spectrumArea.getHeight(); y += 2)
        {
            float scanlineAlpha = 0.15f;
            g.setColour(juce::Colour(0xff000000).withAlpha(scanlineAlpha));
            g.drawLine(spectrumArea.getX(), spectrumArea.getY() + y,
                      spectrumArea.getRight(), spectrumArea.getY() + y, 1.0f);
        }
        
        // Interlacing flicker effect (gentle, rolling)
        float flickerOffset = std::fmod(animationFrame * 2.0f, spectrumArea.getHeight());
        for (int i = 0; i < 3; ++i)
        {
            float flickerY = spectrumArea.getY() + std::fmod(flickerOffset + i * spectrumArea.getHeight() / 3.0f, spectrumArea.getHeight());
            g.setColour(juce::Colour(0xff000000).withAlpha(0.08f));
            g.fillRect(spectrumArea.getX(), flickerY, spectrumArea.getWidth(), 2.0f);
        }
        
        // Rolling line effect (1980s arcade vibe)
        float rollingLine = spectrumArea.getY() + std::fmod(animationFrame * 3.0f, spectrumArea.getHeight());
        g.setColour(juce::Colour(0xff00ff44).withAlpha(0.05f));
        g.fillRect(spectrumArea.getX(), rollingLine, spectrumArea.getWidth(), 1.0f);
        
        // Soft glass reflection (top edge)
        juce::ColourGradient reflection(
            juce::Colour(0x30ffffff), spectrumArea.getCentreX(), spectrumArea.getY(),
            juce::Colour(0x00ffffff), spectrumArea.getCentreX(), spectrumArea.getY() + spectrumArea.getHeight() * 0.2f, false);
        g.setGradientFill(reflection);
        g.fillRect(spectrumArea.getX(), spectrumArea.getY(), spectrumArea.getWidth(), spectrumArea.getHeight() * 0.2f);
        
        // Screen curvature darkening (edges)
        g.setColour(juce::Colour(0x40000000));
        g.fillRect(spectrumArea.getX(), spectrumArea.getY(), 5.0f, spectrumArea.getHeight());
        g.fillRect(spectrumArea.getRight() - 5.0f, spectrumArea.getY(), 5.0f, spectrumArea.getHeight());
        g.fillRect(spectrumArea.getX(), spectrumArea.getY(), spectrumArea.getWidth(), 5.0f);
        g.fillRect(spectrumArea.getX(), spectrumArea.getBottom() - 5.0f, spectrumArea.getWidth(), 5.0f);
    }
    
    // Note: Keyboard and knob are painted here as child components
}

void MoogVSTAudioProcessorEditor::paintOverChildren(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    auto bgBounds = bounds;
    bgBounds.removeFromBottom(100); // Remove keyboard height
    
    // Layer 4: Spectrum (top layer, painted OVER all child components but not keyboard)
    if (spectrumImage.isValid())
    {
        g.drawImage(spectrumImage, bgBounds.toFloat(), 
                   juce::RectanglePlacement::stretchToFit);
    }
}

void MoogVSTAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    
    // Calculate the background image area (top portion)
    int bgHeight = 0;
    if (backgroundImage.isValid())
    {
        float scale = 0.3f;
        bgHeight = static_cast<int>(backgroundImage.getHeight() * scale);
    }
    
    // Reserve keyboard space at the very bottom (below the background)
    auto keyboardArea = bounds.removeFromBottom(100);
    keyboardComponent.setBounds(keyboardArea.reduced(10, 10));
    
    // Position the intensity knob in the bottom-right corner (visible and accessible)
    int knobSize = 120;
    int margin = 20;
    ghostIntensitySlider.setBounds(bounds.getWidth() - knobSize - margin, 
                                    bounds.getHeight() - knobSize - margin - 100, // Above keyboard
                                    knobSize, knobSize);
    
    // Position label below knob
    ghostIntensityLabel.setBounds(ghostIntensitySlider.getX() - 20,
                                   ghostIntensitySlider.getBottom() + 5,
                                   ghostIntensitySlider.getWidth() + 40,
                                   20);
}

void MoogVSTAudioProcessorEditor::pushNextSampleIntoFifo(float sample)
{
    // If the fifo contains enough data, process it
    if (nextFFTBlockReady >= fftSize)
    {
        // Process the FFT immediately
        drawNextFrameOfSpectrum();
        nextFFTBlockReady = 0;
    }
    
    // Add sample to buffer
    fftData[nextFFTBlockReady++] = sample;
}

void MoogVSTAudioProcessorEditor::drawNextFrameOfSpectrum()
{
    // Copy data for FFT processing
    float tempData[2 * fftSize];
    std::copy(fftData, fftData + fftSize, tempData);
    std::fill(tempData + fftSize, tempData + 2 * fftSize, 0.0f);
    
    // Apply windowing function
    window.multiplyWithWindowingTable(tempData, fftSize);
    
    // Perform FFT
    forwardFFT.performFrequencyOnlyForwardTransform(tempData);
    
    // Convert to scope data with heavy smoothing to prevent blinking
    for (int i = 0; i < fftSize / 2; ++i)
    {
        float magnitude = tempData[i];
        
        // Normalize and apply log scale for better visualization
        magnitude = std::log10(1.0f + magnitude * 20.0f) / 3.0f;
        magnitude = juce::jlimit(0.0f, 1.0f, magnitude);
        
        // Heavy smoothing to prevent flickering
        scopeData[i] = scopeData[i] * 0.85f + magnitude * 0.15f;
    }
}
