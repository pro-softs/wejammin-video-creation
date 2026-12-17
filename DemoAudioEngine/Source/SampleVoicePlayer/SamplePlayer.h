/*
  ==============================================================================

    Metronome.h
    Author:  pro

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>
#include "../WeJamminProcessor.h"

class SamplePlayer
{
public:
    SamplePlayer();

    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill);
    void reset();
    void prepareToPlay(int samplesPerBlock, double sampleRate);
    WeJamminProcessor *weJamminProcessor;

private:
    double sampleRate { 0 };

    juce::AudioFormatManager formatManager;
    std::unique_ptr <juce::AudioFormatReaderSource> playerSamplePtr { nullptr };
};
