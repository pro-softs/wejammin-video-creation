#pragma once
#include "JuceHeader.h"

using namespace juce;

struct Params {
    float roomSize, damping, mix, predelay,
        modDepth, modRate, hpfFreq, lpfFreq;
};

class ReverbModule
{
public:
    Params parameters;

    ReverbModule()
    {
        // reset delayline to use constructor with maximum delay argument
        processChain.get<ChainIndex::Delay>() =
            dsp::DelayLine<float, dsp::DelayLineInterpolationTypes::Linear>(sampleRate);
    }

    void setParameters(Params param)
    {
        parameters = param;
    }

    void prepare(const juce::dsp::ProcessSpec &spec)
    {
        sampleRate = spec.sampleRate;
        originalSignal.setSize(2, spec.maximumBlockSize);
        originalSignal.clear();
        processChain.prepare(spec);
    }

    void process(juce::dsp::ProcessContextReplacing<float> &context)
    {
        auto const &inputBlock = context.getInputBlock();
        auto &outputBlock = context.getOutputBlock();

        const int numInputChannels = inputBlock.getNumChannels();
        const int numSamples = inputBlock.getNumSamples();
        originalSignal.clear();

        for (int i = 0; i < numInputChannels; ++i)
            originalSignal.copyFrom(i, 0, inputBlock.getChannelPointer(i), numSamples);

        setUpGain();
        setupDelay();
        setupFilters();
        setupModulation();
        setupReverb();

        processChain.process(context);

        const float dryMix = std::sin(0.5f *  MathConstants<float>::pi * (1.0f - parameters.mix));
        const float wetMix = std::sin(0.5f *  MathConstants<float>::pi * parameters.mix);

        for (int sample = 0; sample < numSamples; sample++) {
            for (int channel = 0; channel < numInputChannels; channel++) {
                const float drySample = originalSignal.getSample(channel, sample) * dryMix;
                const float wetSample = outputBlock.getSample(channel, sample) * wetMix;
                outputBlock.setSample(channel, sample, wetSample + drySample);
            }
        }
    }


private:

    void setUpGain()
    {
        processChain.get<ChainIndex::Gain>().setGainLinear(
                static_cast<float>(0.5));
    }

    void setupDelay()
    {
        processChain.get<ChainIndex::Delay>().setDelay(
            static_cast<float>(parameters.predelay * sampleRate * 0.001f));
    }

    void setupFilters()
    {
        *processChain.get<ChainIndex::HPF>().state = *dsp::FilterDesign<float>::
            designIIRHighpassHighOrderButterworthMethod(parameters.hpfFreq, sampleRate, 2)[0];
        *processChain.get<ChainIndex::LPF>().state = *dsp::FilterDesign<float>::
            designIIRLowpassHighOrderButterworthMethod(parameters.lpfFreq, sampleRate, 2)[0];
    }

    void setupModulation()
    {
        processChain.get<ChainIndex::Chorus>().setCentreDelay(1.0f);
        processChain.get<ChainIndex::Chorus>().setFeedback(0.0f);
        processChain.get<ChainIndex::Chorus>().setMix(1.0f);
        processChain.get<ChainIndex::Chorus>().setDepth(parameters.modDepth);
        processChain.get<ChainIndex::Chorus>().setRate(parameters.modRate);
    }

    void setupReverb()
    {
        reverbParameters.roomSize = parameters.roomSize;
        reverbParameters.damping = parameters.damping;
        reverbParameters.width = 1.0f;
        reverbParameters.freezeMode = 0.0f;
        reverbParameters.wetLevel = 1.0f;
        reverbParameters.dryLevel = 0.0f;
        processChain.get<ChainIndex::Verb>().setParameters(reverbParameters);
    }

    juce::AudioBuffer<float> originalSignal;

    double sampleRate{ 44100 };
    juce::Reverb::Parameters reverbParameters;
    using StereoFilter = dsp::ProcessorDuplicator<dsp::IIR::Filter<float>, dsp::IIR::Coefficients<float>>;
    dsp::ProcessorChain < dsp::Gain<float>, dsp::Chorus<float>, dsp::DelayLine<float, dsp::DelayLineInterpolationTypes::Linear>,
        dsp::Reverb, StereoFilter, StereoFilter> processChain;
    enum ChainIndex { Gain, Chorus, Delay, Verb, HPF, LPF };
};
