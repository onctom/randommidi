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
    RandomMidiAudioProcessorEditor (RandomMidiAudioProcessor&);
    ~RandomMidiAudioProcessorEditor() override;

    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    RandomMidiAudioProcessor& audioProcessor;

    juce::TextButton playStopButton { "Start" };
    juce::Label noteDisplayLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RandomMidiAudioProcessorEditor)
};
