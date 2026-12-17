#include <JuceHeader.h>

#include <memory>
#include <utility>
#include "DemoAudioEngine.h"
#include "AudioRecorder.h"
#include "WeJamminProcessor.h"
#include "Mixer/SequenceAudioSource.h"
#include "Metronome.h"
#include "MetronomePlayer.h"
#include "SampleVoicePlayer/SampleVoicePlayer.h"
#include "MasterChain.h"
#include "AudioLatencyDemo.h"

struct DemoAudioEngine::Pimpl : private juce::AudioIODeviceCallback,
                                private juce::TimeSliceThread,
                                private juce::AsyncUpdater {
    Pimpl() : TimeSliceThread("AudioFileReaderThread"),
    audioRecorder(), metronomePlayer(), sampleVoicePlayer() {
        fm.registerBasicFormats();
        startThread();
    }

    struct AudioEvent {
        int start;
        int end;
        int trackType;
        juce::String path;

    public:
        AudioEvent(juce::String path, const int start, const int end, const int trackType) {
            this->end = end;
            this->start = start;
            this->trackType = trackType;
            this->path = std::move(path);
        }
    };

    class MyArraySorter
    {
    public:
        static int compareElements(AudioEvent *a, AudioEvent *b)
        {
            if (a->start < b->start)
                return -1;
            else if (a->start > b->start)
                return 1;
            else
                return 0;
        }
    };

    ~Pimpl() override {
        audioRecorder.stopRecord();
        metronomePlayer.stopMetronome();
        sampleVoicePlayer.stopPlayer();

        stop();
        dm.closeAudioDevice();
        dm.removeAudioCallback(this);
        dm.removeAudioCallback(&metronomePlayer);
        dm.removeAudioCallback(&sampleVoicePlayer);
        dm.removeAudioCallback(&latencyTester);

        events = nullptr;
    }

    bool isRecording() const {
        return audioRecorder.isRecording();
    }

    void initialize() {

    }

    void cleanup(bool cleanTracks) {
        stop();

        if(cleanTracks) {
            events = new juce::OwnedArray<AudioEvent>();
            audioInput.removeAll();
        }

        dm.removeAudioCallback(this);
        dm.removeAudioCallback(&metronomePlayer);
        dm.removeAudioCallback(&sampleVoicePlayer);
    }

    void initializePlayer(double sR = 44100) {
        if(sR <= 0.0) sampleRate = 44100;
        else sampleRate = sR;

        juce::AudioDeviceManager::AudioDeviceSetup deviceSetup = juce::AudioDeviceManager::AudioDeviceSetup();

        deviceSetup.sampleRate = sR;

        dm.initialise(
                2,            // numInputChannelsNeeded
                2,            // numOutputChannelsNeeded
                nullptr,      // XML
                true,         // selectDefaultDeviceOnFailure
                juce::String(),     // preferredDefaultDeviceName
                &deviceSetup             // preferredSetupOptions
        );

        dm.addAudioCallback(this);
        dm.addAudioCallback(&metronomePlayer);
        dm.addAudioCallback(&sampleVoicePlayer);
        dm.addAudioCallback(&latencyTester);
    }

    juce::AudioFormatReader *createReader(const char *urlOfFileToPlay) {
        juce::String fileChar = "file://";

        juce::String path = juce::String(urlOfFileToPlay);

        juce::URL fileToLoad = juce::URL(path);

        if (!path.contains(fileChar)) {
            fileChar.append(path, path.length() + 1);
            fileToLoad = juce::URL(fileChar);
        }

        std::unique_ptr<juce::AudioFormatReader> reader;

        if (fileToLoad.isLocalFile()) {
            reader.reset(fm.createReaderFor(fileToLoad.getLocalFile()));
        } else {
            reader.reset(fm.createReaderFor(fileToLoad.createInputStream(false)));
        }

        return reader.release();
    }

    void addTrackToPlay(const char *file, long trackOffset, long sourceEnd, float bpm, int trackType) {
        auto reader = createReader(file);

        int trackIndex = audioInput.addAudioEvent(reader,
                                                  int((float (trackOffset / 1000.0)) * reader->sampleRate),
                                                  (int) (float ((sourceEnd) / 1000.0) * reader->sampleRate),
                                                  reader->sampleRate, 1, bpm, trackType);
        events->insert(trackIndex, new AudioEvent(file,
                                                  int((float (trackOffset / 1000.0)) * reader->sampleRate),
                                                  int(float (sourceEnd / 1000.0) * reader->sampleRate), trackType));
    }

    void removeTrack(__attribute__((unused)) int arrIndex, int trackIndex) {
        audioInput.removeAudioEvent(trackIndex);
        events->remove(trackIndex);
    }

    int updateTrack(int trackIndex, long trackOffset, long sourceEnd) {
        if(trackIndex >= 0 && trackIndex < 2) {
            double sR = audioInput.getEventPointer(trackIndex)->sourceReader->sampleRate;
            if(sR == 0) sR = 44100;

            audioInput.updateAudioEvent(trackIndex, int((float (trackOffset / 1000.0)) * sR),
                                        (int) (float ((sourceEnd) / 1000.0) * sR));

            events->getUnchecked(trackIndex)->start = int((float (trackOffset / 1000.0)) * sR);
            events->getUnchecked(trackIndex)->end = int(float (sourceEnd / 1000.0) * sR);
        }

        return -1;
    }

    void sortTracks() {
        audioInput.sortAudioTracks();
        MyArraySorter sorter;
        events->sort(sorter);
    }

    void play() {
        playFile = true;
    }

    void stop() {
        subSample = 0;
        totalNumSamples = 0;

        playFile = false;
    }

    void pause() {
        playFile = false;
    }

    void resume() {
        playFile = true;
    }

    void handleAsyncUpdate() override {
        if (playbackFinishedCallback != nullptr)
            playbackFinishedCallback();
    }

    void setRecordFile(const juce::String &recordPath) {
        audioRecorder.setRecordingPath(recordPath);
    }

    void audioDeviceIOCallback(const float **inputChannelData, int inChannels, float **outputs,
                               int outChannels, int n) override {

        jassert(outChannels == 2);

        if(playFile) {
            juce::AudioSampleBuffer outputAudio(outputs, 2, n);
            audioInput.getNextAudioBlock(juce::AudioSourceChannelInfo(outputAudio));
        } else {
            for (int i = 0; i < outChannels; ++i)
                if (outputs[i] != nullptr)
                    juce::FloatVectorOperations::clear(outputs[i], n);
        }

        if (audioRecorder.recordAudio) {
            const juce::ScopedLock sl(audioRecorder.writerLock);

            if (audioRecorder.activeWriter.load() != nullptr && inputChannelData != nullptr) {
                audioRecorder.activeWriter.load()->write(inputChannelData, n);
            }
        }
    }

    double getDeviceSampleRate() {
        return sampleRate;
    }

    void audioDeviceAboutToStart(juce::AudioIODevice *device) override {
        maxSamples = device->getCurrentBufferSizeSamples();

        if(sampleRate == 0) sampleRate = 44100;

        audioRecorder.setSampleRate(sampleRate,device->getActiveInputChannels().getHighestBit() + 1);
        audioInput.prepareToPlay(maxSamples, sampleRate);
    }

    void setCurrentPosition(double newPos) {
        audioInput.setNextReadPosition(newPos * sampleRate);
    }

    double getCurrentPosition() const {
        return (audioInput.getNextReadPosition() / sampleRate) * 1000;
    }

    double getDurationInSec() const {
        if (sampleRate > 0.0)
            return (double) audioInput.getTotalLength() / sampleRate;

        return 0.0;
    }

    double getDurationInMilli() const {
        return getDurationInSec() * 1000;
    }

    void audioDeviceStopped() override {
        audioInput.releaseResources();
    }

    void disableFilter(int trackIndex, int index) const {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
            audioInput.getEventPointer(trackIndex)->processor->changeFilterStatus(index, false);

        sampleVoicePlayer.getProcessor()->changeFilterStatus(index, false);
    }

    void enableFilter(int trackIndex, int index) const {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
            audioInput.getEventPointer(trackIndex)->processor->changeFilterStatus(index, true);
        sampleVoicePlayer.getProcessor()->changeFilterStatus(index, true);
    }

    int currentGainTrack(int trackIndex) {
        int percentage = 0;

        if (audioInput.getEventPointer(trackIndex) != nullptr)
        {
            float gain = juce::Decibels::gainToDecibels(audioInput.getEventPointer(trackIndex)->processor->currentGainTrack(), audioInput.getEventPointer(trackIndex)->processor->getMinGainDb());
            percentage = (int) getPercentageFromGain(trackIndex, gain);
        }

        return percentage;
    }

    float getGainFromPercentage(int trackIndex, float percentage) {
        float gain = 0.0;

        if (audioInput.getEventPointer(trackIndex) != nullptr) {
            float max = audioInput.getEventPointer(trackIndex)->processor->getMaxGainDb();
            float min = audioInput.getEventPointer(trackIndex)->processor->getMinGainDb();

            gain = int (min + ((percentage * (max - min)) / 100));
        }

        return gain;
    }

    float getPercentageFromGain(int trackIndex, float gain) {
        float percentage = 0.0;

        if (audioInput.getEventPointer(trackIndex) != nullptr)
        {
            float max = audioInput.getEventPointer(trackIndex)->processor->getMaxGainDb();
            float min = audioInput.getEventPointer(trackIndex)->processor->getMinGainDb();
            percentage = int (((gain - min) * 100) / (max - min));
        }

        return percentage;
    }

    void setDefaultGain(int trackIndex) {
        float gain = 0.0f;

        if (audioInput.getEventPointer(trackIndex) != nullptr)
        {
            int type = audioInput.getEventPointer(trackIndex)->trackType;

            if(type == SequenceAudioSource::VOICE)
            {
                gain = -5.0f;
            }
            else
            {
                gain = -22.0f;
            }
        }

        audioInput.getEventPointer(trackIndex)->processor->setCurrentGainTrack(juce::Decibels::decibelsToGain(gain, audioInput.getEventPointer(trackIndex)->processor->getMinGainDb()));
    }

    void setCurrentGainTrack(int trackIndex, float percentage) {
        if (audioInput.getEventPointer(trackIndex) != nullptr) {
            float gain = getGainFromPercentage(trackIndex, percentage);
            audioInput.getEventPointer(trackIndex)->processor->setCurrentGainTrack(juce::Decibels::decibelsToGain(gain, audioInput.getEventPointer(trackIndex)->processor->getMinGainDb()));
        }
    }

    void changeParam(int trackIndex, int filterIndex, int paramIndex, const char *paramId, float value) {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
        {
            if(filterIndex == 0)
            {
                setCurrentGainTrack(trackIndex, value);
            } else
                audioInput.getEventPointer(trackIndex)->processor->changeFilterParam(filterIndex,
                                                                                 paramIndex,
                                                                                 paramId, value);
        }

        if(filterIndex == 0) sampleVoicePlayer.getProcessor()->changeFilterParam(filterIndex,
                                                                paramIndex,
                                                                paramId, (value * 2 / 100));
        else  sampleVoicePlayer.getProcessor()->changeFilterParam(filterIndex,
                                                            paramIndex,
                                                            paramId, value);
    }

    void changeEqType(int trackIndex, const char *paramId, int newValue) const {

    }

    void changeEqValues(int trackIndex, const char *paramId, float newValue) const {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
            audioInput.getEventPointer(trackIndex)->processor->changeEqValues(paramId, newValue);
        sampleVoicePlayer.getProcessor()->changeEqValues(paramId, newValue);
    }

    void changeEqActiveState(int trackIndex, const char *paramId, bool newValue) const {

    }

    void resetAll(int trackIndex) const {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
            audioInput.getEventPointer(trackIndex)->processor->reset();
        sampleVoicePlayer.getProcessor()->reset();
    }

    void disableAll(int trackIndex) {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
            audioInput.getEventPointer(trackIndex)->processor->disableAll();
        sampleVoicePlayer.getProcessor()->disableAll();
    }

    void enableAll(int trackIndex) const {
        if (audioInput.getEventPointer(trackIndex) != nullptr)
            audioInput.getEventPointer(trackIndex)->processor->enableAll();
        sampleVoicePlayer.getProcessor()->enableAll();
    }

    void setSoloedIndex(int soloedIndex) {
        audioInput.setSoloedIndex(soloedIndex);
    }

    int *getSamplesFromWav(const char *input, int &total) {
        auto reader = createReader(input);
        juce::int64 totalSamples = reader->lengthInSamples;
        unsigned int channels = reader->numChannels;
        double sR = reader->sampleRate;

        const int numSubSamples = int(0.1 * sR); // how many input samples go onto one pixel.
        int readSamples = 0;

        total = int(totalSamples / numSubSamples) + 1;
        int *samples = new int[total];

        int i = 0;

        tempBuffer.setSize(juce::jmax(1, (int) channels),
                           numSubSamples);

        while (readSamples <= totalSamples) {
            reader->read(&tempBuffer, 0, numSubSamples, readSamples,
                         true, true);
            samples[i] = (int) juce::jmap(
                    tempBuffer.getMagnitude(0, numSubSamples),
                    0.0f, 1.0f,
                    0.0f, 22760.0f);
            readSamples += numSubSamples;
            ++i;
        }

        return samples;
    }

    long getTotalTimeWav(const char *input) {
        auto reader = createReader(input);
        int totalSamples = reader->lengthInSamples;

        double sR = reader->sampleRate;
        if(sR == 0) sR = 44100;

        return (totalSamples / sR) * 1000;
    }

    double getSampleRateWav(const char *input) {
        auto reader = createReader(input);
        return reader->sampleRate;
    }

    double getWavDuration(const char *input) {
        auto reader = createReader(input);
        if(reader->sampleRate > 0) return reader->lengthInSamples / reader->sampleRate;
        else return 0.0;
    }

    double getChannel(const char *input) {
        auto reader = createReader(input);
        return reader->numChannels;
    }

    int getTotalSamplesWav(const char *input) {
        auto reader = createReader(input);
        return reader->lengthInSamples;
    }

    void offlineProcessing(const juce::String &output) {
        int channels = numChannels;
        juce::AudioSampleBuffer mainBuffer;
        juce::AudioBuffer<float> _tempBuffer;
        int samplesToRead = 0;

        for (int i = 0; i < events->size(); ++i) {
            if(events->getUnchecked(i)->trackType == SequenceAudioSource::VOICE)
                samplesToRead = events->getUnchecked(i)->end;
        }

        juce::int64 totalSamples = audioInput.getTotalLength();
        mainBuffer.setSize(channels, (int) totalSamples);

        for (int i = 0; i < events->size(); ++i) {
            auto reader = createReader(events->getUnchecked(i)->path.toRawUTF8());

            sampleRate = reader->sampleRate;
            if(sampleRate <= 0) sampleRate = 44100;

            juce::int64 startOffset = events->getUnchecked(i)->start;

            juce::int64 readPointer = 0;

            if(samplesToRead < maxSamples) maxSamples = samplesToRead;

            _tempBuffer.setSize(channels, maxSamples);

            audioInput.getEventPointer(i)->processor->setChannelLayoutOfBus(false,0,juce::AudioChannelSet::disabled());

            int64_t no_of_samples_left = samplesToRead;

            while (no_of_samples_left > 0) {
                int64_t no_of_samples_to_read = (no_of_samples_left > maxSamples) ? maxSamples : no_of_samples_left;

                reader->read(&_tempBuffer, 0,
                             no_of_samples_to_read, readPointer, true,
                             true);  // Fill tempbuffer with all data

                audioInput.getEventPointer(i)->processor->processOffline(_tempBuffer, channels);

                for (int chan = 0; chan < channels; ++chan)
                    mainBuffer.addFrom(chan,
                                       int(startOffset + readPointer),
                                       _tempBuffer, chan,
                                       0, no_of_samples_to_read);

                _tempBuffer.clear();

                no_of_samples_left -= no_of_samples_to_read;
                readPointer += no_of_samples_to_read;
            }

            audioInput.getEventPointer(i)->processor->setChannelLayoutOfBus(false,
                                                                            0,
                                                                            juce::AudioChannelSet::stereo());
        }

        std::unique_ptr<juce::AudioFormatWriter> pWriter;
        juce::WavAudioFormat wav;

        pWriter.reset(wav.createWriterFor(new juce::FileOutputStream(output),
                                          sampleRate, channels,
                                          (int) 32, NULL,
                                          0));

        if (pWriter != nullptr) {
            pWriter->writeFromAudioSampleBuffer(mainBuffer, 0, totalSamples);
        }
    }

    void masterAFile(const juce::String &input, const juce::String &output) {
        auto sourceReader = createReader(input.toRawUTF8());

        float leftMax, leftMin, rightMax, rightMin;
        sourceReader->readMaxLevels(0, sourceReader->lengthInSamples, leftMin, leftMax,rightMin, rightMax);

        float max = leftMax;
        if(abs(juce::Decibels::gainToDecibels(leftMax)) < abs(juce::Decibels::gainToDecibels(rightMax)))
            max = rightMax;

        auto processor = new MasterChain();

        processor->setRateAndBufferSizeDetails(sourceReader->sampleRate, maxSamples);
        processor->prepareToPlay(sourceReader->sampleRate, maxSamples);

        processor->disableAll();

        float gainDB = float (-1 - (int) juce::Decibels::gainToDecibels(max));
        processor->setCurrentGainTrack(juce::Decibels::decibelsToGain(gainDB));

        processor->changeFilterParam(1, 0, "", -4);
        processor->changeFilterParam(1, 1, "", 3);
        processor->changeFilterParam(1, 2, "", 14);
        processor->changeFilterParam(1, 3, "", 51);
        processor->changeFilterParam(1, 4, "", 0.7);
        processor->changeFilterParam(1, -1, "", 1);


        juce::WavAudioFormat wav;
        std::unique_ptr<juce::AudioFormatWriter> pWriter;

        pWriter.reset(wav.createWriterFor(new juce::FileOutputStream(juce::String(output)),
                                          sourceReader->sampleRate,
                                          sourceReader->numChannels,
                                          (int) 32, NULL,
                                          0));

        juce::AudioSampleBuffer mainBuffer((int) sourceReader->numChannels,
                                           (int) maxSamples);

        int64_t totalSamples = sourceReader->lengthInSamples, totalRead = 0;

        processor->setChannelLayoutOfBus(false,0,juce::AudioChannelSet::disabled());

        while (totalRead < totalSamples) {
            int64_t no_of_samples_left = totalSamples - totalRead;
            no_of_samples_left = (no_of_samples_left > maxSamples) ? maxSamples : no_of_samples_left;

            sourceReader->read(&mainBuffer, 0,
                          no_of_samples_left, totalRead, true,
                          true);  // Fill mainBuffer with all data

            processor->processOffline(mainBuffer, (int) sourceReader->numChannels);
            pWriter->writeFromAudioSampleBuffer(mainBuffer, 0, no_of_samples_left);

            mainBuffer.clear();

            totalRead += no_of_samples_left;
        }

        processor->setChannelLayoutOfBus(false,0,juce::AudioChannelSet::stereo());
    }

    void offlineProcessingWithoutEffect(const juce::String &output) {
        int channels = numChannels;
        juce::AudioSampleBuffer mainBuffer;
        juce::AudioBuffer<float> _tempBuffer;
        int samplesToRead = 0;

        if(events->size() > 1) {
            for (int i = 0; i < events->size(); ++i) {
                if(events->getUnchecked(i)->trackType == SequenceAudioSource::VOICE)
                    samplesToRead = events->getUnchecked(i)->end;
            }
        }

        juce::int64 totalSamples = audioInput.getTotalLength();
        mainBuffer.setSize(channels, (int) totalSamples);

        for (int i = 0; i < events->size(); ++i) {
            auto reader = createReader(events->getUnchecked(i)->path.toRawUTF8());

            sampleRate = reader->sampleRate;
            if(sampleRate <= 0) sampleRate = 44100;

            juce::int64 startOffset = events->getUnchecked(i)->start;

            juce::int64 readPointer = 0;

            if(samplesToRead < maxSamples) maxSamples = samplesToRead;

            _tempBuffer.setSize(channels, maxSamples);

            int64_t no_of_samples_left = samplesToRead;

            while (no_of_samples_left > 0) {
                int64_t no_of_samples_to_read = (no_of_samples_left > maxSamples) ? maxSamples : no_of_samples_left;

                reader->read(&_tempBuffer, 0,
                             no_of_samples_to_read, readPointer, true,
                             true);  // Fill tempbuffer with all data

                for (int chan = 0; chan < channels; ++chan)
                    mainBuffer.addFrom(chan,
                                       int(startOffset + readPointer),
                                       _tempBuffer, chan,
                                       0, no_of_samples_to_read);

                _tempBuffer.clear();

                no_of_samples_left -= no_of_samples_to_read;
                readPointer += no_of_samples_to_read;
            }
        }

        std::unique_ptr<juce::AudioFormatWriter> pWriter;
        juce::WavAudioFormat wav;

        pWriter.reset(wav.createWriterFor(new juce::FileOutputStream(output),
                                          sampleRate, channels,
                                          (int) 32, NULL,
                                          0));

        if (pWriter != nullptr) {
            pWriter->writeFromAudioSampleBuffer(mainBuffer, 0, totalSamples);
        }
    }

    void startMetronome() {
        metronomePlayer.startMetronome();
    }

    void stopMetronome() {
        metronomePlayer.stopMetronome();
    }

    void setMetronomeBpm(double bpm) {
        metronomePlayer.setMetronomeBpm(bpm);
    }

    void startLatencyTest() {
        latencyTester.beginTest();
    }

    void stopLatencyTest() {
        latencyTester.stop();
    }

    void playSampleVoice() {
        sampleVoicePlayer.startPlayer();
    }

    void stopSampleVoice() {
        sampleVoicePlayer.stopPlayer();
    }

    std::function<void()> playbackFinishedCallback;
    __attribute__((unused)) std::function<void(double curSamples)> playbackProgressCallback;

    juce::AudioFormatManager fm;
    juce::AudioDeviceManager dm;

    AudioRecorder audioRecorder{};
    MetronomePlayer metronomePlayer{};
    SampleVoicePlayer sampleVoicePlayer{};
    LatencyTester latencyTester{};

    SequenceAudioSource audioInput{};

    juce::OwnedArray<AudioEvent> *events = new juce::OwnedArray<AudioEvent>;

    double sampleRate = 44100;
    __unused bool playFile = false;
    juce::int64 totalNumSamples = 0, subSample = 0;

    int numChannels = 2, maxSamples = 0;
    juce::AudioBuffer<float> tempBuffer;

    __unused std::function<void(double amplitude)> recordingSamplesCallback;
};

DemoAudioEngine::DemoAudioEngine() : pimpl (new Pimpl)   {}
DemoAudioEngine::~DemoAudioEngine()                      { delete pimpl; pimpl = nullptr; }
void DemoAudioEngine::play()                             { pimpl->play(); }
void DemoAudioEngine::cleanup(bool isTrackClean)                       { pimpl->cleanup(isTrackClean); }

void DemoAudioEngine::initialize(double sR)                       { pimpl->initializePlayer(sR); }
void DemoAudioEngine::addTrackToPlay(const char* file, long trackOffset, long sourceEnd, float bpm, int trackType)                       { pimpl->addTrackToPlay(file, trackOffset, sourceEnd, bpm, trackType); }
int DemoAudioEngine::updateTrack(int trackIndex, long trackOffset, long sourceEnd)                       { return pimpl->updateTrack(trackIndex, trackOffset, sourceEnd); }
void DemoAudioEngine::removeTrack(int index, int trackIndex)                       { return pimpl->removeTrack(index, trackIndex); }
void DemoAudioEngine::stop()                             { pimpl->stop(); }
void DemoAudioEngine::pause()                            { pimpl->pause(); }
void DemoAudioEngine::resume()                           { pimpl->resume(); }
void DemoAudioEngine::sortTracks()                           { pimpl->sortTracks(); }
void DemoAudioEngine::setPlaybackFinishedCallback(std::function<void()> cb) { pimpl->playbackFinishedCallback = std::move(cb); }
double DemoAudioEngine::getCurrentPosition()             { return pimpl->getCurrentPosition(); }
double DemoAudioEngine::getDurationInSec()               { return pimpl->getDurationInSec(); }
double DemoAudioEngine::getDurationInMilli()             { return pimpl->getDurationInMilli(); }
void DemoAudioEngine::setCurrentPosition(double pos)                      { pimpl->setCurrentPosition(pos); }

void DemoAudioEngine::disableFilter(int trackIndex, int index)           { pimpl->disableFilter(trackIndex, index); }
void DemoAudioEngine::enableFilter(int trackIndex, int index)            { pimpl->enableFilter(trackIndex, index); }

void DemoAudioEngine::disableAll(int trackIndex)                       { pimpl->disableAll(trackIndex); }
void DemoAudioEngine::enableAll(int trackIndex)                        { pimpl->enableAll(trackIndex); }
void DemoAudioEngine::resetAll(int trackIndex)                         { pimpl->resetAll(trackIndex); }
void DemoAudioEngine::setSoloedIndex(int trackIndex)                         { pimpl->setSoloedIndex(trackIndex); }

void DemoAudioEngine::changeEqType(int trackIndex, const char *paramId, int newValue)                         { pimpl->changeEqType(trackIndex, paramId, newValue); }
void DemoAudioEngine::changeEqValues(int trackIndex, const char *paramId, float newValue)                         { pimpl->changeEqValues(trackIndex, paramId, newValue); }
void DemoAudioEngine::changeEqActiveState(int trackIndex, const char *paramId, bool newValue)                         { pimpl->changeEqActiveState(trackIndex, paramId, newValue); }

void DemoAudioEngine::changeParam(int trackIndex, int filterIndex, int paramIndex, const char *paramId, float value)           { pimpl->changeParam(trackIndex, filterIndex, paramIndex, paramId, value); }
void DemoAudioEngine::offlineProcessing(const juce::String& output)                      { pimpl->offlineProcessing(output); }
void DemoAudioEngine::mastering(const juce::String& input, const juce::String& output)                      { pimpl->masterAFile(input, output); }

void DemoAudioEngine::offlineProcessingWithoutFilter(const juce::String& output)                      { pimpl->offlineProcessingWithoutEffect(output); }
int* DemoAudioEngine::getSamplesFromWav(const char* file, int& total)                       { return pimpl->getSamplesFromWav(file, total); }
long DemoAudioEngine::getTotalTimeWav(const char* file)                       { return pimpl->getTotalTimeWav(file); }
double DemoAudioEngine::getSampleRateWav(const char* file)                       { return pimpl->getSampleRateWav(file); }
double DemoAudioEngine::getWavDuration(const char* file)                       { return pimpl->getWavDuration(file); }
double DemoAudioEngine::getChannel(const char* file)                       { return pimpl->getChannel(file); }
int DemoAudioEngine::getTotalSamplesWav(const char* file)                       { return pimpl->getTotalSamplesWav(file); }
double DemoAudioEngine::getDeviceSampleRate()                       { return pimpl->getDeviceSampleRate(); }
float DemoAudioEngine::currentGainTrack(int trackIndex)                       { return pimpl->currentGainTrack(trackIndex); }
void DemoAudioEngine::setDefaultGain(int trackIndex)                       { pimpl->setDefaultGain(trackIndex); }

void DemoAudioEngine::startMetronome()                       { pimpl->startMetronome(); }
void DemoAudioEngine::stopMetronome()                       { pimpl->stopMetronome(); }
void DemoAudioEngine::setMetronomeBpm(int bpm)                       { pimpl->setMetronomeBpm(bpm); }

void DemoAudioEngine::playSampleVoice()                       { pimpl->playSampleVoice(); }
void DemoAudioEngine::stopSampleVoice()                       { pimpl->stopSampleVoice(); }

void DemoAudioEngine::switchRecordState(const bool state)                             { pimpl->audioRecorder.switchRecordState(state); }
void DemoAudioEngine::stopRecord()                             { pimpl->audioRecorder.stopRecord(); }
void DemoAudioEngine::startRecord()                             { pimpl->audioRecorder.startRecord(); }
bool DemoAudioEngine::isRecording()                             { return pimpl->isRecording(); }
bool DemoAudioEngine::isRecordPaused()                             { return pimpl->audioRecorder.isRecording(); }

void DemoAudioEngine::setRecordFile(const juce::String& recordPath)                             { pimpl->audioRecorder.setRecordingPath(recordPath); }
void DemoAudioEngine::setRecordSamplesListener(std::function<void(double amplitude)> cb) { pimpl->recordingSamplesCallback = std::move(cb); }
void DemoAudioEngine::setPlaybackProgressListener(std::function<void(double curSamples)> cb) { pimpl->playbackProgressCallback = std::move(cb); }
void DemoAudioEngine::setLatencyTestCompleteListener(std::function<void(double latency)> cb) { pimpl->latencyTester.setOnCompleteListener(cb); }
void DemoAudioEngine::setLatencyTestProgressListener(std::function<void(double progress)> cb) { pimpl->latencyTester.setOnProgressListener(cb); }
void DemoAudioEngine::startLatencyTest() { pimpl->latencyTester.beginTest(); }
void DemoAudioEngine::stopLatencyTest() { pimpl->latencyTester.stop(); }