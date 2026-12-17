/*
  ==============================================================================

    Metronome.h
    Author:  pro

  ==============================================================================
*/

#pragma once

#include <JuceHeader.h>

class Metronome
{
public:
    Metronome();

    void getNextAudioBlock(const juce::AudioSourceChannelInfo& bufferToFill);
    void reset();
    void prepareToPlay(int samplesPerBlock, double sampleRate);
    void setBpm(double bpmParam);

private:

    int totalSamples { 0 };
    double sampleRate { 0 };
    int interval { 0 };
    double bpm { 120.0 };
    int samplesRemaining { 0 };

    juce::AudioFormatManager formatManager;
    std::unique_ptr <juce::AudioFormatReaderSource> metronomeSamplePtr { nullptr };

};
