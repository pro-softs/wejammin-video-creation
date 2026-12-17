#pragma once
#include "JuceHeader.h"
#include "SamplePlayer.h"

class SampleVoicePlayer : public juce::AudioIODeviceCallback
{
public:
    SampleVoicePlayer()
    {
    }

    ~SampleVoicePlayer()
    {
    }

    void startPlayer()
    {
        player.reset();
        playerState = SampleVoicePlayerState::Started;
    }

    void stopPlayer()
    {
        playerState = SampleVoicePlayerState::Stopped;
    }

    //==============================================================================
    void audioDeviceAboutToStart(juce::AudioIODevice* device) override
    {
        player.prepareToPlay(device->getCurrentBufferSizeSamples(), device->getCurrentSampleRate());
    }

    void audioDeviceStopped() override
    {
        player.reset();
    }

    void audioDeviceIOCallback(const float** inputChannelData, int numInputChannels,
                               float** outputChannelData, int numOutputChannels,
                               int numSamples) override
    {
        juce::AudioSampleBuffer outputAudio(outputChannelData, 2, numSamples);

        if (playerState == SampleVoicePlayerState::Started)
        {
            player.getNextAudioBlock(juce::AudioSourceChannelInfo(outputAudio));
        }
        else
        {
            for (int i = 0; i < numOutputChannels; ++i)
                if (outputChannelData[i] != nullptr)
                    juce::FloatVectorOperations::clear(outputChannelData[i], numSamples);
            player.reset();
        }
    }

    WeJamminProcessor* getProcessor() const {
        return player.weJamminProcessor;
    }

private:
    enum class SampleVoicePlayerState
    {
        Started,
        Stopped
    };

    SamplePlayer player;
    SampleVoicePlayerState playerState { SampleVoicePlayerState::Stopped };
};
