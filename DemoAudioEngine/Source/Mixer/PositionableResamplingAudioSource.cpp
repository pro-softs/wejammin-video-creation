#include "PositionableResamplingAudioSource.h"

//==============================================================================
PositionableResamplingAudioSource::PositionableResamplingAudioSource (juce::PositionableAudioSource* const inputSource,
                                                                      const bool deleteInputWhenDeleted_)
    : input (inputSource),
      deleteInputWhenDeleted (deleteInputWhenDeleted_),
      looping (false),
      nextPlayPos(0)
{
    jassert (input != nullptr);
}

PositionableResamplingAudioSource::~PositionableResamplingAudioSource()
{
    if (deleteInputWhenDeleted)
        delete input;
}

//==============================================================================
void PositionableResamplingAudioSource::setLooping (const bool shouldLoop) noexcept
{
    looping = shouldLoop;
}

bool PositionableResamplingAudioSource::isLooping() const
{
    return input ? input->isLooping () : looping;
}

//==============================================================================
void PositionableResamplingAudioSource::setNextReadPosition (juce::int64 newPosition)
{
    nextPlayPos = (int) (newPosition);

    input->setNextReadPosition (newPosition);
}

juce::int64 PositionableResamplingAudioSource::getNextReadPosition() const
{
    return (looping) ? (nextPlayPos % (int) (input->getTotalLength ()))
                     : nextPlayPos;
}

juce::int64 PositionableResamplingAudioSource::getTotalLength() const
{
    return (int) (input->getTotalLength ());
}


//==============================================================================
void PositionableResamplingAudioSource::prepareToPlay (int samplesPerBlockExpected,
                                                       double sampleRate)
{
    input->prepareToPlay (samplesPerBlockExpected, sampleRate);
}

void PositionableResamplingAudioSource::releaseResources()
{
    input->releaseResources();
}

void PositionableResamplingAudioSource::getNextAudioBlock (const juce::AudioSourceChannelInfo& info)
{
    input->getNextAudioBlock (info);
}