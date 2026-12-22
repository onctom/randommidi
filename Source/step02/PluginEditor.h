/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

//==============================================================================
/**
*/
class RandomMidiAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit RandomMidiAudioProcessorEditor (RandomMidiAudioProcessor&);
    ~RandomMidiAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    class RackButton;
    class LedDisplay;

    void timerCallback() override;

    RandomMidiAudioProcessor& audioProcessor;
    juce::Image skinImage;

    std::unique_ptr<RackButton> playStopButton;
    std::unique_ptr<LedDisplay> noteDisplay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RandomMidiAudioProcessorEditor)
};
