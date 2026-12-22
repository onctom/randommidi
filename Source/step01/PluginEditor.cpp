/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin editor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
RandomMidiAudioProcessorEditor::RandomMidiAudioProcessorEditor (RandomMidiAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    playStopButton.setClickingTogglesState (true);
    playStopButton.setColour (juce::TextButton::buttonOnColourId,
    juce::Colours::forestgreen);
    playStopButton.setToggleState (audioProcessor.manualPlay.load(),
    juce::dontSendNotification);
    playStopButton.setButtonText (playStopButton.getToggleState() ? "Stop" : "Start");

    playStopButton.onClick = [this]
    {
        bool isOn = playStopButton.getToggleState();
        audioProcessor.manualPlay.store (isOn);
        playStopButton.setButtonText (isOn ? "Stop" : "Start");
    };
    addAndMakeVisible (playStopButton);
    noteDisplayLabel.setText ("---", juce::dontSendNotification);
    noteDisplayLabel.setFont (juce::FontOptions (28.0f, juce::Font::bold));
    noteDisplayLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (noteDisplayLabel);
    setSize (240, 140);
    startTimerHz (30); // Rafraîchit l'affichage 30 fois par seconde
}
RandomMidiAudioProcessorEditor::~RandomMidiAudioProcessorEditor() { stopTimer(); }

//==============================================================================
void RandomMidiAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (getLookAndFeel().findColour (juce::ResizableWindow::backgroundColourId));
}

void RandomMidiAudioProcessorEditor::resized()
{
    // This is generally where you'll want to lay out the positions of any
    // subcomponents in your editor..
    auto area = getLocalBounds().reduced (20);
    playStopButton.setBounds (area.removeFromTop (40));
    area.removeFromTop (15);
    noteDisplayLabel.setBounds (area);
}

void RandomMidiAudioProcessorEditor::timerCallback()
{
    int note = audioProcessor.currentMidiNote.load();
    if (note >= 0)
    {
        juce::String noteName = juce::MidiMessage::getMidiNoteName (note, true, true, 3);
        noteDisplayLabel.setText (noteName + " (" + juce::String (note) + ")",
        juce::dontSendNotification);
    }
    else
    {
        noteDisplayLabel.setText ("---", juce::dontSendNotification);
    }
}