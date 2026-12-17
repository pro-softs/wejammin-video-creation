#include "include/Compressor.h"

#include "../util/include/SIMDMath.h"

Compressor::~Compressor()
{
    rawSidechainSignal = nullptr;
}

void Compressor::prepare(const juce::dsp::ProcessSpec& ps)
{
    procSpec = ps;
    ballistics.prepare(ps.sampleRate);
    delay.setDelay(0.005f);
    delay.prepare(ps);
    originalSignal.setSize(ps.numChannels, ps.maximumBlockSize);
    sidechainSignal.resize(ps.maximumBlockSize, 0.0f);
    rawSidechainSignal = sidechainSignal.data();
    originalSignal.clear();
    lookahead.prepare(procSpec.sampleRate, lookaheadDelay, ps.maximumBlockSize);
    smoothedAutoMakeup.prepare(ps.sampleRate);
    smoothedAutoMakeup.setAlpha(0.03);
}

void Compressor::setInput(float newInput)
{
    input = newInput;
}

void Compressor::setAttack(float attackTimeInMs)
{
    ballistics.setAttack(attackTimeInMs * 0.001);
}

void Compressor::setRelease(float releaseTimeInMs)
{
    ballistics.setRelease(releaseTimeInMs * 0.001);
}

void Compressor::setRatio(float rat)
{
    gainComputer.setRatio(rat);
}

void Compressor::setKnee(float kneeInDb)
{
    gainComputer.setKnee(kneeInDb);
}

void Compressor::setThreshold(float thresholdInDb)
{
    gainComputer.setThreshold(thresholdInDb);
}

void Compressor::setMakeup(float makeupGainInDb)
{
    makeup = makeupGainInDb;
}

void Compressor::setMix(float newMix)
{
    mix = newMix;
}

void Compressor::setAutoAttack(bool isEnabled)
{
    ballistics.setAutoAttack(isEnabled);
}

void Compressor::setAutoRelease(bool isEnabled)
{
    ballistics.setAutoRelease(isEnabled);
}

void Compressor::setAutoMakeup(bool isEnabled)
{
    autoMakeupEnabled = isEnabled;
}

void Compressor::setLookahead(bool newLookahead)
{
    lookaheadEnabled = newLookahead;
}

float Compressor::getMakeup()
{
    return makeup;
}

double Compressor::getSampleRate()
{
    return procSpec.sampleRate;
}

float Compressor::getMaxGainReduction()
{
    return maxGainReduction;
}

void Compressor::process(juce::dsp::ProcessContextReplacing<float> &context) {
    auto const &inputBlock = context.getInputBlock();
    auto &outputBlock = context.getOutputBlock();

    const int numInputChannels = inputBlock.getNumChannels();
    const int numSamples = inputBlock.getNumSamples();

    // Clear any old samples
    originalSignal.clear();

    // Copy buffer to original signal
    for (int i = 0; i < numInputChannels; ++i)
        originalSignal.copyFrom(i, 0, inputBlock.getChannelPointer(i), numSamples);

    juce::FloatVectorOperations::fill(rawSidechainSignal, 0.0f, numSamples);
    maxGainReduction = 0.0f;

    // Apply input gain
    for(int i = 0; i < numInputChannels; ++i) {
        auto *channelInputData = inputBlock.getChannelPointer(i);
        auto *channelOutputData = outputBlock.getChannelPointer(i);

        if (prevInput == input) {
            auto gain = juce::Decibels::decibelsToGain(input);

            if (juce::Decibels::decibelsToGain(input) == float())
                juce::FloatVectorOperations::clear(channelOutputData, numSamples);
            else
                juce::FloatVectorOperations::multiply(channelOutputData, channelInputData, gain, numSamples);
        }
        else
        {
            auto startGain = juce::Decibels::decibelsToGain(prevInput);
            auto endGain = juce::Decibels::decibelsToGain(input);

            if (startGain == endGain) {
                if (juce::Decibels::decibelsToGain(input) == float())
                    juce::FloatVectorOperations::clear(channelOutputData, numSamples);
                else
                    juce::FloatVectorOperations::multiply(channelOutputData, channelInputData, startGain, numSamples);
            } else {
                const auto increment = (endGain - startGain) / (float) numSamples;
                for(int j = 0; j < numSamples; ++j) {
                    channelOutputData[j] = channelInputData[j] * startGain;
                    startGain += increment;
                }
            }

            prevInput = input;
        }
    }

    // Get max l/r amplitude values and fill sidechain signal
    juce::FloatVectorOperations::abs(rawSidechainSignal, outputBlock.getChannelPointer(0), numSamples);
    juce::FloatVectorOperations::max(rawSidechainSignal, rawSidechainSignal, numInputChannels > 1 ? outputBlock.getChannelPointer(1) : outputBlock.getChannelPointer(0), numSamples);

    // Calculate crest factor on max. amplitude values of input buffer
    ballistics.processCrestFactor(rawSidechainSignal, numSamples);

    // Compute attenuation - converts side-chain signal from linear to logarithmic domain
    gainComputer.applyCompressionToBuffer(rawSidechainSignal, numSamples);

    // Smooth attenuation - still logarithmic
    ballistics.applyBallistics(rawSidechainSignal, numSamples);

    // Get minimum = max. gain reduction from side chain buffer
    maxGainReduction = juce::FloatVectorOperations::findMinimum(rawSidechainSignal, numSamples);

    // Calculate auto makeup
    autoMakeup = calculateAutoMakeup(rawSidechainSignal, numSamples);

    // Do lookahead if enabled
    if (lookaheadEnabled) {
        // Delay input buffer
        delay.process(outputBlock);

        // Process side-chain (delay + gain reduction fade in)
        lookahead.process(rawSidechainSignal, numSamples);
    }

    // Add makeup gain and convert side-chain to linear domain
    for (int i = 0; i < numSamples; ++i)
        sidechainSignal[i] = juce::Decibels::decibelsToGain(
                sidechainSignal[i] + makeup + autoMakeup);

    // Multiply attenuation with buffer - apply compression
    for (int i = 0; i < numInputChannels; ++i)
        juce::FloatVectorOperations::multiply(outputBlock.getChannelPointer(i), rawSidechainSignal,
                                              numSamples);

    // Mix dry & wet signal
    for (int i = 0; i < numInputChannels; ++i) {
        float *channelData = outputBlock.getChannelPointer(i); //wet signal
        juce::FloatVectorOperations::multiply(channelData, mix, numSamples);
        juce::FloatVectorOperations::addWithMultiply(channelData, originalSignal.getReadPointer(i),
                                                     1 - mix, numSamples);
    }
}

inline float Compressor::calculateAutoMakeup(const float* src, int numSamples)
{
    const float sum = SIMDMath::sum(src, numSamples);
    smoothedAutoMakeup.process(-sum / static_cast<float>(numSamples));
    return autoMakeupEnabled ? static_cast<float>(smoothedAutoMakeup.getState()) : 0.0f;
}
