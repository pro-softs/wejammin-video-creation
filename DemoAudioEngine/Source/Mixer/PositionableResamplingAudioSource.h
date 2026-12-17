#include "JuceHeader.h"
#include "../WeJamminProcessor.h"


//==============================================================================
/**
    A type of AudioSource that takes an input source and changes its sample rate.

    @see AudioSource
*/
class PositionableResamplingAudioSource  : public juce::PositionableAudioSource
{
public:
    //==============================================================================
    /** Creates a ResamplingAudioSource for a given input source.

        @param inputSource              the input source to read from
        @param deleteInputWhenDeleted   if true, the input source will be deleted when
                                        this object is deleted
    */
    PositionableResamplingAudioSource (juce::PositionableAudioSource* const inputSource,
                                       const bool deleteInputWhenDeleted);

    /** Destructor. */
    ~PositionableResamplingAudioSource();

    /** Toggles loop-mode.

        If set to true, it will continuously loop the input source. If false,
        it will just emit silence after the source has finished.

        @see isLooping
    */
    void setLooping (const bool shouldLoop) throw();

    /** Returns whether loop-mode is turned on or not. */
    bool isLooping() const;

    //==============================================================================
    /** Implementation of the AudioSource method. */
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate);

    /** Implementation of the AudioSource method. */
    void releaseResources();

    /** Implementation of the AudioSource method. */
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill);

    //==============================================================================
    /** Implements the PositionableAudioSource method. */
    void setNextReadPosition (juce::int64 newPosition);

    /** Implements the PositionableAudioSource method. */
    juce::int64 getNextReadPosition() const;

    /** Implements the PositionableAudioSource method. */
    juce::int64 getTotalLength() const;

    //==============================================================================
    juce_UseDebuggingNewOperator

private:
    PositionableAudioSource* const input;

    const bool deleteInputWhenDeleted;
    int volatile nextPlayPos;
    bool volatile looping;

    PositionableResamplingAudioSource (const PositionableResamplingAudioSource&);
    const PositionableResamplingAudioSource& operator= (const PositionableResamplingAudioSource&);
};