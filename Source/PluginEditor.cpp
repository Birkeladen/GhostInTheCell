#include "PluginProcessor.h"
#include "PluginEditor.h"

#include "BinaryData.h"

MoogVSTAudioProcessorEditor::MoogVSTAudioProcessorEditor(MoogVSTAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p),
      keyboardComponent(keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
      forwardFFT(fftOrder),
      window(fftSize, juce::dsp::WindowingFunction<float>::hann)
{
    // Initialize FFT data
    std::fill(std::begin(fftData), std::end(fftData), 0.0f);
    std::fill(std::begin(scopeData), std::end(scopeData), 0.0f);

    backgroundImage = juce::ImageCache::getFromMemory (BinaryData::background_png, BinaryData::background_pngSize);
    barsImage = juce::ImageCache::getFromMemory (BinaryData::Bars_png, BinaryData::Bars_pngSize);
    spectrumImage = juce::ImageCache::getFromMemory (BinaryData::Spectrum_png, BinaryData::Spectrum_pngSize);
    
    // Load custom Creepster font
    auto creepsterTypeface = juce::Typeface::createSystemTypefaceFor(BinaryData::creepster_ttf, BinaryData::creepster_ttfSize);
    creepsterFont = juce::Font(creepsterTypeface).withHeight(14.0f);

    // Scale down the 4096x2464 image to a reasonable size
    float scale = 0.3f; // 30% of original = ~1229x739
    int width = static_cast<int> (backgroundImage.getWidth() * scale);
    int height = static_cast<int> (backgroundImage.getHeight() * scale);

    // Add extra space for keyboard at the bottom
    int keyboardHeight = 100;
    setSize (width, height + keyboardHeight);

    // Setup MIDI keyboard with JUCE's built-in computer keyboard input
    addAndMakeVisible(keyboardComponent);
    keyboardState.addListener(&audioProcessor.getMidiMessageCollector());
    keyboardComponent.setKeyPressBaseOctave(5);  // C3 octave (one octave up from default)
    setWantsKeyboardFocus(true);
    keyboardComponent.grabKeyboardFocus();

    // Setup THE ONE KNOB - Intensity (smooth drag, snap on release)
    ghostIntensitySlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    ghostIntensitySlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    ghostIntensitySlider.setRange(0.0, 1.0, 0.0); // Smooth continuous range
    ghostIntensitySlider.setValue(0.0);
    addAndMakeVisible(ghostIntensitySlider);

    ghostIntensityLabel.setText("INTENSITY", juce::dontSendNotification);
    ghostIntensityLabel.setJustificationType(juce::Justification::centred);
    ghostIntensityLabel.setFont(creepsterFont.withHeight(14.0f));  // Use Creepster font
    ghostIntensityLabel.setLookAndFeel(&carvedLabelLookAndFeel);

    knobShadowEffect = std::make_unique<juce::DropShadowEffect>();
    {
        // Configure knob shadow: black, small radius, slight offset for drop shadow
        juce::DropShadow ds (juce::Colours::black.withAlpha (0.75f), 20, juce::Point<int> (5, 5));
        knobShadowEffect->setShadowProperties (ds);
    }

    glowEffect = std::make_unique<juce::GlowEffect>();
    glowEffect->setGlowProperties (5.0f,               // The blur radius
                                    juce::Colour (0x996EFAEE), // The glow colour
                                    { 0, 0 });



    // Apply effects to components
    ghostIntensitySlider.setComponentEffect (knobShadowEffect.get());

    ghostIntensitySlider.setBufferedToImage(true);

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

    // Load animation frames using helper classes
    ghostAnimation.loadFrames();
    slimeAnimation.loadFrames();
    framesLoaded = ghostAnimation.isLoaded();
    slimeFramesLoaded = slimeAnimation.isLoaded();


    // Create attachment
    ghostIntensityAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "GHOST_INTENSITY", ghostIntensitySlider);

    // Add listener for intensity changes
    ghostIntensitySlider.onValueChange = [this]()
    {
        // Emotion change will be handled in timerCallback
    };
    
    // ===== REVERB CONTROLS =====
    auto setupReverbKnob = [this](juce::Slider& slider, juce::Label& label, const juce::String& labelText) {
        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 50, 15);
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xff6EFAEE));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible(slider);
        
        label.setText(labelText, juce::dontSendNotification);
        label.setJustificationType(juce::Justification::centred);
        label.setColour(juce::Label::textColourId, juce::Colour(0xff6EFAEE));
        label.setFont(creepsterFont.withHeight(12.0f));  // Use Creepster font - bigger for readability
        addAndMakeVisible(label);
    };
    
    setupReverbKnob(reverbMixSlider, reverbMixLabel, "MIX");
    setupReverbKnob(reverbSizeSlider, reverbSizeLabel, "SIZE");
    setupReverbKnob(reverbDecaySlider, reverbDecayLabel, "DECAY");
    setupReverbKnob(reverbPredelaySlider, reverbPredelayLabel, "PRE-DLY");
    setupReverbKnob(reverbDampingSlider, reverbDampingLabel, "DAMP");
    setupReverbKnob(reverbWidthSlider, reverbWidthLabel, "WIDTH");
    
    // Section label - carved stone effect
    reverbSectionLabel.setText("REVERB", juce::dontSendNotification);
    reverbSectionLabel.setJustificationType(juce::Justification::centred);
    reverbSectionLabel.setFont(creepsterFont.withHeight(14.0f));
    reverbSectionLabel.setLookAndFeel(&carvedLabelLookAndFeel);
    addAndMakeVisible(reverbSectionLabel);
    
    // Create reverb attachments
    reverbMixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_MIX", reverbMixSlider);
    reverbSizeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_SIZE", reverbSizeSlider);
    reverbDecayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_DECAY", reverbDecaySlider);
    reverbPredelayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_PREDELAY", reverbPredelaySlider);
    reverbDampingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_DAMPING", reverbDampingSlider);
    reverbWidthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_WIDTH", reverbWidthSlider);
    
    // ===== FILTER CONTROLS =====
    setupReverbKnob(filterCutoffSlider, filterCutoffLabel, "CUTOFF");
    setupReverbKnob(filterResonanceSlider, filterResonanceLabel, "RES");
    
    filterSectionLabel.setText("FILTER", juce::dontSendNotification);
    filterSectionLabel.setJustificationType(juce::Justification::centred);
    filterSectionLabel.setFont(creepsterFont.withHeight(14.0f));
    filterSectionLabel.setLookAndFeel(&carvedLabelLookAndFeel);
    addAndMakeVisible(filterSectionLabel);
    
    filterCutoffAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "FILTER_CUTOFF", filterCutoffSlider);
    filterResonanceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "FILTER_RESONANCE", filterResonanceSlider);
    
    // ===== ADSR CONTROLS =====
    setupReverbKnob(attackSlider, attackLabel, "ATK");
    setupReverbKnob(decaySlider, decayLabel, "DEC");
    setupReverbKnob(sustainSlider, sustainLabel, "SUS");
    setupReverbKnob(releaseSlider, releaseLabel, "REL");
    
    adsrSectionLabel.setText("ENVELOPE", juce::dontSendNotification);
    adsrSectionLabel.setJustificationType(juce::Justification::centred);
    adsrSectionLabel.setFont(creepsterFont.withHeight(14.0f));
    adsrSectionLabel.setLookAndFeel(&carvedLabelLookAndFeel);
    addAndMakeVisible(adsrSectionLabel);
    
    attackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "ATTACK", attackSlider);
    decayAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "DECAY", decaySlider);
    sustainAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "SUSTAIN", sustainSlider);
    releaseAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "RELEASE", releaseSlider);
    
    // ===== LFO CONTROLS =====
    setupReverbKnob(lfoRateSlider, lfoRateLabel, "RATE");
    setupReverbKnob(lfoDepthSlider, lfoDepthLabel, "DEPTH");
    
    lfoSectionLabel.setText("LFO", juce::dontSendNotification);
    lfoSectionLabel.setJustificationType(juce::Justification::centred);
    lfoSectionLabel.setFont(creepsterFont.withHeight(14.0f));
    lfoSectionLabel.setLookAndFeel(&carvedLabelLookAndFeel);
    addAndMakeVisible(lfoSectionLabel);
    
    lfoRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "LFO_RATE", lfoRateSlider);
    lfoDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "LFO_DEPTH", lfoDepthSlider);
    
    // ===== DELAY CONTROLS =====
    setupReverbKnob(delayMixSlider, delayMixLabel, "MIX");
    setupReverbKnob(delayTimeSlider, delayTimeLabel, "TIME");
    setupReverbKnob(delayFeedbackSlider, delayFeedbackLabel, "FDBK");
    
    delaySectionLabel.setText("DELAY", juce::dontSendNotification);
    delaySectionLabel.setJustificationType(juce::Justification::centred);
    delaySectionLabel.setFont(creepsterFont.withHeight(14.0f));
    delaySectionLabel.setLookAndFeel(&carvedLabelLookAndFeel);
    addAndMakeVisible(delaySectionLabel);
    
    delayMixAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "DELAY_MIX", delayMixSlider);
    delayTimeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "DELAY_TIME", delayTimeSlider);
    delayFeedbackAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "DELAY_FEEDBACK", delayFeedbackSlider);
    
    // ===== CHORUS CONTROLS =====
    setupReverbKnob(chorusDepthSlider, chorusDepthLabel, "DEPTH");
    setupReverbKnob(chorusRateSlider, chorusRateLabel, "RATE");
    
    chorusSectionLabel.setText("CHORUS", juce::dontSendNotification);
    chorusSectionLabel.setJustificationType(juce::Justification::centred);
    chorusSectionLabel.setFont(creepsterFont.withHeight(14.0f));
    chorusSectionLabel.setLookAndFeel(&carvedLabelLookAndFeel);
    addAndMakeVisible(chorusSectionLabel);
    
    chorusDepthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "CHORUS_DEPTH", chorusDepthSlider);
    chorusRateAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "CHORUS_RATE", chorusRateSlider);
    
    // ===== VOLUME CONTROL =====
    setupReverbKnob(volumeSlider, volumeLabel, "VOLUME");
    volumeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        audioProcessor.getValueTreeState(), "VOLUME", volumeSlider);
    
    // ===== EFFECT TOGGLE BUTTONS =====
    addAndMakeVisible(reverbToggle);
    addAndMakeVisible(filterToggle);
    addAndMakeVisible(lfoToggle);
    addAndMakeVisible(delayToggle);
    addAndMakeVisible(chorusToggle);
    
    reverbToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.getValueTreeState(), "REVERB_ENABLED", reverbToggle);
    filterToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.getValueTreeState(), "FILTER_ENABLED", filterToggle);
    lfoToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.getValueTreeState(), "LFO_ENABLED", lfoToggle);
    delayToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.getValueTreeState(), "DELAY_ENABLED", delayToggle);
    chorusToggleAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        audioProcessor.getValueTreeState(), "CHORUS_ENABLED", chorusToggle);
    
    // ===== APPLY STONE KNOB LOOKANDFEEL TO ALL KNOBS =====
    // Ghost intensity - Master (button1)
    ghostIntensitySlider.setLookAndFeel(&masterKnobLookAndFeel);
    
    // Filter Cutoff - Master (most important filter control!)
    filterCutoffSlider.setLookAndFeel(&masterKnobLookAndFeel);
    // Filter Resonance - Secondary
    filterResonanceSlider.setLookAndFeel(&secondaryKnobLookAndFeel);
    
    // ADSR knobs - Tertiary
    attackSlider.setLookAndFeel(&tertiaryKnobLookAndFeel);
    decaySlider.setLookAndFeel(&tertiaryKnobLookAndFeel);
    sustainSlider.setLookAndFeel(&tertiaryKnobLookAndFeel);
    releaseSlider.setLookAndFeel(&tertiaryKnobLookAndFeel);
    
    // LFO knobs - Tertiary
    lfoRateSlider.setLookAndFeel(&tertiaryKnobLookAndFeel);
    lfoDepthSlider.setLookAndFeel(&tertiaryKnobLookAndFeel);
    
    // Volume - Secondary (important!)
    volumeSlider.setLookAndFeel(&secondaryKnobLookAndFeel);
    
    // Delay Mix - Secondary (main delay control)
    delayMixSlider.setLookAndFeel(&secondaryKnobLookAndFeel);
    // Delay Time/Feedback - Small
    delayTimeSlider.setLookAndFeel(&smallKnobLookAndFeel);
    delayFeedbackSlider.setLookAndFeel(&smallKnobLookAndFeel);
    
    // Chorus knobs - Small
    chorusDepthSlider.setLookAndFeel(&smallKnobLookAndFeel);
    chorusRateSlider.setLookAndFeel(&smallKnobLookAndFeel);
    
    // Reverb Mix - Secondary (main reverb control)
    reverbMixSlider.setLookAndFeel(&secondaryKnobLookAndFeel);
    // Other reverb knobs - Small
    reverbSizeSlider.setLookAndFeel(&smallKnobLookAndFeel);
    reverbDecaySlider.setLookAndFeel(&smallKnobLookAndFeel);
    reverbPredelaySlider.setLookAndFeel(&smallKnobLookAndFeel);
    reverbDampingSlider.setLookAndFeel(&smallKnobLookAndFeel);
    reverbWidthSlider.setLookAndFeel(&smallKnobLookAndFeel);
    
    // Setup preset selector
    presetSelector.setTextWhenNothingSelected("Select Preset...");
    presetSelector.setTextWhenNoChoicesAvailable("No Presets Available");
    presetSelector.setColour(juce::ComboBox::textColourId, juce::Colours::red);
    presetSelector.setColour(juce::ComboBox::backgroundColourId, juce::Colours::black);
    addAndMakeVisible(presetSelector);
    
    presetLabel.setText("PRESET", juce::dontSendNotification);
    presetLabel.setJustificationType(juce::Justification::centred);
    presetLabel.setColour(juce::Label::textColourId, juce::Colour(0xff6EFAEE));
    presetLabel.setComponentEffect(glowEffect.get());
    presetLabel.setBufferedToImage(true);
    addAndMakeVisible(presetLabel);
    
    savePresetButton.setButtonText("SAVE");
    savePresetButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff2a2530));
    savePresetButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xff6EFAEE));
    addAndMakeVisible(savePresetButton);
    
    // Load available presets
    refreshPresetList();
    
    presetSelector.onChange = [this]()
    {
        auto selectedId = presetSelector.getSelectedId();
        if (selectedId > 0)
        {
            auto presets = audioProcessor.getAvailablePresets();
            if (selectedId <= presets.size())
            {
                // Clear all notes before loading preset
                keyboardState.allNotesOff(1);
                
                audioProcessor.loadPreset(presets[selectedId - 1]);
                // Visual confirmation that preset loaded
                presetLabel.setText("LOADED: " + presets[selectedId - 1].getFileNameWithoutExtension(), juce::dontSendNotification);
                juce::Timer::callAfterDelay(2000, [this]() {
                    presetLabel.setText("PRESET", juce::dontSendNotification);
                });
            }
        }
    };
    
    savePresetButton.onClick = [this]()
    {
        // Simple preset save with timestamp
        auto timestamp = juce::Time::getCurrentTime().formatted("%Y%m%d_%H%M%S");
        auto presetName = "Preset_" + timestamp;
        auto presetFile = audioProcessor.getPresetsFolder().getChildFile(presetName + ".preset");
        audioProcessor.savePreset(presetFile);
        refreshPresetList();
        
        // Select the newly saved preset
        auto presets = audioProcessor.getAvailablePresets();
        for (int i = 0; i < presets.size(); ++i)
        {
            if (presets[i] == presetFile)
            {
                presetSelector.setSelectedId(i + 1, juce::dontSendNotification);
                break;
            }
        }
    };
    
    // Setup Lever to open TV Preset Selector
    addAndMakeVisible(presetLever);
    
    // Setup pullmedaddy image above the lever
    pullMeDaddyImage.setImage(juce::ImageCache::getFromMemory(BinaryData::pullmedaddy_png, BinaryData::pullmedaddy_pngSize));
    pullMeDaddyImage.setRotation(-15.0f);  // Rotate 15 degrees to the left
    addAndMakeVisible(pullMeDaddyImage);
    
    // Setup title image - centered at top with cyan glow
    titleImage.setImage(juce::ImageCache::getFromMemory(BinaryData::Title_png, BinaryData::Title_pngSize));
    titleGlowEffect = std::make_unique<juce::GlowEffect>();
    titleGlowEffect->setGlowProperties(12.0f, juce::Colour(0xff6EFAEE));  // Cyan glow
    titleImage.setComponentEffect(titleGlowEffect.get());
    titleImage.setBufferedToImage(true);
    addAndMakeVisible(titleImage);
    presetLever.onLeverOn = [this]()
    {
        // Hide the preset selector dropdown to prevent it showing through
        presetSelector.setVisible(false);
        tvPresetSelector.setPresets(audioProcessor.getAvailablePresets());
        tvPresetSelector.show();
    };
    presetLever.onLeverOff = [this]()
    {
        // Show preset selector again when TV closes
        presetSelector.setVisible(true);
    };
    
    // Setup TV Preset Selector callbacks (added last to be on top)
    tvPresetSelector.setOnPresetSelected([this](const juce::File& preset)
    {
        keyboardState.allNotesOff(1);
        audioProcessor.loadPreset(preset);
        presetLabel.setText("LOADED: " + preset.getFileNameWithoutExtension(), juce::dontSendNotification);
        juce::Timer::callAfterDelay(2000, [this]() {
            presetLabel.setText("PRESET", juce::dontSendNotification);
        });
        
        // Update combo box selection
        auto presets = audioProcessor.getAvailablePresets();
        for (int i = 0; i < presets.size(); ++i)
        {
            if (presets[i] == preset)
            {
                presetSelector.setSelectedId(i + 1, juce::dontSendNotification);
                break;
            }
        }
    });
    
    tvPresetSelector.setOnClose([this]()
    {
        tvPresetSelector.hide();
        presetLever.setOn(false);  // Return lever to off position
        presetSelector.setVisible(true);  // Show preset selector again
    });

    // Setup debug engine label
    engineDebugLabel.setText("ENGINE: ---", juce::dontSendNotification);
    engineDebugLabel.setJustificationType(juce::Justification::centredLeft);
    engineDebugLabel.setColour(juce::Label::textColourId, juce::Colour(0xffFF6B6B));  // Red/coral color
    engineDebugLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xaa000000));  // Semi-transparent black
    engineDebugLabel.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 14.0f, juce::Font::bold));
    addAndMakeVisible(engineDebugLabel);
    updateEngineDebugLabel();

    // Add TV Preset Selector LAST so it's on top of everything
    addChildComponent(tvPresetSelector);
    tvPresetSelector.setManualPaint(true);  // We paint it manually in paintOverChildren

    // Start animation timer at 30 FPS for smoother playback
    startTimer(33); // 33ms = ~30 FPS
}

MoogVSTAudioProcessorEditor::~MoogVSTAudioProcessorEditor()
{
    stopTimer();

    // Clear LookAndFeel references before destruction
    ghostIntensitySlider.setLookAndFeel(nullptr);
    filterCutoffSlider.setLookAndFeel(nullptr);
    filterResonanceSlider.setLookAndFeel(nullptr);
    attackSlider.setLookAndFeel(nullptr);
    decaySlider.setLookAndFeel(nullptr);
    sustainSlider.setLookAndFeel(nullptr);
    releaseSlider.setLookAndFeel(nullptr);
    lfoRateSlider.setLookAndFeel(nullptr);
    lfoDepthSlider.setLookAndFeel(nullptr);
    delayMixSlider.setLookAndFeel(nullptr);
    delayTimeSlider.setLookAndFeel(nullptr);
    delayFeedbackSlider.setLookAndFeel(nullptr);
    chorusDepthSlider.setLookAndFeel(nullptr);
    chorusRateSlider.setLookAndFeel(nullptr);
    reverbMixSlider.setLookAndFeel(nullptr);
    reverbSizeSlider.setLookAndFeel(nullptr);
    reverbDecaySlider.setLookAndFeel(nullptr);
    reverbPredelaySlider.setLookAndFeel(nullptr);
    reverbDampingSlider.setLookAndFeel(nullptr);
    reverbWidthSlider.setLookAndFeel(nullptr);
    volumeSlider.setLookAndFeel(nullptr);
    
    // Clear label LookAndFeel references
    ghostIntensityLabel.setLookAndFeel(nullptr);
    reverbSectionLabel.setLookAndFeel(nullptr);
    filterSectionLabel.setLookAndFeel(nullptr);
    adsrSectionLabel.setLookAndFeel(nullptr);
    lfoSectionLabel.setLookAndFeel(nullptr);
    delaySectionLabel.setLookAndFeel(nullptr);
    chorusSectionLabel.setLookAndFeel(nullptr);

    // Clear component effects so they don't point to freed memory
    // Remove knob shadow where applied
    if (ghostIntensitySlider.getComponentEffect() == knobShadowEffect.get())
        ghostIntensitySlider.setComponentEffect(nullptr);

    // Reset effect ownership
    knobShadowEffect.reset();
    glowEffect.reset();
    
    // Clear title glow effect
    if (titleImage.getComponentEffect() == titleGlowEffect.get())
        titleImage.setComponentEffect(nullptr);
    titleGlowEffect.reset();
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
    
    // Animate slime based on audio (like ghost)
    if (slimeFramesLoaded && animationFrame % 3 == 0)
    {
        slimeAnimation.update(isSinging);
    }
    
    // Update title glow - flicker and respond to audio with smooth interpolation
    if (titleGlowEffect)
    {
        float baseGlow = 8.0f;
        float flicker = 0.5f * std::sin(animationFrame * 0.15f) + 0.3f * std::sin(animationFrame * 0.37f);
        
        // Smooth interpolation for audio response
        float targetIntensity = isSinging ? 10.0f : 0.0f;
        float smoothSpeed = isSinging ? 0.15f : 0.05f;  // Faster attack, slower release
        titleGlowIntensity += (targetIntensity - titleGlowIntensity) * smoothSpeed;
        
        float glowRadius = baseGlow + flicker + titleGlowIntensity;
        titleGlowEffect->setGlowProperties(glowRadius, juce::Colour(0xff6EFAEE));
        titleImage.repaint();
    }
    
    // Update engine debug label
    updateEngineDebugLabel();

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
    if (!framesLoaded || ghostAnimation.getFrameCount() == 0)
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
    transitionFrameDelay = 0; // Reset when not in transition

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
    currentFrame = juce::jlimit(0, ghostAnimation.getFrameCount() - 1, currentFrame);
}

void MoogVSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    // Fill with black first to prevent transparency issues
    g.fillAll(juce::Colours::black);

    // Calculate background area (exclude keyboard space at bottom)
    auto bgBounds = bounds;
    bgBounds.removeFromBottom(100); // Remove keyboard height

    // Layer 0: Slime animation (bottom left corner, smaller)
    if (slimeFramesLoaded)
    {
        auto slimeFrame = slimeAnimation.getLeftFrame();
        if (slimeFrame.isValid())
        {
            // Draw slime smaller in bottom left corner
            int slimeWidth = 242;
            int slimeHeight = 242;
            int slimeX = 45;
            int slimeY = bgBounds.getHeight() - slimeHeight - 10;
            
            auto slimeBounds = juce::Rectangle<float>(
                static_cast<float>(slimeX), 
                static_cast<float>(slimeY), 
                static_cast<float>(slimeWidth), 
                static_cast<float>(slimeHeight));
            
            g.drawImage(slimeFrame, slimeBounds, juce::RectanglePlacement::centred);
        }
    }
    
    // Layer 0b: Second slime on right side (flipped horizontally)
    if (slimeFramesLoaded)
    {
        auto slimeFrameRight = slimeAnimation.getRightFrame();
        if (slimeFrameRight.isValid())
        {
            int slimeWidth = 242;
            int slimeHeight = 242;
            int slimeX = getWidth() - slimeWidth - 45; // Right side
            int slimeY = bgBounds.getHeight() - slimeHeight - 10;
            
            // Draw flipped using transform - scale image to fit bounds then flip
            float scaleX = static_cast<float>(slimeWidth) / static_cast<float>(slimeFrameRight.getWidth());
            float scaleY = static_cast<float>(slimeHeight) / static_cast<float>(slimeFrameRight.getHeight());
            float scale = juce::jmin(scaleX, scaleY);
            
            float drawWidth = slimeFrameRight.getWidth() * scale;
            float drawHeight = slimeFrameRight.getHeight() * scale;
            float drawX = slimeX + (slimeWidth - drawWidth) / 2.0f;
            float drawY = slimeY + (slimeHeight - drawHeight) / 2.0f;
            
            // Flip horizontally: translate to right edge, scale -1 on X
            auto transform = juce::AffineTransform::scale(-scale, scale)
                .translated(drawX + drawWidth, drawY);
            
            g.drawImageTransformed(slimeFrameRight, transform);
        }
    }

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

    if (framesLoaded && currentFrame < ghostAnimation.getFrameCount())
    {
        g.drawImage(ghostAnimation.getFrame(currentFrame), ghostBounds,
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

    // Layer 3.25: Neon arc indicator for intensity knob (3 modes: 0, 0.5, 1)
    {
        auto knobBounds = ghostIntensitySlider.getBounds().toFloat();
        float cx = knobBounds.getCentreX();
        float cy = knobBounds.getCentreY();
        float arcR = (knobBounds.getWidth() / 2.0f + 8.0f) * 0.8f;  // 20% smaller arc
        
        float knobValue = static_cast<float>(ghostIntensitySlider.getValue());
        float pulse = 0.85f + 0.15f * std::sin(animationFrame * 0.1f);
        
        const float rotaryStartAngle = -2.356194f;
        const float rotaryEndAngle = 2.356194f;
        
        auto juceToDrawAngle = [](float juceAngle) {
            return juceAngle - juce::MathConstants<float>::pi / 2.0f;
        };
        
        // Carved groove effect - draw multiple layers for 3D carved look
        // Outer edge (lighter) -> Middle (darker) -> Inner edge (lighter)
        float grooveWidth = 8.0f;
        
        // Outer edge - semi-transparent for subtle engraved look
        juce::Path outerPath;
        for (int i = 0; i <= 60; ++i)
        {
            float t = i / 60.0f;
            float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            float drawAngle = juceToDrawAngle(juceAngle);
            float px = cx + std::cos(drawAngle) * (arcR + grooveWidth/2.0f - 1.0f);
            float py = cy + std::sin(drawAngle) * (arcR + grooveWidth/2.0f - 1.0f);
            if (i == 0) outerPath.startNewSubPath(px, py);
            else outerPath.lineTo(px, py);
        }
        g.setColour(juce::Colour(0xff292D30).withAlpha(0.5f));  // 50% transparent
        g.strokePath(outerPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        
        // Inner edge - lighter stone color  
        juce::Path innerPath;
        for (int i = 0; i <= 60; ++i)
        {
            float t = i / 60.0f;
            float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            float drawAngle = juceToDrawAngle(juceAngle);
            float px = cx + std::cos(drawAngle) * (arcR - grooveWidth/2.0f + 1.0f);
            float py = cy + std::sin(drawAngle) * (arcR - grooveWidth/2.0f + 1.0f);
            if (i == 0) innerPath.startNewSubPath(px, py);
            else innerPath.lineTo(px, py);
        }
        g.setColour(juce::Colour(0xff292D30));  // Inner edge - lighter
        g.strokePath(innerPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        
        // Middle groove - darker (carved in)
        juce::Path middlePath;
        for (int i = 0; i <= 60; ++i)
        {
            float t = i / 60.0f;
            float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            float drawAngle = juceToDrawAngle(juceAngle);
            float px = cx + std::cos(drawAngle) * arcR;
            float py = cy + std::sin(drawAngle) * arcR;
            if (i == 0) middlePath.startNewSubPath(px, py);
            else middlePath.lineTo(px, py);
        }
        g.setColour(juce::Colour(0xff121413));  // Middle - darker carved groove
        g.strokePath(middlePath, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        
        // Value arc with glow - draw from START (7 o'clock) TO current value
        // Fits inside the carved groove
        if (knobValue > 0.01f)
        {
            // Enhanced glow layers - outer layers fade to transparent for engraved look
            for (int layer = 8; layer >= 1; --layer)
            {
                juce::Path glowPath;
                int steps = juce::jmax(10, static_cast<int>(50 * knobValue));
                for (int i = 0; i <= steps; ++i)
                {
                    float t = (i / static_cast<float>(steps)) * knobValue;
                    float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
                    float drawAngle = juceToDrawAngle(juceAngle);
                    float px = cx + std::cos(drawAngle) * arcR;
                    float py = cy + std::sin(drawAngle) * arcR;
                    if (i == 0) glowPath.startNewSubPath(px, py);
                    else glowPath.lineTo(px, py);
                }
                // Outer layers (high layer number) = low alpha, inner layers = high alpha
                float layerRatio = (layer - 1) / 7.0f;  // 0.0 (inner) to 1.0 (outer)
                float alpha = pulse * (1.0f - layerRatio * layerRatio);  // Quadratic falloff to transparent
                g.setColour(juce::Colour(0xff6EFAEE).withAlpha(alpha * 0.4f));
                g.strokePath(glowPath, juce::PathStrokeType(1.5f + layer * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            
            // Main arc - thinner to fit groove
            juce::Path valuePath;
            int valueSteps = juce::jmax(10, static_cast<int>(50 * knobValue));
            for (int i = 0; i <= valueSteps; ++i)
            {
                float t = (i / static_cast<float>(valueSteps)) * knobValue;
                float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
                float drawAngle = juceToDrawAngle(juceAngle);
                float px = cx + std::cos(drawAngle) * arcR;
                float py = cy + std::sin(drawAngle) * arcR;
                if (i == 0) valuePath.startNewSubPath(px, py);
                else valuePath.lineTo(px, py);
            }
            // Main arc with enhanced glow
            g.setColour(juce::Colour(0xff6EFAEE).withAlpha(0.9f * pulse));
            g.strokePath(valuePath, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(juce::Colour(0xffCCFFFF).withAlpha(0.95f * pulse));
            g.strokePath(valuePath, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // Layer 3.3: Radial line glow indicator for delay knob (lines around the knob like tick marks)
    {
        auto knobBounds = delayMixSlider.getBounds().toFloat();
        float cx = knobBounds.getCentreX();
        float cy = knobBounds.getCentreY();
        float innerRadius = (knobBounds.getWidth() / 2.0f + 2.0f) * 0.75f;  // Just outside the knob (smaller)
        float outerRadius = innerRadius + 8.0f;  // Length of each line (shorter)
        
        float delayValue = static_cast<float>(delayMixSlider.getValue());
        float pulse = 0.85f + 0.15f * std::sin(animationFrame * 0.1f);
        
        // Same arc range as intensity knob (7 o'clock to 5 o'clock)
        const float rotaryStartAngle = -2.356194f;
        const float rotaryEndAngle = 2.356194f;
        
        auto juceToDrawAngle = [](float juceAngle) {
            return juceAngle - juce::MathConstants<float>::pi / 2.0f;
        };
        
        // Number of radial lines around the knob
        const int numLines = 32;
        
        // Draw carved groove background for each radial line
        for (int i = 0; i < numLines; ++i)
        {
            float t = i / static_cast<float>(numLines - 1);
            float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
            float drawAngle = juceToDrawAngle(juceAngle);
            
            float innerX = cx + std::cos(drawAngle) * innerRadius;
            float innerY = cy + std::sin(drawAngle) * innerRadius;
            float outerX = cx + std::cos(drawAngle) * outerRadius;
            float outerY = cy + std::sin(drawAngle) * outerRadius;
            
            // Carved groove effect
            float perpX = -std::sin(drawAngle);
            float perpY = std::cos(drawAngle);
            
            // Outer edge (carved look)
            g.setColour(juce::Colour(0xff292D30).withAlpha(0.5f));
            g.drawLine(innerX + perpX, innerY + perpY, outerX + perpX, outerY + perpY, 1.5f);
            
            // Inner edge
            g.setColour(juce::Colour(0xff292D30));
            g.drawLine(innerX - perpX, innerY - perpY, outerX - perpX, outerY - perpY, 1.5f);
            
            // Middle groove (darker)
            g.setColour(juce::Colour(0xff121413));
            g.drawLine(innerX, innerY, outerX, outerY, 3.0f);
        }
        
        // Animated wave glow effect based on delay value
        if (delayValue > 0.01f)
        {
            // Calculate which line is the "hit" line (wave travels around)
            float wavePos = std::fmod(animationFrame * 0.03f, 1.0f);  // Wave speed
            int hitLine = static_cast<int>(wavePos * numLines);
            
            for (int i = 0; i < numLines; ++i)
            {
                // Only light up lines up to the current value
                float lineProgress = (i + 1) / static_cast<float>(numLines);
                if (lineProgress > delayValue) continue;
                
                float t = i / static_cast<float>(numLines - 1);
                float juceAngle = rotaryStartAngle + t * (rotaryEndAngle - rotaryStartAngle);
                float drawAngle = juceToDrawAngle(juceAngle);
                
                float innerX = cx + std::cos(drawAngle) * innerRadius;
                float innerY = cy + std::sin(drawAngle) * innerRadius;
                float outerX = cx + std::cos(drawAngle) * outerRadius;
                float outerY = cy + std::sin(drawAngle) * outerRadius;
                
                // Calculate distance from hit line for glow falloff (wrap around)
                int distFromHit = std::min(std::abs(i - hitLine), numLines - std::abs(i - hitLine));
                float glowIntensity = 0.0f;
                
                if (distFromHit == 0)
                    glowIntensity = 1.0f;  // Maximum intensity at hit line
                else if (distFromHit == 1)
                    glowIntensity = 0.6f;  // Soft glow adjacent
                else if (distFromHit == 2)
                    glowIntensity = 0.3f;  // Faint glow
                else
                    glowIntensity = 0.1f;  // Base glow for active lines
                
                // Draw glow layers
                for (int layer = 5; layer >= 1; --layer)
                {
                    float layerRatio = (layer - 1) / 4.0f;
                    float alpha = pulse * glowIntensity * (1.0f - layerRatio * layerRatio) * 0.5f;
                    g.setColour(juce::Colour(0xff6EFAEE).withAlpha(alpha));
                    g.drawLine(innerX, innerY, outerX, outerY, 2.0f + layer * 2.0f);
                }
                
                // Main bright line
                g.setColour(juce::Colour(0xff6EFAEE).withAlpha(0.9f * pulse * glowIntensity));
                g.drawLine(innerX, innerY, outerX, outerY, 2.5f);
                
                // Core highlight
                g.setColour(juce::Colour(0xffCCFFFF).withAlpha(0.95f * pulse * glowIntensity));
                g.drawLine(innerX, innerY, outerX, outerY, 1.0f);
            }
        }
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

    // Get TV progress for fade effects
    float tvProgress = tvPresetSelector.getDropProgress();
    
    // Layer 4: Spectrum overlay - always draw at full opacity
    // The darkness overlay will fade it out visually
    if (spectrumImage.isValid())
    {
        g.setOpacity(1.0f);
        g.drawImage(spectrumImage, bgBounds.toFloat(),
                   juce::RectanglePlacement::stretchToFit);
    }
    
    // Layer 4.5: Cinematic darkness fade when TV is showing
    // Only draw darkness if TV is actually animating
    if (tvProgress > 0.01f)
    {
        // Simple linear fade for darkness
        float darknessAlpha = tvProgress * 0.85f;
        g.setColour(juce::Colours::black.withAlpha(darknessAlpha));
        g.fillRect(bgBounds);
    }
    
    // Layer 5: TV preset selector (drawn on top of darkness)
    if (tvPresetSelector.isVisible() && tvProgress > 0.01f)
    {
        tvPresetSelector.paintTV(g);
    }
}

void MoogVSTAudioProcessorEditor::refreshPresetList()
{
    presetSelector.clear();
    auto presets = audioProcessor.getAvailablePresets();
    
    DBG("=== REFRESHING PRESET LIST ===");
    DBG("Found " << presets.size() << " presets");
    
    int id = 1;
    for (auto& preset : presets)
    {
        DBG("Adding preset: " << preset.getFileNameWithoutExtension());
        presetSelector.addItem(preset.getFileNameWithoutExtension(), id++);
    }
    
    DBG("Preset list refresh complete");
}

void MoogVSTAudioProcessorEditor::resized()
{
    auto bounds = getLocalBounds();
    
    // ========== LAYOUT ZONES (original 4096x2464 scaled to 30%) ==========
    const float scale = 0.3f;
    
    // Frame boundaries in scaled coordinates
    const int frameTop = static_cast<int>(62 * scale);      // ~19px
    const int frameLeft = static_cast<int>(47 * scale);     // ~14px
    const int frameRight = static_cast<int>(55 * scale);    // ~17px
    
    // Zone boundaries in scaled coordinates
    const int leftToScreen = static_cast<int>(1048 * scale);    // ~314px - left edge to screen
    const int rightToScreen = static_cast<int>(1007 * scale);   // ~302px - right edge to screen  
    const int bottomToScreen = static_cast<int>(544 * scale);   // ~163px - NO GO ZONE
    const int topToScreen = static_cast<int>(414 * scale);      // ~124px - top to screen
    
    // Background height
    int bgHeight = static_cast<int>(2464 * scale);  // ~739px

    // Reserve keyboard space
    auto keyboardArea = bounds.removeFromBottom(100);
    keyboardComponent.setBounds(keyboardArea.reduced(10, 10));
    
    // ========== LEFT ZONE CALCULATIONS ==========
    // Usable area: from frameLeft to (leftToScreen - some margin before screen)
    int leftZoneX1 = frameLeft;
    int leftZoneX2 = leftToScreen - 15;  // Leave margin before screen
    int leftZoneWidth = leftZoneX2 - leftZoneX1;
    int leftZoneCenterX = leftZoneX1 + leftZoneWidth / 2;
    
    // Usable Y: from frameTop to (bgHeight - bottomToScreen)
    int usableTop = frameTop;
    int usableBottom = bgHeight - bottomToScreen;
    int usableHeight = usableBottom - usableTop;
    
    // ========== RIGHT ZONE CALCULATIONS ==========
    int rightZoneX1 = getWidth() - rightToScreen + 15;  // Leave margin after screen
    int rightZoneX2 = getWidth() - frameRight;
    int rightZoneWidth = rightZoneX2 - rightZoneX1;
    int rightZoneCenterX = rightZoneX1 + rightZoneWidth / 2;
    
    // ========== KNOB SIZES - scaled to fill space ==========
    // Left zone is ~285px wide, right zone is ~285px wide
    // Usable height is ~557px (from ~19px to ~576px)
    int hugeKnobW = juce::jmin(200, leftZoneWidth - 20);   // Intensity - bigger
    int largeKnobW = juce::jmin(120, leftZoneWidth - 40);  // Large knobs - bigger
    int mediumKnobW = juce::jmin(95, leftZoneWidth - 60);  // Medium knobs - bigger
    int smallKnobW = juce::jmin(80, leftZoneWidth - 80);   // Small knobs - bigger
    int labelH = 16;  // Bigger text for readability
    
    // ========== LEFT ZONE LAYOUT ==========
    // ========== LEFT ZONE LAYOUT - Clean Grid Structure ==========
    // Calculate even spacing for 4 rows
    int rowSpacing = 12;
    int knobSize = mediumKnobW;
    int smallKnob = smallKnobW - 10;
    
    // ROW 1: INTENSITY - Big centered knob at top
    int row1Y = usableTop + 10;
    ghostIntensitySlider.setBounds(leftZoneCenterX - hugeKnobW / 2, row1Y, hugeKnobW, hugeKnobW);
    ghostIntensityLabel.setBounds(leftZoneCenterX - 60, row1Y + hugeKnobW + 4, 120, labelH);
    
    // ROW 2: FILTER & LFO - Two columns
    int row2Y = row1Y + hugeKnobW + labelH + rowSpacing + 15;
    int colWidth = leftZoneWidth / 2;
    int col1CenterX = leftZoneX1 + colWidth / 2;
    int col2CenterX = leftZoneX1 + colWidth + colWidth / 2;
    
    // Filter column (left)
    filterSectionLabel.setBounds(col1CenterX - 40, row2Y - 18, 80, 16);
    filterCutoffSlider.setBounds(col1CenterX - knobSize / 2, row2Y, knobSize, knobSize);
    filterCutoffLabel.setBounds(col1CenterX - 40, row2Y + knobSize + 4, 80, labelH);
    filterToggle.setBounds(-100, -100, 1, 1);  // Hidden
    filterResonanceSlider.setBounds(-100, -100, 1, 1);
    filterResonanceLabel.setBounds(-100, -100, 1, 1);
    
    // LFO column (right)
    lfoSectionLabel.setBounds(col2CenterX - 40, row2Y - 18, 80, 16);
    lfoDepthSlider.setBounds(col2CenterX - knobSize / 2, row2Y, knobSize, knobSize);
    lfoDepthLabel.setBounds(col2CenterX - 40, row2Y + knobSize + 4, 80, labelH);
    lfoToggle.setBounds(-100, -100, 1, 1);  // Hidden
    lfoRateSlider.setBounds(-100, -100, 1, 1);
    lfoRateLabel.setBounds(-100, -100, 1, 1);
    
    // ROW 3: ENVELOPE (Attack & Release) - Two columns
    int row3Y = row2Y + knobSize + labelH + 25 + rowSpacing;
    adsrSectionLabel.setBounds(leftZoneCenterX - 50, row3Y - 18, 100, 16);
    
    // Attack (left)
    attackSlider.setBounds(col1CenterX - smallKnob / 2, row3Y, smallKnob, smallKnob);
    attackLabel.setBounds(col1CenterX - 35, row3Y + smallKnob + 4, 70, labelH);
    
    // Release (right)
    releaseSlider.setBounds(col2CenterX - smallKnob / 2, row3Y, smallKnob, smallKnob);
    releaseLabel.setBounds(col2CenterX - 35, row3Y + smallKnob + 4, 70, labelH);
    
    decaySlider.setBounds(-100, -100, 1, 1);
    decayLabel.setBounds(-100, -100, 1, 1);
    sustainSlider.setBounds(-100, -100, 1, 1);
    sustainLabel.setBounds(-100, -100, 1, 1);
    
    // ROW 4: VOLUME - Centered at bottom
    int row4Y = row3Y + smallKnob + labelH + rowSpacing + 5;
    if (row4Y + knobSize + labelH > usableBottom) row4Y = usableBottom - knobSize - labelH - 5;
    volumeSlider.setBounds(leftZoneCenterX - knobSize / 2, row4Y, knobSize, knobSize);
    volumeLabel.setBounds(leftZoneCenterX - 45, row4Y + knobSize + 4, 90, labelH);
    
    // ========== RIGHT ZONE LAYOUT - Clean Grid Structure ==========
    int rightColWidth = rightZoneWidth / 2;
    int rightCol1CenterX = rightZoneX1 + rightColWidth / 2;
    int rightCol2CenterX = rightZoneX1 + rightColWidth + rightColWidth / 2;
    
    // Hide preset selector UI (using TV instead)
    presetLabel.setBounds(-100, -100, 1, 1);
    presetSelector.setBounds(-100, -100, 1, 1);
    savePresetButton.setBounds(-100, -100, 1, 1);
    
    // Lever - positioned at 2883px from left in original 4096 space
    float leverScale = 0.3f * 0.8f * 1.15f;  // 15% bigger
    int leverOriginalWidth = 233;
    int leverOriginalHeight = 350;
    int leverWidth = static_cast<int>(leverOriginalWidth * leverScale);
    int leverHeight = static_cast<int>(leverOriginalHeight * leverScale);
    int leverX = static_cast<int>(2883 * 0.3f) - (leverWidth / 2);
    int leverY = usableTop + (usableBottom - usableTop) / 2 - (leverHeight / 2) + 30;  // Center in usable area + 30px down
    presetLever.setBounds(leverX, leverY, leverWidth, leverHeight);
    
    // Pullmedaddy image - positioned above lever
    int pullMeSize = static_cast<int>(leverWidth * 1.5f * 0.85f);  // 15% smaller
    int pullMeX = leverX + leverWidth / 2 - pullMeSize / 2;  // Centered on lever
    int pullMeY = leverY - pullMeSize - 5;  // Above the lever with 5px gap
    pullMeDaddyImage.setBounds(pullMeX, pullMeY, pullMeSize, pullMeSize);
    
    // Title image - centered at top middle of the screen
    auto titleImg = juce::ImageCache::getFromMemory(BinaryData::Title_png, BinaryData::Title_pngSize);
    float titleScale = 0.25f;  // Scale down the title
    int titleW = static_cast<int>(titleImg.getWidth() * titleScale);
    int titleH = static_cast<int>(titleImg.getHeight() * titleScale);
    int titleX = getWidth() / 2 - titleW / 2;  // Centered horizontally
    int titleY = -85;  // 30px down from -115
    titleImage.setBounds(titleX, titleY, titleW, titleH);
    
    // TV Preset Selector overlay - covers entire window
    tvPresetSelector.setBounds(getLocalBounds());
    
    // ========== RIGHT ZONE - DELAY SECTION ==========
    // Calculate even vertical distribution
    int rightUsableHeight = usableBottom - usableTop - 20;
    int rightRow1Y = usableTop + 65;  // 50px down
    
    // ROW 1: DELAY MIX - Main big knob
    int delayKnobSize = juce::jmin(hugeKnobW, 160);  // Cap size for better proportions
    delaySectionLabel.setBounds(rightZoneCenterX - 40, rightRow1Y - 18, 80, 16);
    delayMixSlider.setBounds(rightZoneCenterX - delayKnobSize / 2, rightRow1Y, delayKnobSize, delayKnobSize);
    delayMixLabel.setBounds(rightZoneCenterX - 45, rightRow1Y + delayKnobSize + 4, 90, labelH);
    
    // ROW 2: DELAY FEEDBACK & TIME - Medium knobs side by side
    int rightRow2Y = rightRow1Y + delayKnobSize + labelH - 25;  // Moved up 40px total
    int medKnob = juce::jmin(knobSize, 85);  // Medium sized knobs
    
    // Feedback (left)
    delayFeedbackSlider.setBounds(rightCol1CenterX - medKnob / 2, rightRow2Y, medKnob, medKnob);
    delayFeedbackLabel.setBounds(rightCol1CenterX - 40, rightRow2Y + medKnob + 4, 80, labelH);
    
    // Time (right)
    delayTimeSlider.setBounds(rightCol2CenterX - medKnob / 2, rightRow2Y, medKnob, medKnob);
    delayTimeLabel.setBounds(rightCol2CenterX - 40, rightRow2Y + medKnob + 4, 80, labelH);
    
    // ROW 3: CHORUS & REVERB - Smaller knobs at bottom
    int rightRow3Y = rightRow2Y + medKnob + labelH + 35;  // More space between rows
    int smallerKnob = juce::jmin(smallKnob, 70);  // Smaller knobs for effects
    
    // Chorus (left)
    chorusSectionLabel.setBounds(rightCol1CenterX - 45, rightRow3Y - 18, 90, 16);
    chorusDepthSlider.setBounds(rightCol1CenterX - smallerKnob / 2, rightRow3Y, smallerKnob, smallerKnob);
    chorusDepthLabel.setBounds(rightCol1CenterX - 40, rightRow3Y + smallerKnob + 4, 80, labelH);
    chorusRateSlider.setBounds(-100, -100, 1, 1);
    chorusRateLabel.setBounds(-100, -100, 1, 1);
    
    // Reverb (right)
    reverbSectionLabel.setBounds(rightCol2CenterX - 45, rightRow3Y - 18, 90, 16);
    reverbMixSlider.setBounds(rightCol2CenterX - smallerKnob / 2, rightRow3Y, smallerKnob, smallerKnob);
    reverbMixLabel.setBounds(rightCol2CenterX - 40, rightRow3Y + smallerKnob + 4, 80, labelH);
    
    // Hide extra reverb controls
    reverbSizeSlider.setBounds(-100, -100, 1, 1);
    reverbSizeLabel.setBounds(-100, -100, 1, 1);
    reverbDecaySlider.setBounds(-100, -100, 1, 1);
    reverbDecayLabel.setBounds(-100, -100, 1, 1);
    reverbPredelaySlider.setBounds(-100, -100, 1, 1);
    reverbPredelayLabel.setBounds(-100, -100, 1, 1);
    reverbDampingSlider.setBounds(-100, -100, 1, 1);
    reverbDampingLabel.setBounds(-100, -100, 1, 1);
    reverbWidthSlider.setBounds(-100, -100, 1, 1);
    reverbWidthLabel.setBounds(-100, -100, 1, 1);
    
    // ========== HIDE UNUSED TOGGLE BUTTONS ==========
    delayToggle.setBounds(-100, -100, 1, 1);
    chorusToggle.setBounds(-100, -100, 1, 1);
    reverbToggle.setBounds(-100, -100, 1, 1);
    
    // Engine debug label - hide it (was cluttering UI)
    engineDebugLabel.setBounds(-100, -100, 1, 1);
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



void MoogVSTAudioProcessorEditor::updateEngineDebugLabel()
{
    auto* engineModeParam = audioProcessor.getValueTreeState().getRawParameterValue("ENGINE_MODE");
    if (engineModeParam)
    {
        // getRawParameterValue returns the actual index for Choice parameters (0, 1, 2, 3)
        float rawValue = engineModeParam->load();
        int engineMode = juce::jlimit(0, 3, static_cast<int>(std::round(rawValue)));
        
        juce::String engineName;
        juce::Colour engineColor;
        
        switch (engineMode)
        {
            case 0:
                engineName = "SUBTRACTIVE";
                engineColor = juce::Colour(0xffFF6B6B);  // Coral red
                break;
            case 1:
                engineName = "HAMMOND B3";
                engineColor = juce::Colour(0xffFFE66D);  // Yellow
                break;
            case 2:
                engineName = "GRAND PIANO";
                engineColor = juce::Colour(0xff6EFAEE);  // Cyan
                break;
            case 3:
                engineName = "HYBRID";
                engineColor = juce::Colour(0xffC792EA);  // Purple
                break;
            default:
                engineName = "UNKNOWN";
                engineColor = juce::Colours::white;
                break;
        }
        
        engineDebugLabel.setText("ENGINE: " + engineName, juce::dontSendNotification);
        engineDebugLabel.setColour(juce::Label::textColourId, engineColor);
    }
}
