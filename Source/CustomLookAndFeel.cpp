#include "CustomLookAndFeel.h"
#include "BinaryData.h"

MoogLookAndFeel::MoogLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff0a0a0f));

    knobImage = juce::ImageCache::getFromMemory (BinaryData::knob_png, BinaryData::knob_pngSize);

    // Create a Typeface from the compiled-in font data, then construct a Font using FontOptions
    auto creepsterTypeface = juce::Typeface::createSystemTypefaceFor (BinaryData::creepster_ttf, BinaryData::creepster_ttfSize);
    creepsterFont = juce::Font (juce::FontOptions().withTypeface (creepsterTypeface).withHeight (32.0f));

}

void MoogLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos, float rotaryStartAngle, float rotaryEndAngle, juce::Slider& slider)
{
    auto centreX = x + width * 0.5f;
    auto centreY = y + height * 0.5f;
    auto radius = juce::jmin (width / 2, height / 2) - 2.0f;
    float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Compute destination rectangle for the knob image (square)
    float size = radius * 2.0f;
    juce::Rectangle<float> dest (centreX - size * 0.5f, centreY - size * 0.5f, size, size);

    // Note: drop shadow for the knob is applied via a DropShadowEffect on the component (set in the editor).
    // The LookAndFeel should only draw the knob image itself.

    // Prepare an affine transform: move to centre, rotate, move back
    juce::AffineTransform transform = juce::AffineTransform::translation (-knobImage.getWidth() * 0.5f, -knobImage.getHeight() * 0.5f)
                                          .scaled (dest.getWidth() / (float) knobImage.getWidth(), dest.getHeight() / (float) knobImage.getHeight())
                                          .rotated (angle)
                                          .translated (centreX, centreY);

    g.drawImageTransformed (knobImage, transform, false);
}

void MoogLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool isButtonDown, int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox& box)
{
    auto cornerSize = 5.0f;
    juce::Rectangle<int> boxBounds (0, 0, width, height);

    // Weathered background
    g.setColour (juce::Colour (0xff2a2530));
    g.fillRoundedRectangle (boxBounds.toFloat(), cornerSize);

    // Ghostly border
    g.setColour (box.hasKeyboardFocus (true) ? juce::Colour (0xff8744F2) : juce::Colour (0xff8744F2).withAlpha (0.4f));
    g.drawRoundedRectangle (boxBounds.toFloat().reduced (0.5f, 0.5f), cornerSize, 1.5f);

    // Arrow
    juce::Rectangle<int> arrowZone (width - 20, 0, 20, height);
    juce::Path path;
    path.startNewSubPath (arrowZone.getX() + 5.0f, arrowZone.getCentreY() - 2.0f);
    path.lineTo (arrowZone.getCentreX(), arrowZone.getCentreY() + 3.0f);
    path.lineTo (arrowZone.getRight() - 5.0f, arrowZone.getCentreY() - 2.0f);

    g.setColour (juce::Colour (0xff8744F2));
    g.strokePath (path, juce::PathStrokeType (2.0f));
}

juce::Font MoogLookAndFeel::getLabelFont (juce::Label& label)
{
    return creepsterFont;
}

// Centralized label drawing - draws optional glow behind the label text and then the text
void MoogLookAndFeel::drawLabel(juce::Graphics& g, juce::Label& label)
{
    auto bounds = label.getLocalBounds().toFloat();
    juce::String text = label.getText();
    auto justification = label.getJustificationType();

    // Early out if empty
    if (text.isEmpty())
    {
        return;
    }

    // Use the label's font and draw the text normally. Any glow should be applied via a DropShadowEffect
    // attached to the component (set in the editor) rather than drawn in the LookAndFeel.
    g.setFont (getLabelFont(label));
    juce::Colour mainColour = label.findColour (juce::Label::textColourId);
    g.setColour (mainColour);
    g.drawText (text, bounds.toNearestInt(), justification, true);
}
