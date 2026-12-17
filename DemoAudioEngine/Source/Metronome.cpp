/*
  ==============================================================================

    Metronome.cpp
    Author:  pro

  ==============================================================================
*/

#include "Metronome.h"

std::unique_ptr<juce::InputStream> createAssetInputStream (const char* resourcePath)
{
#if JUCE_ANDROID
    juce::ZipFile apkZip (juce::File::getSpecialLocation (juce::File::invokedExecutableFile));
    return std::unique_ptr<juce::InputStream> (apkZip.createStreamForEntry (apkZip.getIndexOfFileName ("assets/" + juce::String (resourcePath))));
#else
    #if JUCE_IOS
    auto assetsDir = juce::File::getSpecialLocation (juce::File::currentExecutableFile)
                          .getParentDirectory().getChildFile ("Assets");
   #elif JUCE_MAC
    auto assetsDir = File::getSpecialLocation (File::currentExecutableFile)
                          .getParentDirectory().getParentDirectory().getChildFile ("Resources").getChildFile ("Assets");

    if (! assetsDir.exists())
        assetsDir = getExamplesDirectory().getChildFile ("Assets");
   #else
    auto assetsDir = getExamplesDirectory().getChildFile ("Assets");
   #endif

    auto resourceFile = assetsDir.getChildFile (resourcePath);
    jassert (resourceFile.existsAsFile());

    return resourceFile.createInputStream();
#endif
}

Metronome::Metronome()
{

    std::cout << "Constructing Metronome!" << std::endl;
    formatManager.registerBasicFormats();

    auto assetName = "hihat.wav";

    auto assetInputStream = createAssetInputStream (assetName);

    if (assetInputStream == nullptr)
    {
        jassertfalse;
        return;
    }

    auto formatReader = formatManager.createReaderFor(std::move (assetInputStream));

    if (formatReader != nullptr)
    {
        metronomeSamplePtr.reset(new juce::AudioFormatReaderSource(formatReader, true));
        metronomeSamplePtr->setNextReadPosition(0);
    }
    else
    {
        std::cout << "Metronome audio file doesn't exist" << std::endl;
    }
    

    interval = int(60.0 / bpm * sampleRate);
}

void Metronome::prepareToPlay (int samplesPerBlock, double appSampleRate)
{
    sampleRate = appSampleRate;
    interval = int(60.0 / bpm * sampleRate);
 
    if (metronomeSamplePtr != nullptr)
    {
        metronomeSamplePtr->prepareToPlay(samplesPerBlock, sampleRate);
        std::cout << "File loaded" << std::endl;
    }
}

void Metronome::setBpm(double bpmParam) {
    this->bpm = bpmParam;
    interval = int(60.0 / bpmParam * sampleRate);
}

void Metronome::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{

    auto bufferSize = bufferToFill.numSamples;

    totalSamples += bufferSize;
    samplesRemaining = totalSamples % interval;

    if ((samplesRemaining + bufferSize) >= interval)
    {
        const int timeToClick = interval - samplesRemaining;
        metronomeSamplePtr->setNextReadPosition(0);

        for (int sample = 0; sample < bufferSize; sample++)
        {
            if (sample == timeToClick)
            {
                metronomeSamplePtr->getNextAudioBlock(bufferToFill);
            }
            
        }
    }

    if (metronomeSamplePtr->getNextReadPosition() != 0)
    {
        metronomeSamplePtr->getNextAudioBlock(bufferToFill);
    }
}

void Metronome::reset ()
{
    totalSamples = 0;
    metronomeSamplePtr->setNextReadPosition(0);
}
