#include "include/Delay.h"

/*
  ==============================================================================

    CircularBuffer.cpp
    Created: 2 Jan 2020 5:26:42pm

  ==============================================================================
*/


void addFrom (float* dest,
              const float* source,
              int destStartSample,
              int numSamples) noexcept {
    if (numSamples > 0) {
        auto* d = dest + destStartSample;
        juce::FloatVectorOperations::add(d, source, numSamples);
    }
}

void Delay::writeDelayBuffer(const float* data, int numSamples, int channel, float drywet)
{
    float gain = m_drywet;

    const int b = numSamples;
    const int d = delayBuffer.getNumSamples();

    if (d > b + writePosition)
    {
        delayBuffer.copyFromWithRamp(channel, writePosition, data, b, gain, gain);
    }
    else
    {
        const int remaining_data = d - writePosition;
        delayBuffer.copyFromWithRamp(channel, writePosition, data, remaining_data, gain, gain);
        delayBuffer.copyFromWithRamp(channel, 0, data, b - remaining_data, gain, gain);

    }
};

void Delay::readDelayBuffer(const float* channelInputData,
                            float* channelOutputData,
                            int b,
                            int channel,
                            float dt,
                            float drywet,
                            float spread)
{
    auto delt = m_delayTime;  // in millis
    auto spr = m_spread;
    auto gain = m_drywet;
    auto gainDry = 1 - gain;
    
    if (gain != drywet)
    {
        gain = drywet;
        m_drywet = gain;
    }

    if (spread != spr) m_spread = spread;
    
    if (channel & (1<<0)) spread *= -1;
    
    const int d = delayBuffer.getNumSamples();

    int temp = static_cast<int>(d + writePosition - (sampleRate * (delt + spr) / 1000));
    const int readPosition = temp >= d ? temp -= d : temp;
    const float* delay_data = delayBuffer.getReadPointer(channel);
    float increment;
    
    if (delt != dt)
    {
        increment = (dt - delt) / b;
    }

    if (gainDry == float())
        juce::FloatVectorOperations::clear(channelOutputData, b);
    else
        juce::FloatVectorOperations::multiply(channelOutputData, channelInputData, gainDry, b);

    if (d > b + readPosition)
    {
        addFrom(channelOutputData, delay_data + readPosition, 0, b);
        
        for (int n = 0; n != b; n ++)
        {
            int readTemp = static_cast<int>(d + writePosition - (sampleRate * (delt + spr) / 1000));
            const int readPosition = readTemp >= d ? readTemp -= d : readTemp;
            channelOutputData[n] +=  delay_data[readPosition + n];
            delt += increment;
        }
    }
    else
    {
        const int remaining_data = d - readPosition;
        for (int n = 0; n != b; n ++)
        {
            int readTemp = static_cast<int>(d + writePosition - (sampleRate * (delt + spr) / 1000));
            const int readPosition = readTemp >= d ? readTemp -= d : readTemp;
            if (n < remaining_data)
            {
                channelOutputData[n] +=  delay_data[readPosition + n];
            }
            if ( remaining_data <= n && n < b)
            {
                channelOutputData[n] +=  delay_data[n];
            }

            delt += increment;
        }
    }
    
    m_delayTime = delt;
};

void Delay::delayFeedback(int channel, int b, float fb, float spread, float dt)
{
    auto gain = m_feedback;
    
    if (fb != gain) m_feedback = fb;

    const int d = delayBuffer.getNumSamples();

    const float* delay_data = delayBuffer.getReadPointer(channel);

    auto delt = m_delayTime;  // in millis
    auto spr = m_spread;

    if (channel & (1<<0)) spread *= -1;
    
    int readTemp = static_cast<int>(d + writePosition - (sampleRate * (delt + spr) / 1000));
    const int readPosition = readTemp >= d ? readTemp -= d : readTemp;

    if (d > b + writePosition)
    {
        delayBuffer.addFromWithRamp(channel, writePosition, delay_data + readPosition, b, gain, gain);
    }
    else
    {
        const int remaining_data = d - writePosition;

        delayBuffer.addFromWithRamp(channel, remaining_data, delay_data, remaining_data, gain, gain);
        delayBuffer.addFromWithRamp(channel, 0, delay_data + readPosition, b - remaining_data, gain, gain);
    }
    
    m_delayTime = delt;
};

void Delay::initParameters(float fb, float spread, float delaytime, float drywet, int sr, int samplesPerBlock, int maxDel)
{
    const int delayBSize = sampleRate * maxDel + samplesPerBlock;
    delayBuffer.setSize(2, delayBSize);
    delayBuffer.clear();


    if (fb != m_feedback) m_feedback = fb;

    if (spread != m_spread) m_spread = spread;

    if (delaytime != m_delayTime) m_delayTime = delaytime;

    if (drywet != m_drywet) m_drywet = drywet;

    if (sampleRate != sr) sampleRate = sr;
};

void Delay::processDelay(juce::dsp::ProcessContextReplacing<float> &context, float fb, float spread, float delaytime, float drywet)
{
    auto const &inputBlock = context.getInputBlock();
    auto &outputBlock = context.getOutputBlock();

    const int total_num_channels = inputBlock.getNumChannels();
    const int bufferLength = inputBlock.getNumSamples();

    const int delayLength = delayBuffer.getNumSamples();

    for (int channel = 0; channel < total_num_channels; ++channel)
    {
        auto const *channelInputData = inputBlock.getChannelPointer(channel);
        auto *channelOutputData = outputBlock.getChannelPointer(channel);

        writeDelayBuffer(channelInputData, total_num_channels, channel, drywet);
        readDelayBuffer(channelInputData, channelOutputData, bufferLength,
                        channel, delaytime, drywet, spread);
        delayFeedback(channel, total_num_channels, fb, spread, delaytime);

    }

    writePosition += bufferLength;
    if (writePosition >= delayLength)
    {
        writePosition -= delayLength;
    }
};
