/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "RandomMidiAssets.h"

namespace
{
// The skin image is 512 x 2048. The UI is laid out in these source-image
// coordinates and scaled to the editor bounds in resized().
constexpr float skinWidth  = 512.0f;
constexpr float skinHeight = 2048.0f;

// Regions measured on Assets/module_2u.jpeg.
const juce::Rectangle<float> buttonSourceArea { 177.0f, 1572.0f, 156.0f, 156.0f };
const juce::Rectangle<float> displaySourceArea { 112.0f, 952.0f, 288.0f, 140.0f };
}

//==============================================================================
class RandomMidiAudioProcessorEditor::RackButton : public juce::Button
{
public:
    RackButton() : juce::Button ("Start / Stop")
    {
        setClickingTogglesState (true);
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void paintButton (juce::Graphics& g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto area = getLocalBounds().toFloat().reduced (1.0f);

        if (getToggleState())
        {
            g.setColour (juce::Colour (0xffff5a36).withAlpha (0.18f));
            g.fillEllipse (area);

            g.setColour (juce::Colour (0xffff5a36).withAlpha (0.75f));
            g.drawEllipse (area.reduced (1.5f), 1.5f);
        }

        if (shouldDrawButtonAsDown)
        {
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.fillEllipse (area);
        }
        else if (shouldDrawButtonAsHighlighted)
        {
            g.setColour (juce::Colours::white.withAlpha (0.14f));
            g.fillEllipse (area);
        }
    }
};

//==============================================================================
class RandomMidiAudioProcessorEditor::LedDisplay : public juce::Component
{
public:
    LedDisplay()
    {
        setInterceptsMouseClicks (false, false);
    }

    void setText (const juce::String& newText)
    {
        if (text != newText)
        {
            text = newText;
            repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto window = getLocalBounds().toFloat();

        // Hide the static 0.0.0. that is part of the skin image.
        g.setColour (juce::Colour (0xff180b0a));
        g.fillRoundedRectangle (window, window.getHeight() * 0.08f);

        const float horizontalMargin = window.getWidth() * 0.07f;
        const float gap = window.getWidth() * 0.04f;
        const float digitWidth = (window.getWidth() - 2.0f * horizontalMargin - 2.0f * gap) / 3.0f;
        const float digitHeight = window.getHeight() * 0.78f;
        const float top = window.getY() + (window.getHeight() - digitHeight) * 0.5f;

        for (int i = 0; i < 3; ++i)
        {
            const auto digitBounds = juce::Rectangle<float> (
                window.getX() + horizontalMargin + i * (digitWidth + gap),
                top,
                digitWidth,
                digitHeight);

            drawDigit (g, digitBounds, text[i]);
        }
    }

private:
    static void drawDigit (juce::Graphics& g, juce::Rectangle<float> bounds, juce::juce_wchar character)
    {
        // Segment order: a (top), b (upper right), c (lower right),
        // d (bottom), e (lower left), f (upper left), g (middle).
        bool segments[7] = {};

        switch (character)
        {
            case '0': segments[0] = segments[1] = segments[2] = segments[3] = segments[4] = segments[5] = true; break;
            case '1': segments[1] = segments[2] = true; break;
            case '2': segments[0] = segments[1] = segments[3] = segments[4] = segments[6] = true; break;
            case '3': segments[0] = segments[1] = segments[2] = segments[3] = segments[6] = true; break;
            case '4': segments[1] = segments[2] = segments[5] = segments[6] = true; break;
            case '5': segments[0] = segments[2] = segments[3] = segments[5] = segments[6] = true; break;
            case '6': segments[0] = segments[2] = segments[3] = segments[4] = segments[5] = segments[6] = true; break;
            case '7': segments[0] = segments[1] = segments[2] = true; break;
            case '8': for (auto& segment : segments) segment = true; break;
            case '9': segments[0] = segments[1] = segments[2] = segments[3] = segments[5] = segments[6] = true; break;
            case '-': segments[6] = true; break;
            default: break;
        }

        const float w = bounds.getWidth();
        const float h = bounds.getHeight();
        const float x = bounds.getX();
        const float y = bounds.getY();
        const float thickness = juce::jmin (w, h) * 0.15f;
        const float hInset = thickness * 0.7f;
        const float vTop = y + thickness * 0.7f;
        const float vHeight = h * 0.5f - thickness * 1.0f;
        const float vBottom = y + h * 0.5f + thickness * 0.3f;

        const juce::Rectangle<float> segmentArea[7] = {
            { x + hInset, y, w - 2.0f * hInset, thickness },                                     // a
            { x + w - thickness, vTop, thickness, vHeight },                                     // b
            { x + w - thickness, vBottom, thickness, vHeight },                                  // c
            { x + hInset, y + h - thickness, w - 2.0f * hInset, thickness },                     // d
            { x, vBottom, thickness, vHeight },                                                  // e
            { x, vTop, thickness, vHeight },                                                     // f
            { x + hInset, y + h * 0.5f - thickness * 0.5f, w - 2.0f * hInset, thickness }         // g
        };

        const float corner = thickness * 0.4f;
        const juce::Colour litColour (0xffff4a2a);
        const juce::Colour glowColour (0xffff4a2a);
        const juce::Colour unlitColour (0xff2c0a08);

        for (int i = 0; i < 7; ++i)
        {
            if (segments[i])
            {
                g.setColour (glowColour.withAlpha (0.28f));
                g.fillRoundedRectangle (segmentArea[i].expanded (thickness * 0.35f), corner + 1.0f);

                g.setColour (litColour);
                g.fillRoundedRectangle (segmentArea[i], corner);
            }
            else
            {
                g.setColour (unlitColour);
                g.fillRoundedRectangle (segmentArea[i], corner);
            }
        }
    }

    juce::String text { "---" };
};

//==============================================================================
RandomMidiAudioProcessorEditor::RandomMidiAudioProcessorEditor (RandomMidiAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    skinImage = juce::ImageCache::getFromMemory (RandomMidiAssets::module_2u_jpeg,
                                                RandomMidiAssets::module_2u_jpegSize);
    jassert (skinImage.isValid());

    playStopButton = std::make_unique<RackButton>();
    playStopButton->setToggleState (audioProcessor.manualPlay.load(), juce::dontSendNotification);
    playStopButton->onClick = [this]
    {
        audioProcessor.manualPlay.store (playStopButton->getToggleState());
    };
    addAndMakeVisible (*playStopButton);

    noteDisplay = std::make_unique<LedDisplay>();
    addAndMakeVisible (*noteDisplay);

    setSize (180, 720);
    startTimerHz (30);
}

RandomMidiAudioProcessorEditor::~RandomMidiAudioProcessorEditor()
{
    stopTimer();
}

//==============================================================================
void RandomMidiAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black);

    if (skinImage.isValid())
        g.drawImage (skinImage, getLocalBounds().toFloat(), juce::RectanglePlacement::stretchToFit);
}

void RandomMidiAudioProcessorEditor::resized()
{
    const auto mapToComponent = [this] (juce::Rectangle<float> sourceArea)
    {
        const float scaleX = static_cast<float> (getWidth()) / skinWidth;
        const float scaleY = static_cast<float> (getHeight()) / skinHeight;

        return juce::Rectangle<int> (
            juce::roundToInt (sourceArea.getX() * scaleX),
            juce::roundToInt (sourceArea.getY() * scaleY),
            juce::roundToInt (sourceArea.getWidth() * scaleX),
            juce::roundToInt (sourceArea.getHeight() * scaleY));
    };

    playStopButton->setBounds (mapToComponent (buttonSourceArea));
    noteDisplay->setBounds (mapToComponent (displaySourceArea));
}

void RandomMidiAudioProcessorEditor::timerCallback()
{
    const int note = audioProcessor.currentMidiNote.load();

    if (note >= 0)
        noteDisplay->setText (juce::String (note).paddedLeft ('0', 3));
    else
        noteDisplay->setText ("---");
}
