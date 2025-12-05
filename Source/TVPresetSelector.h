#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"

class TVPresetSelector : public juce::Component,
                         private juce::Timer
{
public:
    TVPresetSelector();
    ~TVPresetSelector() override;

    void paint(juce::Graphics& g) override;
    void paintTV(juce::Graphics& g);  // For manual painting from parent
    void resized() override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    void mouseDrag(const juce::MouseEvent& e) override;

    // Show/hide the TV with animation
    void show();
    void hide();
    bool isShowing() const { return isVisible() && dropProgress > 0.0f; }
    float getDropProgress() const { return dropProgress; }
    
    // Set whether to skip normal paint (for manual painting from parent)
    void setManualPaint(bool manual) { manualPaintMode = manual; }

    // Preset management
    void setPresets(const juce::Array<juce::File>& presetFiles);
    void setOnPresetSelected(std::function<void(const juce::File&)> callback);
    void setOnClose(std::function<void()> callback);

    // Get the current selected preset index
    int getSelectedIndex() const { return selectedPresetIndex; }

private:
    void timerCallback() override;
    void drawCCTVScreen(juce::Graphics& g, juce::Rectangle<float> screenBounds);
    void drawScanlines(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawCategoryMenu(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawPresetList(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawScrollbar(juce::Graphics& g, juce::Rectangle<float> bounds, float contentHeight, float viewHeight);
    void drawBackButton(juce::Graphics& g, juce::Rectangle<float> bounds);
    juce::String getCategoryForPreset(const juce::String& presetName);
    juce::Rectangle<float> getScreenBounds();

    juce::Image tvImage;
    
    // Animation
    float dropProgress = 0.0f;      // 0 = hidden (above screen), 1 = fully visible
    float targetProgress = 0.0f;
    bool isAnimating = false;
    
    // Screen area within TV image
    float screenLeftRatio = 0.405f;
    float screenTopRatio = 0.28f;
    float screenWidthRatio = 0.19f;
    float screenHeightRatio = 0.30f;
    
    // Preset data
    juce::Array<juce::File> presets;
    int selectedPresetIndex = -1;
    int hoveredItemIndex = -1;
    float scrollOffset = 0.0f;
    float maxScrollOffset = 0.0f;
    
    // Navigation state
    enum class ViewState { CategoryMenu, PresetList };
    ViewState currentView = ViewState::CategoryMenu;
    int selectedCategoryIndex = -1;
    
    // Scrollbar dragging
    bool isDraggingScrollbar = false;
    float scrollbarDragStartY = 0.0f;
    float scrollbarDragStartOffset = 0.0f;
    
    // Categories
    struct Category {
        juce::String name;
        juce::String icon;
        juce::Array<int> presetIndices;
    };
    juce::Array<Category> categories;
    void organizePresetsByCategory();
    
    // Callbacks
    std::function<void(const juce::File&)> onPresetSelected;
    std::function<void()> onClose;
    
    // CCTV effect
    int scanlineOffset = 0;
    float staticNoise = 0.0f;
    
    // Layout constants
    static constexpr float lineHeight = 18.0f;
    static constexpr float scrollbarWidth = 8.0f;
    static constexpr float headerHeight = 24.0f;
    
    // Manual paint mode - skip normal paint() when true
    bool manualPaintMode = false;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TVPresetSelector)
};
