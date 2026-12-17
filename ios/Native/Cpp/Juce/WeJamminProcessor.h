#pragma once

#include "JuceHeader.h"
#include "dsp/include/Compressor.h"
#include "dsp/include/LevelEnvelopeFollower.h"
#include "dsp/include/Delay.h"
#include "dsp/include/StateVariableFilter.h"
#include "dsp/include/CodebaseAlphaFx.h"
#include "dsp/Reverb.h"

template <typename Func, typename... Items>
constexpr void forEach (Func&& func, Items&&... items)
noexcept (noexcept (std::initializer_list<int> { (func (std::forward<Items> (items)), 0)... }))
{
    (void) std::initializer_list<int> { ((void) func (std::forward<Items> (items)), 0)... };
}

template <typename... Processors>
void prepareAll (const juce::dsp::ProcessSpec& spec, Processors&... processors)
{
    forEach ([&] (auto& proc) { proc.prepare (spec); }, processors...);
}

template <typename... Processors>
void resetAll (Processors&... processors)
{
    forEach ([] (auto& proc) { proc.reset(); }, processors...);
}

class WeJamminProcessor : public juce::AudioProcessor {
public:
    //==============================================================================
    WeJamminProcessor() : juce::AudioProcessor(BusesProperties()
                                                       .withInput("Input",
                                                                  juce::AudioChannelSet::stereo(),
                                                                  false)
                                                       .withOutput("Output",
                                                                   juce::AudioChannelSet::stereo(),
                                                                   true)) {
        juce::dsp::get<gainIndex>(chain).setGainLinear(1);
    }

    ~WeJamminProcessor() {}

    void prepareToPlay(double sampleRate, int samplesPerBlock) override {
        const auto channels = juce::jmax(getTotalNumInputChannels(), getTotalNumOutputChannels());

        if (channels == 0)
            return;

        chain.prepare({sampleRate, (juce::uint32) samplesPerBlock, (juce::uint32) channels});
        reset();
    }

    bool canRemoveBus(bool isInput) const override { return true; }

    bool canAddBus(bool isInput) const override { return true; }

    static juce::String getEQBandID(size_t index) {
        switch (index)
        {
            case 0: return "Lowest";
            case 1: return "Low";
            case 2: return "Low Mids";
            case 3: return "High Mids";
            case 4: return "High";
            case 5: return "Highest";
            default: break;
        }
        return "unknown";
    }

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
        } else if (filterIndex == 3) {
            if (paramIndex == 0) {
                parameters->reverbRoomSize = value;
            } else if (paramIndex == 1) {
                parameters->reverbDamp = value;
            } else if (paramIndex == 2) {
                parameters->reverModDepth = value;
            } else if (paramIndex == 3) {
                parameters->reverbModRate = value;
            } else if (paramIndex == 4) {
                parameters->reverPreDelay = value;
            } else if (paramIndex == 5) {
                parameters->reverHpfFreq = value;
            } else if (paramIndex == 6) {
                parameters->reverLpfFreq = value;
            } else if (paramIndex == 7) {
                parameters->reverbMix = value;
            } else if(paramIndex == -1) {
                parameters->reverbEnabled =  (bool) value;
            }
        } else if (filterIndex == 2) {
            if(paramIndex == -1) {
                parameters->eqEnabled =  (bool) value;
            } else
                changeEqValues(paramId, value);
        } else if (filterIndex == 4) {
            if (paramIndex == 0) {
                parameters->delaySubdivisionIndex = value;
            } else if (paramIndex == 1) {
                parameters->delayMix = value;
            } else if (paramIndex == 2) {
                parameters->delayFeedback = value;
            } else if(paramIndex == 3) {
                parameters->delayBpm = value;
            } else if(paramIndex == -1) {
                parameters->delayEnabled =  (bool) value;
            }
        }

        requiresUpdate.store(true);
    }

    void changeFilterStatus(int filterIndex, bool status) {
        if (filterIndex == 3) {
            parameters->reverbEnabled = status;
        } else if (filterIndex == 2) {
            parameters->eqEnabled = status;
        } else if (filterIndex == 1) {
            parameters->compressorEnabled = status;
        } else if (filterIndex == 4) {
            parameters->delayEnabled = status;
        } else if(filterIndex == 0) {
            if(status) juce::dsp::get<gainIndex>(chain).setGainLinear(parameters->outputGain);
            else juce::dsp::get<gainIndex>(chain).setGainLinear(1);
        }
        requiresUpdate.store(true);
    }

    void changeEqValues(const char *paramId, float newValue) {
        for (auto &it : parameters->eqParams) {
            if (it->name == paramId) {
                it->value = newValue;
                break;
            }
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
        parameters->reverbEnabled = true;
        parameters->eqEnabled = true;
        parameters->delayEnabled = true;

        juce::dsp::get<gainIndex>(chain).setGainLinear(parameters->outputGain);

        requiresUpdate.store(true);
    }

    int trackType = 0;
    //==============================================================================


    struct EQParam {
        juce::String name = "";
        float value;
    };

    struct Parameter {
        float maxGainDb = 6;
        float minGainDb = -40;

        float outputGain = 1;

        bool compressorEnabled = false;
        float compressorThreshold;
        float compressorRatio = 4;
        float compressorAttack = 2;
        float compressorRelease = 0.35;
        float compressorGain = 0;
        float compressorMix = 1;
        float compressKnee = 0.6;

        bool reverbEnabled = false;
        float reverbRoomSize = 100;
        float reverbMix = 100;
        float reverPreDelay = 20;
        float reverbDamp = 45.6;
        float reverModDepth = 0.0;
        float reverbModRate = 0.0;
        float reverHpfFreq = 450;
        float reverLpfFreq = 20000;

        bool eqEnabled = false;

        std::vector<EQParam *> eqParams;

        bool delayEnabled = false;
        float delayFeedback = 0.0f;
        float delayMix = 0.5;
        float delaySubdivisionIndex = 6;
        float delayBpm = 120;

        Parameter() {
            auto defaults = Equalizer::createDefaultBands();

            for (size_t i = 0; i < defaults.size(); ++i) {
                EQParam *freq = new EQParam();
                freq->name = getEQBandID(i) + "-frequency";
                freq->value = defaults[i].frequency;

                EQParam *qlty = new EQParam();
                qlty->name = getEQBandID(i) + "-quality";
                qlty->value = defaults[i].quality;

                EQParam *gain = new EQParam();
                gain->name = getEQBandID(i) + "-gain";
                gain->value = defaults[i].gain;

                EQParam *active = new EQParam();
                active->name = getEQBandID(i) + "-active";
                active->value = defaults[i].active;

                EQParam *type = new EQParam();
                type->name = getEQBandID(i) + "-type";
                type->value = defaults[i].active;

                eqParams.push_back(freq);
                eqParams.push_back(gain);
                eqParams.push_back(qlty);
                eqParams.push_back(active);
                eqParams.push_back(type);
            }

        }
    };

    //==============================================================================

    struct DelayProcessor {
        DelayProcessor() {

        }

        void prepare(const juce::dsp::ProcessSpec &spec) {
            sampleRate = spec.sampleRate;
            delay.reset(sampleRate);

            paramMix = 0.5;
            paramFeedback = 0.0;
            parameterSubdivisionIndex = 6;
            updateParameters();
        }

        void reset() {
        }

        template<typename Context>
        void process(Context &context) {
            if (context.isBypassed)
                return;

            juce::ScopedNoDenormals noDenormals;

            auto const &inputBlock = context.getInputBlock();
            auto &outputBlock = context.getOutputBlock();

            const int numInputChannels = inputBlock.getNumChannels();
            const int numSamples = inputBlock.getNumSamples();

            const int numOuputChannels = outputBlock.getNumChannels();

            auto *leftChannelData = inputBlock.getChannelPointer(0);
            auto *rightChannelData = inputBlock.getChannelPointer(1);

            auto *leftOutChannelData = outputBlock.getChannelPointer(0);
            auto *rightOutChannelData = outputBlock.getChannelPointer(1);

            for (int i = 0; i < numSamples; i++)
            {
                updateParameters();

                float inputFrame[2]{ leftChannelData[i], rightChannelData[i] };
                float outputFrame[2];

                delay.processAudioFrame(inputFrame, outputFrame, numInputChannels, numOuputChannels);

                leftOutChannelData[i] = outputFrame[0];
                rightOutChannelData[i] = outputFrame[1];
            }
        }

        void updateSubdivision(float value) {
            parameterSubdivisionIndex = (int) value;
        }

        void updateFeedback(float value) {
            paramFeedback = value;
        }

        void updateMix(float value) {
            paramMix = value;
        }

        void updateBpm(float value) {
            bpm = value;
        }

        void updateParameters()
        {
            auto params = delay.getParameters();
            params.delay = static_cast<float>(
                    subdivisions[parameterSubdivisionIndex] * 60.0 / bpm);
            params.feedback = paramFeedback;
            params.wetDryMix = paramMix;
            delay.setParameters(params);
        }

        const std::array<float, 13> subdivisions{ 0.25f, (0.5f/3.0f), 0.375f, 0.5f,
                                                  (1.0f/3.0f), 0.75f, 1.0f,
                                                  (2.0f/3.0f), 1.5f, 2.0f, (4.0f/3.0f),
                                                  3.0f, 4.0f };
        float paramMix;
        float paramFeedback;
        float parameterSubdivisionIndex;
        float sampleRate = 44100;
        float bpm = 120;
        AlphaSimpleDelay delay;
    };

    //==============================================================================

    struct CompressorProcessor {
        CompressorProcessor() {
            currentInput = -std::numeric_limits<float>::infinity();
            currentOutput = -std::numeric_limits<float>::infinity();
        }

        void prepare(const juce::dsp::ProcessSpec &spec) {
            compressor.prepare(spec);

            parameterChanged("ratio", 8);
            parameterChanged("knee", 0.7);
            parameterChanged("mix", 1);
            parameterChanged("attack", 6);
            parameterChanged("release", 45);

            compressor.setAutoAttack(false);
            compressor.setAutoRelease(false);
            compressor.setAutoMakeup(true);

            inLevelFollower.prepare(spec.sampleRate);
            outLevelFollower.prepare(spec.sampleRate);
            inLevelFollower.setPeakDecay(0.3f);
            outLevelFollower.setPeakDecay(0.3f);
        }

        void reset() {

        }

        template<typename Context>
        void process(Context &context) {
            if (context.isBypassed)
                return;

            juce::ScopedNoDenormals noDenormals;

            auto const &inputBlock = context.getInputBlock();
            auto &outputBlock = context.getOutputBlock();

            const int numInputChannels = inputBlock.getNumChannels();
            const int numSamples = inputBlock.getNumSamples();

            inLevelFollower.updatePeak(inputBlock, numInputChannels, numSamples);
            currentInput = (juce::Decibels::gainToDecibels(inLevelFollower.getPeak()));

            // Do compressor processingx
            compressor.process(context);

            // Update output peak metering
            outLevelFollower.updatePeak(inputBlock, numInputChannels, numSamples);
            currentOutput = juce::Decibels::gainToDecibels(outLevelFollower.getPeak());
        }

        void parameterChanged(const juce::String& parameterID, float newValue)
        {
            if (parameterID == "inputgain") compressor.setInput(newValue);
            else if (parameterID == "threshold") compressor.setThreshold(newValue);
            else if (parameterID == "ratio") compressor.setRatio(newValue);
            else if (parameterID == "knee") compressor.setKnee(newValue);
            else if (parameterID == "attack") {
                compressor.setAttack(newValue);
            } else if (parameterID == "release") {
                compressor.setRelease(newValue);
            } else if (parameterID == "makeup") compressor.setMakeup(newValue);
            else if (parameterID == "mix") compressor.setMix(newValue);
        }

        float currentInput, currentOutput;
        Compressor compressor;
        LevelEnvelopeFollower inLevelFollower;
        LevelEnvelopeFollower outLevelFollower;
    };

    //==============================================================================

    struct ReverbProcessor {
        struct Params {
            float roomSize, damping, mix, predelay,
                    modDepth, modRate, hpfFreq, lpfFreq;
        };

        void setRoomSize(float value) {
            parameters.roomSize = value;
        }

        void setMix(float value) {
            parameters.mix = value;
        }

        void setDamping(float value) {
            parameters.damping = value;
        }

        void setPreDelay(float value) {
            parameters.predelay = value;
        }

        void setModDepth(float value) {
            parameters.modDepth = value;
        }

        void setModRate(float value) {
            parameters.modRate = value;
        }

        void setHpfFreq(float value) {
            parameters.hpfFreq = value;
        }

        void setLpfFreq(float value) {
            parameters.lpfFreq = value;
        }

        ReverbProcessor() {
        }

        void prepare(const juce::dsp::ProcessSpec &spec) {
            reverb.prepare(spec);
            setParameters();
        }

        void setParameters() {
            reverb.parameters.roomSize = parameters.roomSize * 0.01f;
            reverb.parameters.damping = parameters.damping * 0.01f;
            reverb.parameters.mix = parameters.mix * 0.01f;
            reverb.parameters.predelay = parameters.predelay;
            reverb.parameters.modDepth = parameters.modDepth * 0.005f;
            reverb.parameters.modRate = parameters.modRate;
            reverb.parameters.hpfFreq =  parameters.hpfFreq;
            reverb.parameters.lpfFreq = parameters.lpfFreq;
        }

        void reset() {
        }

        template<typename Context>
        void process(Context &context) {
            if (context.isBypassed)
                return;

            setParameters();
            reverb.process(context);
        }

        ReverbModule reverb;
        Params parameters;
    };

    //==============================================================================

    struct Equalizer {
        Equalizer() {
            frequencies.resize (300);
            for (size_t i=0; i < frequencies.size(); ++i) {
                frequencies [i] = 20.0 * std::pow (2.0, i / 30.0);
            }

            magnitudes.resize (frequencies.size());

            // needs to be in sync with the ProcessorChain filter
            bands = createDefaultBands();

            for (size_t i = 0; i < bands.size(); ++i)
            {
                bands [i].magnitudes.resize (frequencies.size(), 1.0);
            }
        }

        void reset() {
            filter.reset();
        }

        void prepare(const juce::dsp::ProcessSpec &spec) {
            sampleRate = spec.sampleRate;

            for (size_t i=0; i < bands.size(); ++i) {
                updateBand (i);
            }

            filter.get<6>().setGainLinear (1.0);

            filter.prepare (spec);
        }

        template<typename Context>
        void process(Context &context) {
            if (context.isBypassed) {
                reset();
                return;
            }

            juce::ScopedNoDenormals noDenormals;
            filter.process (context);
        }

        void parameterChanged (const juce::String& parameter, float newValue)
        {
            if (parameter == "output") {
                filter.get<6>().setGainLinear (newValue);
                return;
            }

            int index = getBandIndexFromID (parameter);
            if (juce::isPositiveAndBelow (index, bands.size()))
            {
                auto* band = getBand (size_t (index));
                if (parameter.endsWith ("type")) {
                    band->type = static_cast<FilterType> (static_cast<int> (newValue));
                }
                else if (parameter.endsWith ("frequency")) {
                    band->frequency = newValue;
                }
                else if (parameter.endsWith ("quality")) {
                    band->quality = newValue;
                }
                else if (parameter.endsWith ("gain")) {
                    band->gain = juce::Decibels::decibelsToGain(newValue);
                }
                else if (parameter.endsWith ("active")) {
                    band->active = newValue >= 0.5f;
                }

                updateBand (size_t (index));
            }
        }

        int getBandIndexFromID (juce::String paramID)
        {
            for (size_t i=0; i < 6; ++i)
                if (paramID.startsWith (getBandID (i) + "-"))
                    return int (i);

            return -1;
        }

        void updateBypassedStates ()
        {
            if (juce::isPositiveAndBelow (soloed, bands.size())) {
                filter.setBypassed<0>(soloed != 0);
                filter.setBypassed<1>(soloed != 1);
                filter.setBypassed<2>(soloed != 2);
                filter.setBypassed<3>(soloed != 3);
                filter.setBypassed<4>(soloed != 4);
                filter.setBypassed<5>(soloed != 5);
            }
            else {
                filter.setBypassed<0>(!bands[0].active);
                filter.setBypassed<1>(!bands[1].active);
                filter.setBypassed<2>(!bands[2].active);
                filter.setBypassed<3>(!bands[3].active);
                filter.setBypassed<4>(!bands[4].active);
                filter.setBypassed<5>(!bands[5].active);
            }
        }

        enum FilterType
        {
            NoFilter = 0,
            HighPass,
            HighPass1st,
            LowShelf,
            BandPass,
            AllPass,
            AllPass1st,
            Notch,
            Peak,
            HighShelf,
            LowPass1st,
            LowPass,
            LastFilterID
        };

        juce::String getBandID (size_t index)
        {
            switch (index)
            {
                case 0: return "Lowest";
                case 1: return "Low";
                case 2: return "Low Mids";
                case 3: return "High Mids";
                case 4: return "High";
                case 5: return "Highest";
                default: break;
            }
            return "unknown";
        }

        using FilterBand = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
        using Gain       = juce::dsp::Gain<float>;
        juce::dsp::ProcessorChain<FilterBand, FilterBand, FilterBand, FilterBand, FilterBand, FilterBand, Gain> filter;

        struct Band {
            Band (const juce::String& nameToUse, juce::Colour colourToUse, FilterType typeToUse,
                  float frequencyToUse, float qualityToUse, float gainToUse=1.0f, bool shouldBeActive=false)
                    : name (nameToUse),
                      colour (colourToUse),
                      type (typeToUse),
                      frequency (frequencyToUse),
                      quality (qualityToUse),
                      gain (gainToUse),
                      active (shouldBeActive)
            {}

            juce::String name;
            juce::Colour colour;
            FilterType   type      = BandPass;
            float        frequency = 1000.0f;
            float        quality   = 1.0f;
            float        gain      = 1.0f;
            bool         active    = false;
            std::vector<double> magnitudes;
        };

        Band* getBand (size_t index)
        {
            if (juce::isPositiveAndBelow (index, bands.size()))
                return &bands [index];
            return nullptr;
        }

        std::vector<Band>    bands;
        std::vector<double> frequencies;
        std::vector<double> magnitudes;

        void updateBand (const size_t index)
        {
            if (sampleRate > 0) {
                juce::dsp::IIR::Coefficients<float>::Ptr newCoefficients;
                switch (bands [index].type) {
                    case NoFilter:
                        newCoefficients = new juce::dsp::IIR::Coefficients<float> (1, 0, 1, 0);
                        break;
                    case LowPass:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeLowPass (sampleRate, bands [index].frequency, bands [index].quality);
                        break;
                    case LowPass1st:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeFirstOrderLowPass (sampleRate, bands [index].frequency);
                        break;
                    case LowShelf:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeLowShelf (sampleRate, bands [index].frequency, bands [index].quality, bands [index].gain);
                        break;
                    case BandPass:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeBandPass (sampleRate, bands [index].frequency, bands [index].quality);
                        break;
                    case AllPass:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeAllPass (sampleRate, bands [index].frequency, bands [index].quality);
                        break;
                    case AllPass1st:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeFirstOrderAllPass (sampleRate, bands [index].frequency);
                        break;
                    case Notch:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeNotch (sampleRate, bands [index].frequency, bands [index].quality);
                        break;
                    case Peak:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, bands [index].frequency, bands [index].quality, bands [index].gain);
                        break;
                    case HighShelf:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, bands [index].frequency, bands [index].quality, bands [index].gain);
                        break;
                    case HighPass1st:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeFirstOrderHighPass (sampleRate, bands [index].frequency);
                        break;
                    case HighPass:
                        newCoefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, bands [index].frequency, bands [index].quality);
                        break;
                    case LastFilterID:
                    default:
                        break;
                }

                if (newCoefficients)
                {
                    {
                        // minimise lock scope, get<0>() needs to be a  compile time constant
                        juce::ScopedLock processLock (lock);

                        if (index == 0)
                            *filter.get<0>().state = *newCoefficients;
                        else if (index == 1)
                            *filter.get<1>().state = *newCoefficients;
                        else if (index == 2)
                            *filter.get<2>().state = *newCoefficients;
                        else if (index == 3)
                            *filter.get<3>().state = *newCoefficients;
                        else if (index == 4)
                            *filter.get<4>().state = *newCoefficients;
                        else if (index == 5)
                            *filter.get<5>().state = *newCoefficients;
                    }
                    newCoefficients->getMagnitudeForFrequencyArray (frequencies.data(),
                                                                    bands [index].magnitudes.data(),
                                                                    frequencies.size(), sampleRate);

                }
                updateBypassedStates();
            }
        }

        static std::vector<Band> createDefaultBands()
        {
            std::vector<Band> defaults;
            defaults.push_back (Band (TRANS ("Lowest"),    juce::Colours::blue,   HighPass,    1200.0f, 0.71f));
            defaults.push_back (Band (TRANS ("Low"),       juce::Colours::brown,  HighPass,   1200.0f, 0.71f));
            defaults.push_back (Band (TRANS ("Low Mids"),  juce::Colours::green,  Peak,       500.0f, 0.707f));
            defaults.push_back (Band (TRANS ("High Mids"), juce::Colours::coral,  Peak,      1000.0f, 0.707f));
            defaults.push_back (Band (TRANS ("High"),      juce::Colours::orange, LowPass, 1200.0f, 0.707f));
            defaults.push_back (Band (TRANS ("Highest"),   juce::Colours::red,    LowPass,  1200.0f, 0.707f));
            return defaults;
        }

        int soloed = -1;

        double sampleRate = 44100;
        juce::CriticalSection lock;
    };

private:
    Parameter *parameters = new Parameter();

    //==============================================================================//

    void update() {
        {
            CompressorProcessor &compressor = juce::dsp::get<compressorIndex>(chain);

            compressor.parameterChanged("inputgain",  parameters->compressorGain);
            compressor.parameterChanged("threshold",  parameters->compressorThreshold);
            compressor.parameterChanged("ratio",  parameters->compressorRatio);
            compressor.parameterChanged("knee",  parameters->compressKnee);
            compressor.parameterChanged("attack",  parameters->compressorAttack);
            compressor.parameterChanged("release",  parameters->compressorRelease);
            compressor.parameterChanged("mix",  parameters->compressorMix);

            juce::dsp::setBypassed<compressorIndex>(chain, !parameters->compressorEnabled);
        }

        {
            DelayProcessor &delayProcessor = juce::dsp::get<delayIndex>(chain);
            delayProcessor.updateMix(parameters->delayMix);
            delayProcessor.updateSubdivision(parameters->delaySubdivisionIndex);
            delayProcessor.updateFeedback(parameters->delayFeedback);
            delayProcessor.updateBpm(parameters->delayBpm);

            juce::dsp::setBypassed<delayIndex>(chain, !parameters->delayEnabled);
        }

        {
            ReverbProcessor &reverb = juce::dsp::get<reverbIndex>(chain);
            reverb.setRoomSize(parameters->reverbRoomSize);
            reverb.setMix(parameters->reverbMix);
            reverb.setPreDelay(parameters->reverPreDelay);
            reverb.setDamping(parameters->reverbDamp);
            reverb.setModDepth(parameters->reverModDepth);
            reverb.setModRate(parameters->reverbModRate);
            reverb.setHpfFreq(parameters->reverHpfFreq);
            reverb.setLpfFreq(parameters->reverLpfFreq);

            juce::dsp::setBypassed<reverbIndex>(chain, !parameters->reverbEnabled);
        }

        {
            Equalizer &equalizer = juce::dsp::get<equalizerIndex>(chain);

            for (int i = 0; i < parameters->eqParams.size(); ++i) {
                equalizer.parameterChanged(parameters->eqParams[i]->name,
                                           parameters->eqParams[i]->value);
            }

            juce::dsp::setBypassed<equalizerIndex>(chain, !parameters->eqEnabled);
        }

        juce::dsp::get<gainIndex>(chain).setGainLinear(parameters->outputGain);

        requiresUpdate.store(false);
    }

    juce::dsp::ProcessorChain<
            Equalizer,
            CompressorProcessor,
            DelayProcessor,
            ReverbProcessor,
            juce::dsp::Gain<float>> chain;

    //==============================================================================

    // We use this enum to index into the chain above
    enum ProcessorIndices {
        equalizerIndex,
        compressorIndex,
        delayIndex,
        reverbIndex,
        gainIndex
    };

    //==============================================================================

    std::atomic<bool> requiresUpdate{true};

    //==============================================================================
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WeJamminProcessor)
};
