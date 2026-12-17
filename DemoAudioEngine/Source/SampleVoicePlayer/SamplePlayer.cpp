/*
  ==============================================================================

    SampleVoicePlayer.cpp
    Author:  pro

  ==============================================================================
*/

#include "SamplePlayer.h"

std::unique_ptr<juce::InputStream> createAssetInput (const char* resourcePath)
{
#if JUCE_ANDROID
    juce::ZipFile apkZip (juce::File::getSpecialLocation (juce::File::invokedExecutableFile));
    return std::unique_ptr<juce::InputStream> (apkZip.createStreamForEntry (apkZip.getIndexOfFileName ("assets/" + juce::String (resourcePath))));
#else
    #if JUCE_IOS
    auto assetsDir = File::getSpecialLocation (File::currentExecutableFile)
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

SamplePlayer::SamplePlayer()
{

    std::cout << "Constructing Samplevoiceplayer!" << std::endl;
    formatManager.registerBasicFormats();
    weJamminProcessor = new WeJamminProcessor();

    auto assetName = "test.wav";

    auto assetInputStream = createAssetInput (assetName);

    if (assetInputStream == nullptr)
    {
        jassertfalse;
        return;
    }

    auto formatReader = formatManager.createReaderFor(std::move (assetInputStream));
    sampleRate = formatReader->sampleRate;

    playerSamplePtr.reset(new juce::AudioFormatReaderSource(formatReader, true));
    playerSamplePtr->setNextReadPosition(0);
}

void SamplePlayer::prepareToPlay (int samplesPerBlock, double appSampleRate)
{
    if (playerSamplePtr != nullptr)
    {
        weJamminProcessor->setRateAndBufferSizeDetails(sampleRate,
                                                       samplesPerBlock);
        weJamminProcessor->prepareToPlay(sampleRate, samplesPerBlock);
        playerSamplePtr->prepareToPlay(samplesPerBlock, sampleRate);
        std::cout << "File loaded" << std::endl;
    }
}

void SamplePlayer::getNextAudioBlock (const juce::AudioSourceChannelInfo& bufferToFill)
{
    playerSamplePtr->getNextAudioBlock(bufferToFill);
    weJamminProcessor->processBlock(*bufferToFill.buffer);
}

void SamplePlayer::reset ()
{
    playerSamplePtr->setNextReadPosition(0);
}
