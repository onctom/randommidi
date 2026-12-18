/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
*/
class RandomMidiAudioProcessor  : public juce::AudioProcessor
{
public:
    //==============================================================================
    RandomMidiAudioProcessor();
    ~RandomMidiAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

   #ifndef JucePlugin_PreferredChannelConfigurations
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
   #endif

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;
    //==============================================================================

    // ===== ajouté pour le lien avec le PluginEditor ==============================

    // État du bouton manuel (true = actif même si le DAW est à l'arrêt)
    std::atomic<bool> manualPlay { false };
    // Numéro de la note MIDI jouée (-1 = aucune note)
    std::atomic<int> currentMidiNote { -1 };    

private:
    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RandomMidiAudioProcessor)
    
     // Gamme de Do mineur naturel sur 2 octaves (C3 = 48 à C5 = 72)
    const std::vector<int> cMinorNotes = {
        48, 50, 51, 53, 55, 56, 58,
        60, 62, 63, 65, 67, 68, 70, 72
    };

    juce::Random random;
    double currentSampleRate = 44100.0;
    int samplesUntilNextNote = 0;
    int lastPlayedNote = -1;
   
    
};
