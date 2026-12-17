#pragma once
#include "JuceHeader.h"

class MetronomePlayer : public juce::AudioIODeviceCallback
{
public:
    MetronomePlayer()
    {
    }

    ~MetronomePlayer()
    {
    }

    void startMetronome()
    {
        metronomeState = MetronomeState::Started;
    }

    void stopMetronome()
    {
        metronomeState = MetronomeState::Stopped;
    }

    void setMetronomeBpm(double bpm) {
        metronome.setBpm(bpm);
    }

    //==============================================================================
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override
    {
        metronome.prepareToPlay(device->getCurrentBufferSizeSamples(), device->getCurrentSampleRate());
    }

    void audioDeviceStopped() override
    {
        metronome.reset();
    }

    void audioDeviceIOCallback(const float** inputChannelData, int numInputChannels,
                               float** outputChannelData, int numOutputChannels,
                               int numSamples) override
    {
        juce::AudioSampleBuffer outputAudio(outputChannelData, 2, numSamples);

        if (metronomeState == MetronomeState::Started)
        {
            metronome.getNextAudioBlock(juce::AudioSourceChannelInfo(outputAudio));
        }
        else
        {
            for (int i = 0; i < numOutputChannels; ++i)
                if (outputChannelData[i] != nullptr)
                    juce::FloatVectorOperations::clear(outputChannelData[i], numSamples);
            metronome.reset();
        }
    }

private:
    enum class MetronomeState
    {
        Started,
        Stopped
    };

    MetronomeState metronomeState { MetronomeState::Stopped };

    Metronome metronome {};
};
