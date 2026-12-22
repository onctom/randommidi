/*
  ==============================================================================

    This file contains the basic framework code for a JUCE plugin processor.

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
RandomMidiAudioProcessor::RandomMidiAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
{
}

RandomMidiAudioProcessor::~RandomMidiAudioProcessor()
{
}

//==============================================================================
const juce::String RandomMidiAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool RandomMidiAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool RandomMidiAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool RandomMidiAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double RandomMidiAudioProcessor::getTailLengthSeconds() const
{
    return 0.0;
}

int RandomMidiAudioProcessor::getNumPrograms()
{
    return 1;   // NB: some hosts don't cope very well if you tell them there are 0 programs,
                // so this should be at least 1, even if you're not really implementing programs.
}

int RandomMidiAudioProcessor::getCurrentProgram()
{
    return 0;
}

void RandomMidiAudioProcessor::setCurrentProgram (int index)
{
}

const juce::String RandomMidiAudioProcessor::getProgramName (int index)
{
    return {};
}

void RandomMidiAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
}

//==============================================================================
void RandomMidiAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Use this method as the place to do any pre-playback
    // initialisation that you need..
    
    currentSampleRate = sampleRate;
    samplesUntilNextNote = 0;
    lastPlayedNote = -1;    
    
}

void RandomMidiAudioProcessor::releaseResources()
{
    // When playback stops, you can use this as an opportunity to free up any
    // spare memory, etc.
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool RandomMidiAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    // This is the place where you check if the layout is supported.
    // In this template code we only support mono or stereo.
    // Some plugin hosts, such as certain GarageBand versions, will only
    // load plugins that support stereo bus layouts.
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    // This checks if the input layout matches the output layout
   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}
#endif

void RandomMidiAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    buffer.clear();
    midiMessages.clear();

    double bpm = 120.0;
    bool dawIsPlaying = false;

    if (auto* playHead = getPlayHead())
    {
        if (auto pos = playHead->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                bpm = *hostBpm;

            dawIsPlaying = pos->getIsPlaying();
        }
    }

    // Lecture active si le DAW tourne OU si le bouton manuel est enclenché
    const bool shouldPlay = dawIsPlaying || manualPlay.load();

    if (! shouldPlay)
    {
        if (lastPlayedNote >= 0)
        {
            midiMessages.addEvent (juce::MidiMessage::noteOff (1, lastPlayedNote), 0);
            lastPlayedNote = -1;
            currentMidiNote.store (-1); // Informe l'UI qu'aucune note ne joue
            samplesUntilNextNote = 0;
        }
        return;
    }

    const double secondsPerBeat = 60.0 / bpm;
    const int stepInSamples = static_cast<int> (currentSampleRate * secondsPerBeat * 0.5);
    const int numSamples = buffer.getNumSamples();
    int currentSample = 0;

    while (currentSample < numSamples)
    {
        if (samplesUntilNextNote <= 0)
        {
            if (lastPlayedNote >= 0)
                midiMessages.addEvent (juce::MidiMessage::noteOff (1, lastPlayedNote), currentSample);

            int randomIndex = random.nextInt (static_cast<int> (cMinorNotes.size()));
            int newNote = cMinorNotes[randomIndex];

            midiMessages.addEvent (juce::MidiMessage::noteOn (1, newNote, (juce::uint8) 100), currentSample);

            lastPlayedNote = newNote;
            currentMidiNote.store (newNote); // Publie la note pour l'éditeur
            samplesUntilNextNote = stepInSamples;
        }

        int samplesToAdvance = juce::jmin (samplesUntilNextNote, numSamples - currentSample);
        samplesUntilNextNote -= samplesToAdvance;
        currentSample += samplesToAdvance;
    }
}

//==============================================================================
bool RandomMidiAudioProcessor::hasEditor() const
{
    return true; // (change this to false if you choose to not supply an editor)
}

juce::AudioProcessorEditor* RandomMidiAudioProcessor::createEditor()
{
    return new RandomMidiAudioProcessorEditor (*this);
}

//==============================================================================
void RandomMidiAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    // You should use this method to store your parameters in the memory block.
    // You could do that either as raw data, or use the XML or ValueTree classes
    // as intermediaries to make it easy to save and load complex data.
}

void RandomMidiAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    // You should use this method to restore your parameters from this memory block,
    // whose contents will have been created by the getStateInformation() call.
}

//==============================================================================
// This creates new instances of the plugin..
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new RandomMidiAudioProcessor();
}
