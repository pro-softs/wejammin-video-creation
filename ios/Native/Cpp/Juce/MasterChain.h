#pragma once

#include <JuceHeader.h>
#include "WeJamminProcessor.h"

class MasterChain : public juce::AudioProcessor {
public:
    //==============================================================================
    MasterChain() : juce::AudioProcessor(BusesProperties()
                                                 .withInput("Input",
                                                            juce::AudioChannelSet::stereo(),
                                                            false)
                                                 .withOutput("Output",
                                                             juce::AudioChannelSet::stereo(),
                                                             true))  {
        juce::dsp::get<gainIndex>(chain).setGainLinear(1);
    }

    ~MasterChain() {}

    void prepareToPlay(double sampleRate, int samplesPerBlock) override {
        const auto channels = juce::jmax(getTotalNumInputChannels(), getTotalNumOutputChannels());

        if (channels == 0)
            return;

        chain.prepare({sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) channels});
        reset();
    }

    bool canRemoveBus(bool isInput) const override { return true; }

    bool canAddBus(bool isInput) const override { return true; }

    void reset() override {
        chain.reset();
        update();
    }

    void releaseResources() override {}

    void processBlock(juce::AudioBuffer<float> &buffer) {
        juce::ScopedNoDenormals noDenormals;

        if (requiresUpdate.load())
            update();

        auto totalNumInputChannels  = getTotalNumInputChannels();
        auto totalNumOutputChannels = getTotalNumOutputChannels();

        const auto numChannels = juce::jmax(totalNumInputChannels, totalNumOutputChannels);

        auto inoutBlock = juce::dsp::AudioBlock<float>(buffer).
                getSubsetChannelBlock(0, (size_t) numChannels);
        chain.process(juce::dsp::ProcessContextReplacing<float>(inoutBlock));
    }

    void processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &) override {
        if (juce::jmax(getTotalNumInputChannels(), getTotalNumOutputChannels()) == 0)
            return;

        juce::ScopedNoDenormals noDenormals;

        if (requiresUpdate.load())
            update();

        const auto totalNumInputChannels = getTotalNumInputChannels();
        const auto totalNumOutputChannels = getTotalNumOutputChannels();

        const auto numChannels = juce::jmax(totalNumInputChannels, totalNumOutputChannels);

        auto inoutBlock = juce::dsp::AudioBlock<float>(buffer).
                getSubsetChannelBlock(0, (size_t) numChannels);
        chain.process(juce::dsp::ProcessContextReplacing<float>(inoutBlock));
    }

    void processOffline(juce::AudioBuffer<float> &buffer, int numChannels) {
        juce::ScopedNoDenormals noDenormals;

        auto inoutBlock = juce::dsp::AudioBlock<float>(buffer).
                getSubsetChannelBlock(0, (size_t) numChannels);

        chain.process(juce::dsp::ProcessContextReplacing<float>(inoutBlock));
    }

    void processBlock(juce::AudioBuffer<double> &buffer, juce::MidiBuffer &) override {}

    //==============================================================================
    juce::AudioProcessorEditor *createEditor() override { return nullptr; }

    bool hasEditor() const override { return false; }

    //==============================================================================
    const juce::String getName() const override { return "WeJamminProcessor"; }

    bool acceptsMidi() const override { return false; }

    bool producesMidi() const override { return false; }

    bool isMidiEffect() const override { return false; }

    double getTailLengthSeconds() const override { return 0.0; }

    //==============================================================================
    int getNumPrograms() override { return 1; }

    int getCurrentProgram() override { return 0; }

    void setCurrentProgram(int) override {}

    const juce::String getProgramName(int) override { return "None"; }

    void changeProgramName(int, const juce::String &) override {}

    //==============================================================================
    bool isBusesLayoutSupported(const BusesLayout &layout) const override {
        return true;
    }

    //==============================================================================
    void getStateInformation(juce::MemoryBlock &destData) override {
    }

    void setStateInformation(const void *data, int sizeInBytes) override {
    }

    float currentGainTrack() {
        return juce::dsp::get<gainIndex>(chain).getGainLinear();
    }

    void setCurrentGainTrack(float gain) {
        changeFilterParam(0, 1, "", gain);
    }

    void setMaxGainDb(float dbGain) {
        parameters->maxGainDb = dbGain;
    }

    float getMaxGainDb() {
        return parameters->maxGainDb;
    }

    float getMinGainDb() {
        return parameters->minGainDb;
    }

    void setMinGainDb(float dbGain) {
        parameters->minGainDb = dbGain;
    }

    void changeFilterParam(int filterIndex, int paramIndex, const char *paramId, float value) {
        if (filterIndex == 0) {
            if (paramIndex == 1) {
                parameters->outputGain = value;
            } else if (paramIndex == -1) {
                juce::dsp::get<gainIndex>(chain).setGainLinear(1);
            }
        } else if (filterIndex == 1) {
            if (paramIndex == 0) {
                parameters->compressorThreshold = value;
            } else if (paramIndex == 1) {
                parameters->compressorRatio = value;
            } else if (paramIndex == 2) {
                parameters->compressorAttack = value;
            } else if (paramIndex == 3) {
                parameters->compressorRelease = value;
            } else if(paramIndex == 4) {
                parameters->compressorGain = value;
            } else if(paramIndex == 6) {
                parameters->compressKnee = (bool) value;
            } else if(paramIndex == 8) {
                parameters->compressorMix = value;
            } else if(paramIndex == -1) {
                parameters->compressorEnabled =  (bool) value;
            }
        }

        requiresUpdate.store(true);
    }

    void changeFilterStatus(int filterIndex, bool status) {
        if (filterIndex == 1) {
            parameters->compressorEnabled = status;
        } else if(filterIndex == 0) {
            if(status) juce::dsp::get<gainIndex>(chain).setGainLinear(parameters->outputGain);
            else juce::dsp::get<gainIndex>(chain).setGainLinear(1);
        }
        requiresUpdate.store(true);
    }

    void disableAll() {
        parameters->compressorEnabled = false;
        parameters->reverbEnabled = false;
        parameters->eqEnabled = false;
        parameters->delayEnabled = false;

        requiresUpdate.store(true);
    }

    void enableAll() {
        parameters->compressorEnabled = true;

        juce::dsp::get<gainIndex>(chain).setGainLinear(parameters->outputGain);

        requiresUpdate.store(true);
    }

private:
    int trackType = 0;
    //==============================================================================

    WeJamminProcessor::Parameter *parameters = new WeJamminProcessor::Parameter();

    //==============================================================================//

    void update() {
        {
            WeJamminProcessor::CompressorProcessor &compressor = juce::dsp::get<compressorIndex>(chain);

            compressor.parameterChanged("inputgain", parameters->compressorGain);
            compressor.parameterChanged("threshold",  parameters->compressorThreshold);
            compressor.parameterChanged("ratio",  parameters->compressorRatio);
            compressor.parameterChanged("knee",  parameters->compressKnee);
            compressor.parameterChanged("attack",  parameters->compressorAttack);
            compressor.parameterChanged("release",  parameters->compressorRelease);
            compressor.parameterChanged("mix",  parameters->compressorMix);

            juce::dsp::setBypassed<compressorIndex>(chain, !parameters->compressorEnabled);
        }

        juce::dsp::get<gainIndex>(chain).setGainLinear(parameters->outputGain);

        requiresUpdate.store(false);
    }

    juce::dsp::ProcessorChain<juce::dsp::Gain<float>,WeJamminProcessor::CompressorProcessor> chain;

    //==============================================================================

    // We use this enum to index into the chain above
    enum ProcessorIndices {
        gainIndex,
        compressorIndex,
    };

    //==============================================================================

    std::atomic<bool> requiresUpdate{true};

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterChain)
};