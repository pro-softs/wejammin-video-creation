/*
  ==============================================================================

    CircularBuffer.h
    Created: 2 Jan 2020 1:17:52pm
    Author:  Leonardo Foletto

  ==============================================================================
*/

#pragma once
#include "JuceHeader.h"

class Delay {
public:
    void processDelay(juce::dsp::ProcessContextReplacing<float> &context, float fb, float spread, float delaytime, float drywet);
    void initParameters(float fb, float spread, float delaytime, float drywet, int sr, int samplesperblock, int maxdel);
    
private:
    juce::AudioBuffer<float> delayBuffer;
    
    int writePosition { 0 };
    int sampleRate { 44100 };
    int maxDel { 5 };
    
    void writeDelayBuffer(const float* data, int numSamples, int channel, float drywet);
    void readDelayBuffer(const float* channelInputData,
                         float* channelOutputData,
                         int b,
                         int channel,
                         float dt,
                         float drywet,
                         float spread);
    void delayFeedback(int channel, int b, float fb, float spread, float dt);
    
    double m_delayTime;
    double m_feedback;
    double m_spread;
    double m_drywet;
    
};



