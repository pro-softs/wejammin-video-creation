#include "SequenceAudioSource.h"

//==============================================================================
SequenceAudioSource::SequenceAudioSource()
        : bufferSizeExpected (0),
          currentPlayingPosition (0),
          currentPlayingPart (),
          isPlayingLoop (false)
{
}

SequenceAudioSource::~SequenceAudioSource()
{
    clear();
}

//==============================================================================
int SequenceAudioSource::addAudioEvent (juce::AudioFormatReader* const sourceReader,
                                        const int startOffset,
                                        const int numSamples,
                                        const int sampleRate,
                                        const double resampleRatio,
                                        const float bpm,
                                        const int trackType,
                                        const bool deleteWhenRemoved)
{
    if (sourceReader != nullptr)
    {
        lock.enter();
        double localRate = sampleRate;
        int localBufferSize = bufferSizeExpected;
        lock.exit();

        auto* const newOne = new AudioEventHolder (sourceReader,
                                                   startOffset,
                                                   startOffset,
                                                   numSamples,
                                                   localRate,
                                                   resampleRatio,
                                                   trackType,
                                                   deleteWhenRemoved);

        if (localRate != 0.0) {
            float leftMax, leftMin, rightMax, rightMin;
            sourceReader->readMaxLevels(0, sourceReader->lengthInSamples, leftMin, leftMax,rightMin, rightMax);

            float max = leftMax;
            if(abs(juce::Decibels::gainToDecibels(leftMax)) < abs(juce::Decibels::gainToDecibels(rightMax)))
                max = rightMax;

            newOne->processor->setRateAndBufferSizeDetails(localRate,
                                                         localBufferSize);
            newOne->processor->prepareToPlay(localRate, localBufferSize);

            float gainDB;
            if(trackType == BEAT) gainDB = float (-20 - (int) juce::Decibels::gainToDecibels(max));
            else gainDB = float (-6 - (int) juce::Decibels::gainToDecibels(max));

            newOne->processor->setCurrentGainTrack(juce::Decibels::decibelsToGain(gainDB));

            if(trackType == BEAT)
            {
                newOne->processor->setMaxGainDb( gainDB + 5);
                newOne->processor->disableAll();
            }
            else {
                newOne->processor->setMaxGainDb(gainDB + 6);

                newOne->processor->changeFilterParam(1, 0, "", juce::Decibels::gainToDecibels(max) - 15);
                newOne->processor->changeFilterParam(4, 3, "", bpm);
            }
        }

        const juce::ScopedLock sl (lock);

        int i;

        for (i = list.size(); --i >= 0;)
            if (list.getUnchecked(i)->startOffset <= startOffset)
                break;

        list.insert (i + 1, newOne);

        return i + 1;
    }

    return 0;
}

int SequenceAudioSource::updateAudioEvent (const int index, int startOffset, int numSamples) {
    if (index >= 0 && index < list.size()) {
        const juce::ScopedLock sl(lock);

        AudioEventHolder *const oldOne = list.getUnchecked(index);
        if (oldOne != nullptr) {
            oldOne->startOffset = startOffset;
            oldOne->numSamples = numSamples;
//
//            for(int i = list.size(); --i >= 0;) {
//                if(list.getUnchecked(i)->startOffset < startOffset) {
//                    list.swap(index, i);
//                    return i;
//                }
//            }

            return index;
        } else return index;
    }

    return index;
}

class MyArraySorter
{
public:
    static int compareElements(SequenceAudioSource::AudioEventHolder *a, SequenceAudioSource::AudioEventHolder *b)
    {
        if (a->startOffset < b->startOffset)
            return -1;
        else if (a->startOffset > b->startOffset)
            return 1;
        else
            return 0;
    }
};

void SequenceAudioSource::sortAudioTracks()
{
    MyArraySorter sorter;
    list.sort(sorter);
}

void SequenceAudioSource::removeAudioEvent (const int index)
{
    if (index >= 0 && index < list.size())
    {
        const juce::ScopedLock sl (lock);

        AudioEventHolder* const oldOne = list.getUnchecked (index);
        if (oldOne != nullptr) {
            if(oldOne->processor != nullptr)
            {
                oldOne->processor->releaseResources();
            }
            oldOne->playerSource->releaseResources ();
        }

        list.remove (index);
        for(int i = list.size() - 1; i >= 0; --i) list.getUnchecked(i)->startOffset = 0.0f;
        currentPlayingPart.clear();
    }
}

void SequenceAudioSource::removeAll() {
    for(int i = list.size() - 1; i >= 0; --i) removeAudioEvent(i);
}

void SequenceAudioSource::clear()
{
    lock.enter();
    list.clear();
    lock.exit();
}

int SequenceAudioSource::getNumEvents() const
{
    return list.size();
}

SequenceAudioSource::AudioEventHolder* SequenceAudioSource::getEventPointer (const int index) const
{
    return list [index];
}

//==============================================================================

int SequenceAudioSource::getStartTime() const
{
    if (list.size() > 0)
        return list.getUnchecked(0)->startOffset;
    else
        return 0;
}

int SequenceAudioSource::getEndTime() const
{
    if (list.size() > 0)
        return list.getLast()->startOffset;
    else
        return 0;
}

void SequenceAudioSource::getEventTimeAndLength (const int index,
                                                 int& sampleOffset,
                                                 int& sampleDuration) const
{
    if (index >= 0 && index < list.size())
    {
        sampleOffset = list.getUnchecked (index)->startOffset;
        sampleDuration = list.getUnchecked(index)->numSamples;
    }
    else
    {
        sampleOffset = 0;
        sampleDuration = 0;
    }
}

//==============================================================================
int SequenceAudioSource::compareElements (const SequenceAudioSource::AudioEventHolder* const first,
                                          const SequenceAudioSource::AudioEventHolder* const second) noexcept
{
    const double diff = first->startOffset
                        - second->startOffset;

    return (diff == 0) ? 0
                       : ((diff > 0) ? 1
                                     : -1);
}

void SequenceAudioSource::sort()
{
    list.sort (*this);
}

//==============================================================================
void SequenceAudioSource::prepareToPlay (int samplesPerBlockExpected, double sampleRate)
{
    const juce::ScopedLock sl (lock);
    tempBuffer.setSize (2, samplesPerBlockExpected);

    bufferSizeExpected = samplesPerBlockExpected;

    for (int i = list.size(); --i >= 0;) {
        auto item = list.getUnchecked(i);

        item->playerSource->prepareToPlay(samplesPerBlockExpected,
                                          list.getUnchecked(i)->sampleRate);
        item->processor->setRateAndBufferSizeDetails(list.getUnchecked(i)->sampleRate,
                                                     samplesPerBlockExpected);
        item->processor->prepareToPlay(list.getUnchecked(i)->sampleRate, samplesPerBlockExpected);
    }
}

void SequenceAudioSource::releaseResources()
{
    const juce::ScopedLock sl (lock);
    tempBuffer.setSize (2, 0);

    for (int i = list.size(); --i >= 0;) {
        list.getUnchecked(i)->processor->releaseResources();
        list.getUnchecked(i)->playerSource->releaseResources();
    }

    bufferSizeExpected = 0;
}

void SequenceAudioSource::setSoloedIndex(const int index) {
    soloedIndex = index;
}

void SequenceAudioSource::mixCurrentLayers (const juce::AudioSourceChannelInfo& info,
                                            int numSamples = -1, int startOffset = -1)
{
    if(numSamples == -1)
        numSamples = info.numSamples;
    if(startOffset == -1)
        startOffset = info.startSample;

    tempBuffer.setSize (juce::jmax (2, info.buffer->getNumChannels()),
                        info.buffer->getNumSamples());

    juce::AudioSourceChannelInfo info2 (&tempBuffer, 0, numSamples);

    if (currentPlayingPart.size() > 0)
    {
        for(int i = currentPlayingPart.size(); --i >= 0;) {
            AudioEventHolder *event = list.getUnchecked(currentPlayingPart[i]);
            event->playerSource->getNextAudioBlock(info2);
            event->processor->processBlock(tempBuffer);

            if((soloedIndex > -1 && soloedIndex == currentPlayingPart[i]) || soloedIndex == -1)
                for (int chan = 0; chan < info.buffer->getNumChannels(); ++chan)
                    info.buffer->addFrom(chan, startOffset, tempBuffer, chan, 0, numSamples);
        }
    } else
        info.clearActiveBufferRegion();
}

void SequenceAudioSource::getNextAudioBlock (const juce::AudioSourceChannelInfo& info)
{
    const juce::ScopedLock sl (lock);

    updatePlayingEvent (currentPlayingPosition);

    int nextSamples = samplesToNextEvent (currentPlayingPosition);

    if (currentPlayingPosition <= getTotalLength() && currentPlayingPart.size() > 0)
    {
        int sampleToDo = juce::jmax (-1, juce::jmin (nextSamples, info.numSamples));

        int samples = sampleToDo;

        if (sampleToDo >= 0) {
            mixCurrentLayers(info, sampleToDo);

            if (sampleToDo < info.numSamples) {
                samples = info.numSamples - sampleToDo;

                currentPlayingPosition += samples;
                updatePlayingEvent(currentPlayingPosition);
                mixCurrentLayers(info, samples, info.startSample + sampleToDo);
            }

            currentPlayingPosition += samples;
        }
        else
        {
            info.clearActiveBufferRegion();
            currentPlayingPosition += info.numSamples;
        }
    }
    else
    {
        info.clearActiveBufferRegion();
        currentPlayingPosition += info.numSamples;
    }
}

//==============================================================================
void SequenceAudioSource::setNextReadPosition (juce::int64 newPosition)
{
    currentPlayingPosition = newPosition;
    updatePlayingEvent (newPosition);
}

juce::int64 SequenceAudioSource::getNextReadPosition() const
{
    return currentPlayingPosition;
}

juce::int64 SequenceAudioSource::getTotalLength() const
{
    int maxLength = 0;

    if (list.size () > 0)
    {
        for (int i = list.size(); --i >= 0;) {
            int localMax = list.getUnchecked(i)->startOffset + list.getUnchecked(i)->numSamples;

            if (localMax >= maxLength)
                maxLength = localMax;
        }
    }

    return maxLength;
}

bool SequenceAudioSource::isLooping() const
{
    return isPlayingLoop;
}

int SequenceAudioSource::finMaxIndexFromCurrentEvents() {
    int longestOnesIndex = -1;

    int maxLength = 0;
    for (int i = currentPlayingPart.size(); --i >= 0;) {
        int localMax = list.getUnchecked(currentPlayingPart[i])->startOffset +
                list.getUnchecked(currentPlayingPart[i])->numSamples;

        if (localMax >= maxLength) {
            maxLength = localMax;
            longestOnesIndex = i;
        }
    }

    return longestOnesIndex;
}

//==============================================================================
int SequenceAudioSource::samplesToNextEvent (const int currentPosition)
{
    int samplesToNextEvent = 100000000; // enough ?
    int longestOnesIndex = finMaxIndexFromCurrentEvents();

    if (list.size() > 0
        && longestOnesIndex >= -1
        && longestOnesIndex < list.size() - 1
        && !currentPlayingPart.contains(longestOnesIndex + 1)) {
        int off = list.getUnchecked(longestOnesIndex + 1)->startOffset - currentPosition;

        if(off > 0)
            samplesToNextEvent = off;
    }

    return samplesToNextEvent;
}

void SequenceAudioSource::updatePlayingEvent (const int newPosition) {
    for (int i = list.size(); --i >= 0;) // TODO - start from end, cause event with time
        //        (> than) current overlap (< than) current
    {
        if(i < list.size() && i >= 0)
        {
            AudioEventHolder *currentEvent = list.getUnchecked(i);

            // we are in event range
            if (newPosition >= currentEvent->startOffset &&
                newPosition <= (currentEvent->startOffset + currentEvent->numSamples)) {
                if (!currentPlayingPart.contains(i)) currentPlayingPart.add(i);
            }
        }
    }

    for (int curPlay = currentPlayingPart.size(); --curPlay >= 0;) {
        if(curPlay < list.size() && curPlay >= 0) {
            AudioEventHolder *newEvent = list.getUnchecked(curPlay);
            newEvent->playerSource->setNextReadPosition(newPosition - newEvent->startOffset);
        }
    }
}

//==============================================================================
SequenceAudioSource::AudioEventHolder::AudioEventHolder (
        juce::AudioFormatReader* const sourceReader_,
        const int startOffset_,
        const int trackOffset_,
        const int numSamples_,
        const int sampleRate_,
        const double resampleRatio_,
        const int trackType_,
        const bool deleteWhenRemoved_)
        : sourceReader (sourceReader_),
          startOffset (startOffset_),
          trackOffset (trackOffset_),
          numSamples(numSamples_),
          sampleRate(sampleRate_),
          trackType(trackType_),
          resampleRatio (resampleRatio_) {
    // create the reader source
    playerSource = new juce::AudioFormatReaderSource(sourceReader, deleteWhenRemoved_);
    playerSource->setLooping(false);

    processor = new WeJamminProcessor();
    processor->disableAll();
}

SequenceAudioSource::AudioEventHolder::~AudioEventHolder () {
    deleteAndZero(playerSource);
    if(processor != nullptr) deleteAndZero(processor);
}