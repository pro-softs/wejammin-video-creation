#pragma once

#include <functional>
#include "WeJamminProcessor.h"

class DemoAudioEngine
{
public:
    //==============================================================================
    DemoAudioEngine();
    ~DemoAudioEngine();

    //==============================================================================
    void initialize(double sR);
    void cleanup(bool isTrackClean);

    void addTrackToPlay(const char *file, long trackOffset, long sourceEnd, float bpm, int trackType);
    void sortTracks();

    int updateTrack(int trackIndex, long trackOffset, long sourceEnd);

    void removeTrack(int index, int trackIndex);

    void play();
    void stop();

    double getCurrentPosition();
    double getDurationInMilli();
    double getDurationInSec();
    void setCurrentPosition(double pos);

    void disableFilter(int trackIndex, int index);
    void enableFilter(int trackIndex, int index);
    void changeParam(int trackIndex, int filterIndex, int paramIndex, const char *paramId, float value);
    void changeEqType(int trackIndex, const char *paramId, int newValue);
    void changeEqValues(int trackIndex, const char *paramId, float newValue);
    void changeEqActiveState(int trackIndex, const char *paramId, bool newValue);
    void setSoloedIndex(int trackIndex);
    float currentGainTrack(int trackIndex);
    void setDefaultGain(int trackIndex);

    double getDeviceSampleRate();

    void enableAll(int trackIndex);
    void disableAll(int trackIndex);
    void resetAll(int trackIndex);

    //==============================================================================
    void pause();
    void resume();

    void setPlaybackFinishedCallback (std::function<void()>); // 2
    void setRecordSamplesListener (std::function<void(double amplitude)>); // 2
    void setPlaybackProgressListener (std::function<void(double curSamples)>); // 2

    void setLatencyTestCompleteListener (std::function<void(double latency)>);
    void setLatencyTestProgressListener(std::function<void(double progress)>);

    void offlineProcessing(const juce::String &output);
    void mastering(const juce::String &input, const juce::String &output);

    void offlineProcessingWithoutFilter(const juce::String &output);

    int* getSamplesFromWav(const char *file, int& total);
    long getTotalTimeWav(const char *file);
    double getSampleRateWav(const char *file);
    double getWavDuration(const char* file);
    double getChannel(const char *file);
    int getTotalSamplesWav(const char *file);

    void startLatencyTest();
    void stopLatencyTest();

    void stopRecord();
    void startRecord();
    bool isRecording();
    bool isRecordPaused();
    void switchRecordState(const bool state);
    void setRecordFile(const juce::String &recordPath);

    void startMetronome();

    void stopMetronome();

    void setMetronomeBpm(int bpm);

    void playSampleVoice();
    void stopSampleVoice();
    //==============================================================================
    DemoAudioEngine(const DemoAudioEngine&) = delete;
    DemoAudioEngine(DemoAudioEngine&&) = delete;
    DemoAudioEngine& operator=(const DemoAudioEngine&) = delete;
    DemoAudioEngine& operator=(DemoAudioEngine&&) = delete;
private:
    struct Pimpl;
    Pimpl* pimpl;
};
