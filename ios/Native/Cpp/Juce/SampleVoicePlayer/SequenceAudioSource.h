#include "JuceHeader.h"
#include "PositionableResamplingAudioSource.h"
#include "../WeJamminProcessor.h"

//==============================================================================
/**
    An PositionableAudioSource that mixes together the output of a set of other
    PositionableAudioSources.

    Input sources can be added and removed while the mixer is running as long as their
    prepareToPlay() and releaseResources() methods are called before and after adding
    them to the mixer.
*/
class JUCE_API  SequenceAudioSource  : public juce::PositionableAudioSource
{
public:

    enum {
        BEAT = 0,
        VOICE
    };
    //==============================================================================
    /** Creates a SequenceAudioSource. */
    SequenceAudioSource();

    /** Destructor. */
    ~SequenceAudioSource();

    //==============================================================================
    /** Structure used to hold audio events in the sequence.

        These structures act as 'handles' on the events as they are moved about in
        the list, and make it quick to find in the whole sequence

        @see SequenceAudioSource::getEventPointer
    */
    class AudioEventHolder
    {
    public:
        //==============================================================================
        /** Destructor. */
        ~AudioEventHolder ();

        WeJamminProcessor* processor;

        /** The source reader we can delete, and refers to real one */
        juce::AudioFormatReader* sourceReader;

        /** This is the source we will stream */
        juce::AudioFormatReaderSource* playerSource;

        /** This is the internal buffer, used for display */
        juce::AudioSampleBuffer* audioBuffer;

        /** Offset in samples where this event occurs in local track*/
        int startOffset;

        /** Offset in samples where this event occurs in multitrack */
        int trackOffset;

        /** Offset in samples where this event ends */
        int numSamples;

        int sampleRate;

        int trackType;

        /** Resampling ratio, in case you need the sample at a different pitch */
        double resampleRatio;

        //==============================================================================
        juce_UseDebuggingNewOperator

    private:
        friend class SequenceAudioSource;
        AudioEventHolder (juce::AudioFormatReader* const sourceReader,
                          const int startOffset,
                          const int trackOffset,
                          const int numSamples,
                          const int sampleRate,
                          const double resampleRatio = 1.0,
                          const int trackType = VOICE,
                          const bool deleteWhenRemoved = true);
    };

    //==============================================================================
    /** Adds an audio event to the sequence.

        If the mixer is running you'll need to make sure that the input source
        is ready to play by calling its prepareToPlay() method before adding it.
        If the mixer is stopped, then its input sources will be automatically
        prepared when the mixer's prepareToPlay() method is called.

        @param newInput             the source to add to the mixer
        @param deleteWhenRemoved    if true, then this source will be deleted when
                                    the mixer is deleted or when removeAllInputs() is
                                    called (unless the source is previously removed
                                    with the removeInputSource method)
    */
    int addAudioEvent (juce::AudioFormatReader* const sourceReader,
                       const int startOffset,
                       const int numSamples,
                       const int sampleRate,
                       const double resampleRatio = 1.0,
                       const float bpm = 120,
                       const int trackType = VOICE,
                       const bool deleteWhenRemoved = true);

    int updateAudioEvent(const int index, int startOffset, int numSamples);
    void sortAudioTracks();

    /** Removes an input source.

        If the mixer is running, this will remove the source but not call its
        releaseResources() method, so the caller might want to do this manually.

        @param input            the source to remove
        @param deleteSource     whether to delete this source after it's been removed
    */
    void removeAudioEvent (const int index);

    /** Returns the number of events in the sequence. */
    int getNumEvents() const;

    /** Returns a pointer to one of the events. */
    AudioEventHolder* getEventPointer (const int index) const;

    /** Returns the index of an event. */
    int getIndexOf (AudioEventHolder* const event) const;

    /** Returns the index of the first event on or after the given timestamp.

        If the time is beyond the end of the sequence, this will return the
        number of events.

        TODO - should we use samples instead of seconds ?
    */
    int getNextIndexAtTime (const double timeStamp) const;

    /** Clears the sequence. */
    void clear();

    //==============================================================================
    /** Returns the time in samples of the first event in the sequence.

        @see getEndTime
    */
    int getStartTime() const;

    /** Returns the time in samples of the last event in the sequence.

        @see getStartTime
    */
    int getEndTime() const;

    /** Returns the time in samples of the event and its duration at a given index.

        If the index is out-of-range, this will return 0 for both references
    */
    void getEventTimeAndLength (const int index,
                                int& sampleOffset,
                                int& sampleDuration) const;

    //==============================================================================
    /** Implementation of the AudioSource method.

        This will call prepareToPlay() on all its input sources.
    */
    void prepareToPlay (int samplesPerBlockExpected, double sampleRate);

    /** Implementation of the AudioSource method.

        This will call releaseResources() on all its input sources.
    */
    void releaseResources();

    /** Implementation of the AudioSource method. */
    void getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill);

    //==============================================================================
    /** Tells the stream to move to a new position.

        Calling this indicates that the next call to AudioSource::getNextAudioBlock()
        should return samples from this position.

        Note that this may be called on a different thread to getNextAudioBlock(),
        so the subclass should make sure it's synchronised.
    */
    void setNextReadPosition (juce::int64 newPosition);

    /** Returns the position from which the next block will be returned.

        @see setNextReadPosition
    */
    juce::int64 getNextReadPosition() const;

    /** Returns the total length of the stream (in samples). */
    juce::int64 getTotalLength() const;

    /** Returns true if this source is actually playing in a loop. */
    bool isLooping() const;

    void setSoloedIndex(int index);
    void removeAll();

    //==============================================================================
    juce_UseDebuggingNewOperator

    /** @internal */
    static int compareElements (const SequenceAudioSource::AudioEventHolder* const first,
                                const SequenceAudioSource::AudioEventHolder* const second) throw();

private:
    //==============================================================================
    juce::OwnedArray <AudioEventHolder> list;
    juce::CriticalSection lock;

    int bufferSizeExpected;
    int currentPlayingPosition;
    juce::Array<int> currentPlayingPart;
    bool isPlayingLoop;
    juce::AudioBuffer<float> tempBuffer;
    int soloedIndex = -1;

    int finMaxIndexFromCurrentEvents();
    int samplesToNextEvent (const int currentPosition);
    void updatePlayingEvent (const int newPosition);
    void sort();

    void mixCurrentLayers (const juce::AudioSourceChannelInfo& info, int numSamples, int startOffset);

    SequenceAudioSource (const SequenceAudioSource&);
    const SequenceAudioSource& operator= (const SequenceAudioSource&);
};