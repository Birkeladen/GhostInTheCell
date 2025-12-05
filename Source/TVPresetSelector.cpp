#include "TVPresetSelector.h"

TVPresetSelector::TVPresetSelector()
{
    // Load TV image
    tvImage = juce::ImageCache::getFromMemory(BinaryData::Tv_png, BinaryData::Tv_pngSize);
    
    setVisible(false);
    setOpaque(false);  // Don't block parent's painting
    setInterceptsMouseClicks(true, true);
}

TVPresetSelector::~TVPresetSelector()
{
    stopTimer();
}

void TVPresetSelector::show()
{
    setVisible(true);
    toFront(true);
    targetProgress = 1.0f;
    isAnimating = true;
    currentView = ViewState::CategoryMenu;
    selectedCategoryIndex = -1;
    scrollOffset = 0.0f;
    hoveredItemIndex = -1;
    startTimerHz(60);
}

void TVPresetSelector::hide()
{
    targetProgress = 0.0f;
    isAnimating = true;
    startTimerHz(60);
}

void TVPresetSelector::timerCallback()
{
    float speed = 0.08f;
    if (std::abs(dropProgress - targetProgress) < 0.01f)
    {
        dropProgress = targetProgress;
        isAnimating = false;
        if (dropProgress == 0.0f)
            setVisible(false);
        stopTimer();
    }
    else
    {
        dropProgress += (targetProgress - dropProgress) * speed;
    }
    
    scanlineOffset = (scanlineOffset + 1) % 4;
    staticNoise = (std::rand() % 100) / 100.0f * 0.05f;
    
    repaint();
}

juce::Rectangle<float> TVPresetSelector::getScreenBounds()
{
    auto bounds = getLocalBounds().toFloat();
    float tvHeight = bounds.getHeight() * 0.9f;  // 10% smaller (match paintTV)
    float tvWidth = tvHeight * (tvImage.getWidth() / static_cast<float>(tvImage.getHeight()));
    float tvX = (bounds.getWidth() - tvWidth) / 2.0f;
    float finalY = (bounds.getHeight() - tvHeight) / 2.0f;
    float tvY = -tvHeight + (dropProgress * (tvHeight + finalY));
    
    return juce::Rectangle<float>(
        tvX + tvWidth * screenLeftRatio,
        tvY + tvHeight * screenTopRatio,
        tvWidth * screenWidthRatio,
        tvHeight * screenHeightRatio
    );
}

void TVPresetSelector::paint(juce::Graphics& g)
{
    // Skip normal paint if in manual paint mode (painted from parent's paintOverChildren)
    if (manualPaintMode) return;
    paintTV(g);
}

void TVPresetSelector::paintTV(juce::Graphics& g)
{
    if (dropProgress <= 0.0f) return;
    
    auto bounds = getLocalBounds().toFloat();
    
    float tvHeight = bounds.getHeight() * 0.9f;  // 10% smaller
    float tvWidth = tvHeight * (tvImage.getWidth() / static_cast<float>(tvImage.getHeight()));
    float tvX = (bounds.getWidth() - tvWidth) / 2.0f;
    float finalY = (bounds.getHeight() - tvHeight) / 2.0f;
    float tvY = -tvHeight + (dropProgress * (tvHeight + finalY));
    
    if (tvImage.isValid())
    {
        auto tvBounds = juce::Rectangle<float>(tvX, tvY, tvWidth, tvHeight);
        auto screenBounds = getScreenBounds();
        
        drawCCTVScreen(g, screenBounds);
        
        g.setOpacity(1.0f);
        g.drawImage(tvImage, tvBounds, juce::RectanglePlacement::stretchToFit, false);
    }
}

void TVPresetSelector::drawCCTVScreen(juce::Graphics& g, juce::Rectangle<float> screenBounds)
{
    g.setColour(juce::Colour(0xff0a1a0a));
    g.fillRect(screenBounds);
    
    auto contentBounds = screenBounds.reduced(8);
    
    if (currentView == ViewState::CategoryMenu)
        drawCategoryMenu(g, contentBounds);
    else
        drawPresetList(g, contentBounds);
    
    drawScanlines(g, screenBounds);
    
    // Static noise
    juce::Random rng;
    g.setColour(juce::Colours::white.withAlpha(staticNoise));
    for (int i = 0; i < 20; ++i)
    {
        float x = screenBounds.getX() + rng.nextFloat() * screenBounds.getWidth();
        float y = screenBounds.getY() + rng.nextFloat() * screenBounds.getHeight();
        g.fillRect(x, y, 2.0f, 1.0f);
    }
    
    g.setColour(juce::Colour(0xff00ff00).withAlpha(0.1f));
    g.drawRect(screenBounds, 2.0f);
}

void TVPresetSelector::drawScanlines(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    for (float y = bounds.getY() + scanlineOffset; y < bounds.getBottom(); y += 4.0f)
    {
        g.drawHorizontalLine(static_cast<int>(y), bounds.getX(), bounds.getRight());
    }
}

void TVPresetSelector::drawCategoryMenu(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    juce::Colour cctvGreen(0xff00ff00);
    juce::Colour cctvDimGreen(0xff00aa00);
    juce::Colour cctvDarkGreen(0xff006600);
    
    float y = bounds.getY();
    
    // Title
    g.setColour(cctvGreen);
    g.setFont(juce::Font(13.0f).boldened());
    g.drawText("[ SELECT CATEGORY ]", bounds.getX(), y, bounds.getWidth(), headerHeight, 
               juce::Justification::centred);
    y += headerHeight + 4;
    
    // Draw separator line
    g.setColour(cctvDimGreen.withAlpha(0.5f));
    g.drawHorizontalLine(static_cast<int>(y), bounds.getX() + 10, bounds.getRight() - 10);
    y += 8;
    
    g.setFont(juce::Font(12.0f));
    
    // Draw categories
    for (int i = 0; i < categories.size(); ++i)
    {
        if (y > bounds.getBottom() - lineHeight) break;
        
        bool isHovered = (i == hoveredItemIndex);
        auto itemBounds = juce::Rectangle<float>(bounds.getX(), y, bounds.getWidth(), lineHeight + 4);
        
        if (isHovered)
        {
            // Highlight background
            g.setColour(cctvGreen.withAlpha(0.2f));
            g.fillRoundedRectangle(itemBounds, 3.0f);
            g.setColour(cctvGreen);
        }
        else
        {
            g.setColour(cctvDimGreen);
        }
        
        // Category icon and name
        juce::String displayText = categories[i].icon + " " + categories[i].name;
        g.drawText(displayText, bounds.getX() + 8, y, bounds.getWidth() - 40, lineHeight + 4,
                   juce::Justification::centredLeft);
        
        // Preset count
        g.setColour(cctvDarkGreen);
        g.setFont(juce::Font(10.0f));
        g.drawText("(" + juce::String(categories[i].presetIndices.size()) + ")", 
                   bounds.getRight() - 35, y, 30, lineHeight + 4,
                   juce::Justification::centredRight);
        g.setFont(juce::Font(12.0f));
        
        // Arrow indicator
        if (isHovered)
        {
            g.setColour(cctvGreen);
            g.drawText(">", bounds.getRight() - 15, y, 10, lineHeight + 4,
                       juce::Justification::centred);
        }
        
        y += lineHeight + 6;
    }
}


void TVPresetSelector::drawPresetList(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    juce::Colour cctvGreen(0xff00ff00);
    juce::Colour cctvDimGreen(0xff00aa00);
    juce::Colour cctvDarkGreen(0xff005500);
    
    // Reserve space for scrollbar
    auto listBounds = bounds.withTrimmedRight(scrollbarWidth + 4);
    float y = listBounds.getY();
    
    // Back button area
    drawBackButton(g, juce::Rectangle<float>(listBounds.getX(), y, listBounds.getWidth(), headerHeight));
    y += headerHeight + 2;
    
    // Category title
    if (selectedCategoryIndex >= 0 && selectedCategoryIndex < categories.size())
    {
        g.setColour(cctvGreen);
        g.setFont(juce::Font(11.0f).boldened());
        juce::String title = categories[selectedCategoryIndex].icon + " " + 
                             categories[selectedCategoryIndex].name;
        g.drawText(title, listBounds.getX(), y, listBounds.getWidth(), lineHeight, 
                   juce::Justification::centred);
        y += lineHeight + 2;
        
        // Separator
        g.setColour(cctvDimGreen.withAlpha(0.5f));
        g.drawHorizontalLine(static_cast<int>(y), listBounds.getX() + 5, listBounds.getRight() - 5);
        y += 6;
    }
    
    // Calculate content area for presets
    float contentStartY = y;
    float viewHeight = listBounds.getBottom() - contentStartY;
    
    // Get presets for current category
    if (selectedCategoryIndex < 0 || selectedCategoryIndex >= categories.size()) return;
    
    const auto& presetIndices = categories[selectedCategoryIndex].presetIndices;
    float contentHeight = presetIndices.size() * (lineHeight + 2);
    maxScrollOffset = juce::jmax(0.0f, contentHeight - viewHeight);
    
    // Clip to content area
    g.saveState();
    g.reduceClipRegion(listBounds.getX(), static_cast<int>(contentStartY), 
                       static_cast<int>(listBounds.getWidth()), static_cast<int>(viewHeight));
    
    g.setFont(juce::Font(11.0f));
    float itemY = contentStartY - scrollOffset;
    
    for (int i = 0; i < presetIndices.size(); ++i)
    {
        int presetIdx = presetIndices[i];
        if (itemY + lineHeight < contentStartY)
        {
            itemY += lineHeight + 2;
            continue;
        }
        if (itemY > listBounds.getBottom()) break;
        
        bool isSelected = (presetIdx == selectedPresetIndex);
        bool isHovered = (i == hoveredItemIndex);
        
        auto itemBounds = juce::Rectangle<float>(listBounds.getX(), itemY, listBounds.getWidth(), lineHeight);
        
        if (isSelected)
        {
            g.setColour(cctvGreen.withAlpha(0.3f));
            g.fillRoundedRectangle(itemBounds, 2.0f);
            g.setColour(cctvGreen);
        }
        else if (isHovered)
        {
            g.setColour(cctvGreen.withAlpha(0.15f));
            g.fillRoundedRectangle(itemBounds, 2.0f);
            g.setColour(cctvDimGreen);
        }
        else
        {
            g.setColour(cctvDarkGreen);
        }
        
        juce::String prefix = isSelected ? "> " : "  ";
        if (presetIdx < presets.size())
        {
            g.drawText(prefix + presets[presetIdx].getFileNameWithoutExtension(), 
                       listBounds.getX() + 4, itemY, listBounds.getWidth() - 8, lineHeight,
                       juce::Justification::centredLeft);
        }
        
        itemY += lineHeight + 2;
    }
    
    g.restoreState();
    
    // Draw scrollbar if needed
    if (maxScrollOffset > 0)
    {
        auto scrollbarBounds = juce::Rectangle<float>(
            bounds.getRight() - scrollbarWidth,
            contentStartY,
            scrollbarWidth,
            viewHeight
        );
        drawScrollbar(g, scrollbarBounds, contentHeight, viewHeight);
    }
}

void TVPresetSelector::drawBackButton(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    juce::Colour cctvGreen(0xff00ff00);
    juce::Colour cctvDimGreen(0xff00aa00);
    
    bool isHovered = (hoveredItemIndex == -2);  // -2 = back button
    
    if (isHovered)
    {
        g.setColour(cctvGreen.withAlpha(0.2f));
        g.fillRoundedRectangle(bounds.reduced(2), 3.0f);
        g.setColour(cctvGreen);
    }
    else
    {
        g.setColour(cctvDimGreen);
    }
    
    g.setFont(juce::Font(11.0f).boldened());
    g.drawText("<< BACK", bounds, juce::Justification::centredLeft);
}

void TVPresetSelector::drawScrollbar(juce::Graphics& g, juce::Rectangle<float> bounds, 
                                      float contentHeight, float viewHeight)
{
    juce::Colour cctvGreen(0xff00ff00);
    juce::Colour cctvDarkGreen(0xff003300);
    
    // Track
    g.setColour(cctvDarkGreen);
    g.fillRoundedRectangle(bounds, 3.0f);
    
    // Thumb
    float thumbRatio = viewHeight / contentHeight;
    float thumbHeight = juce::jmax(20.0f, bounds.getHeight() * thumbRatio);
    float thumbTravel = bounds.getHeight() - thumbHeight;
    float thumbY = bounds.getY() + (maxScrollOffset > 0 ? (scrollOffset / maxScrollOffset) * thumbTravel : 0);
    
    auto thumbBounds = juce::Rectangle<float>(bounds.getX(), thumbY, bounds.getWidth(), thumbHeight);
    
    g.setColour(isDraggingScrollbar ? cctvGreen : cctvGreen.withAlpha(0.7f));
    g.fillRoundedRectangle(thumbBounds.reduced(1), 2.0f);
}

void TVPresetSelector::resized()
{
}


void TVPresetSelector::mouseDown(const juce::MouseEvent& e)
{
    auto screenBounds = getScreenBounds().reduced(8);
    
    if (!screenBounds.contains(e.position))
    {
        if (onClose) onClose();
        return;
    }
    
    float y = screenBounds.getY();
    
    if (currentView == ViewState::CategoryMenu)
    {
        y += headerHeight + 12;  // Skip title and separator
        
        for (int i = 0; i < categories.size(); ++i)
        {
            auto itemBounds = juce::Rectangle<float>(screenBounds.getX(), y, screenBounds.getWidth(), lineHeight + 6);
            if (itemBounds.contains(e.position))
            {
                selectedCategoryIndex = i;
                currentView = ViewState::PresetList;
                scrollOffset = 0.0f;
                hoveredItemIndex = -1;
                repaint();
                return;
            }
            y += lineHeight + 6;
        }
    }
    else  // PresetList view
    {
        auto listBounds = screenBounds.withTrimmedRight(scrollbarWidth + 4);
        
        // Check scrollbar click
        if (maxScrollOffset > 0)
        {
            float contentStartY = screenBounds.getY() + headerHeight + lineHeight + 10;
            float viewHeight = screenBounds.getBottom() - contentStartY;
            auto scrollbarBounds = juce::Rectangle<float>(
                screenBounds.getRight() - scrollbarWidth,
                contentStartY,
                scrollbarWidth,
                viewHeight
            );
            
            if (scrollbarBounds.contains(e.position))
            {
                isDraggingScrollbar = true;
                scrollbarDragStartY = e.position.y;
                scrollbarDragStartOffset = scrollOffset;
                return;
            }
        }
        
        // Check back button
        auto backBounds = juce::Rectangle<float>(listBounds.getX(), y, listBounds.getWidth(), headerHeight);
        if (backBounds.contains(e.position))
        {
            currentView = ViewState::CategoryMenu;
            scrollOffset = 0.0f;
            hoveredItemIndex = -1;
            repaint();
            return;
        }
        
        y += headerHeight + lineHeight + 8;  // Skip back button, title, separator
        
        // Check preset clicks
        if (selectedCategoryIndex >= 0 && selectedCategoryIndex < categories.size())
        {
            const auto& presetIndices = categories[selectedCategoryIndex].presetIndices;
            float itemY = y - scrollOffset;
            
            for (int i = 0; i < presetIndices.size(); ++i)
            {
                auto itemBounds = juce::Rectangle<float>(listBounds.getX(), itemY, listBounds.getWidth(), lineHeight + 2);
                if (itemBounds.contains(e.position) && itemY >= y - lineHeight && itemY < screenBounds.getBottom())
                {
                    int presetIdx = presetIndices[i];
                    selectedPresetIndex = presetIdx;
                    if (onPresetSelected && presetIdx < presets.size())
                        onPresetSelected(presets[presetIdx]);
                    repaint();
                    return;
                }
                itemY += lineHeight + 2;
            }
        }
    }
}

void TVPresetSelector::mouseMove(const juce::MouseEvent& e)
{
    auto screenBounds = getScreenBounds().reduced(8);
    int newHovered = -1;
    
    if (screenBounds.contains(e.position))
    {
        float y = screenBounds.getY();
        
        if (currentView == ViewState::CategoryMenu)
        {
            y += headerHeight + 12;
            
            for (int i = 0; i < categories.size(); ++i)
            {
                auto itemBounds = juce::Rectangle<float>(screenBounds.getX(), y, screenBounds.getWidth(), lineHeight + 6);
                if (itemBounds.contains(e.position))
                {
                    newHovered = i;
                    break;
                }
                y += lineHeight + 6;
            }
        }
        else
        {
            auto listBounds = screenBounds.withTrimmedRight(scrollbarWidth + 4);
            
            // Check back button
            auto backBounds = juce::Rectangle<float>(listBounds.getX(), y, listBounds.getWidth(), headerHeight);
            if (backBounds.contains(e.position))
            {
                newHovered = -2;  // Back button
            }
            else
            {
                y += headerHeight + lineHeight + 8;
                
                if (selectedCategoryIndex >= 0 && selectedCategoryIndex < categories.size())
                {
                    const auto& presetIndices = categories[selectedCategoryIndex].presetIndices;
                    float itemY = y - scrollOffset;
                    
                    for (int i = 0; i < presetIndices.size(); ++i)
                    {
                        auto itemBounds = juce::Rectangle<float>(listBounds.getX(), itemY, listBounds.getWidth(), lineHeight + 2);
                        if (itemBounds.contains(e.position) && itemY >= y - lineHeight)
                        {
                            newHovered = i;
                            break;
                        }
                        itemY += lineHeight + 2;
                    }
                }
            }
        }
    }
    
    if (newHovered != hoveredItemIndex)
    {
        hoveredItemIndex = newHovered;
        repaint();
    }
}

void TVPresetSelector::mouseDrag(const juce::MouseEvent& e)
{
    if (isDraggingScrollbar && maxScrollOffset > 0)
    {
        auto screenBounds = getScreenBounds().reduced(8);
        float contentStartY = screenBounds.getY() + headerHeight + lineHeight + 10;
        float viewHeight = screenBounds.getBottom() - contentStartY;
        
        if (selectedCategoryIndex >= 0 && selectedCategoryIndex < categories.size())
        {
            const auto& presetIndices = categories[selectedCategoryIndex].presetIndices;
            float contentHeight = presetIndices.size() * (lineHeight + 2);
            float thumbRatio = viewHeight / contentHeight;
            float thumbHeight = juce::jmax(20.0f, viewHeight * thumbRatio);
            float thumbTravel = viewHeight - thumbHeight;
            
            if (thumbTravel > 0)
            {
                float deltaY = e.position.y - scrollbarDragStartY;
                float scrollDelta = (deltaY / thumbTravel) * maxScrollOffset;
                scrollOffset = juce::jlimit(0.0f, maxScrollOffset, scrollbarDragStartOffset + scrollDelta);
                repaint();
            }
        }
    }
}

void TVPresetSelector::mouseUp(const juce::MouseEvent& /*e*/)
{
    isDraggingScrollbar = false;
    repaint();
}

void TVPresetSelector::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    auto screenBounds = getScreenBounds().reduced(8);
    if (screenBounds.contains(e.position))
    {
        if (currentView == ViewState::PresetList && maxScrollOffset > 0)
        {
            float scrollAmount = wheel.deltaY * 80.0f;  // More responsive scrolling
            scrollOffset = juce::jlimit(0.0f, maxScrollOffset, scrollOffset - scrollAmount);
            repaint();
        }
        else if (currentView == ViewState::CategoryMenu)
        {
            // Navigate categories with scroll wheel
            int delta = wheel.deltaY > 0 ? -1 : 1;
            int newHovered = hoveredItemIndex + delta;
            newHovered = juce::jlimit(0, categories.size() - 1, newHovered);
            if (newHovered != hoveredItemIndex)
            {
                hoveredItemIndex = newHovered;
                repaint();
            }
        }
    }
}

void TVPresetSelector::setPresets(const juce::Array<juce::File>& presetFiles)
{
    presets = presetFiles;
    organizePresetsByCategory();
    repaint();
}

void TVPresetSelector::setOnPresetSelected(std::function<void(const juce::File&)> callback)
{
    onPresetSelected = callback;
}

void TVPresetSelector::setOnClose(std::function<void()> callback)
{
    onClose = callback;
}

juce::String TVPresetSelector::getCategoryForPreset(const juce::String& presetName)
{
    juce::String lower = presetName.toLowerCase();
    
    // KEYS: Organs, pianos, harpsichords, etc.
    if (lower.contains("organ") || lower.contains("b3") || lower.contains("piano") || 
        lower.contains("grand") || lower.contains("keys") || lower.contains("harpsichord") ||
        lower.contains("honky") || lower.contains("gospel") || lower.contains("cathedral"))
        return "KEYS";
    
    // PADS: Atmospheric, evolving sounds
    if (lower.contains("pad") || lower.contains("atmosphere") || lower.contains("evolving") ||
        lower.contains("shimmer") || lower.contains("string") || lower.contains("ethereal") ||
        lower.contains("ambient") || lower.contains("choir"))
        return "PADS";
    
    // BASS: Sub bass, 808, bass sounds
    if (lower.contains("bass") || lower.contains("808") || lower.contains("sub"))
        return "BASS";
    
    // LEAD: Lead synths, supersaws
    if (lower.contains("lead") || lower.contains("supersaw") || lower.contains("mono"))
        return "LEAD";
    
    return "OTHER";
}

void TVPresetSelector::organizePresetsByCategory()
{
    categories.clear();
    
    // Define 5 categories: Keys, Pads, Bass, Lead, Other
    struct CatDef { juce::String name; juce::String icon; };
    std::vector<CatDef> categoryDefs = {
        { "KEYS", "[K]" },
        { "PADS", "[~]" },
        { "BASS", "[B]" },
        { "LEAD", "[L]" },
        { "OTHER", "[?]" }
    };
    
    for (auto& def : categoryDefs)
    {
        Category cat;
        cat.name = def.name;
        cat.icon = def.icon;
        categories.add(cat);
    }
    
    // Assign presets to categories
    for (int i = 0; i < presets.size(); ++i)
    {
        juce::String catName = getCategoryForPreset(presets[i].getFileNameWithoutExtension());
        for (auto& cat : categories)
        {
            if (cat.name == catName)
            {
                cat.presetIndices.add(i);
                break;
            }
        }
    }
    
    // Remove empty categories
    for (int i = categories.size() - 1; i >= 0; --i)
    {
        if (categories[i].presetIndices.isEmpty())
            categories.remove(i);
    }
}
