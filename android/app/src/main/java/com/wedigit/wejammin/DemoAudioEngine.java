package com.wedigit.wejammin;

import android.content.Context;

public class DemoAudioEngine
{
    public interface Listener {
        void filePlaybackFinished();
        void fileProgress(double curSamples);
    }

    public interface RecordingListener {
        void onRecordingSamples(double amplitude);
    }

    static  {
        System.loadLibrary("DemoAudioEngine");
    }

    //==============================================================================

    public DemoAudioEngine()
    {
        super();
    }

    public void setupAudioEngine(Context context) {
        constructAudioEngine(context);
    }

    @Override
    public void finalize() throws java.lang.Throwable
    {
        setListener (null);
        destroyAudioEngine();
        super.finalize();
    }

    //==============================================================================
    public native void initialize(double sampleRate);
    public native void cleanup(boolean cleanTrack);

    public native void addTrackToPlayer(String uriToPlay, long trackOffset, long sourceEnd, int trackType);
    public native int updateTrack(int trackIndex, long trackOffset, long sourceEnd);
    public native void removeTrack(int arrIndex, int trackIndex);
    public native void play();
    public native void stop();
    public native void pause();
    public native void resume();
    public native double getCurrentPosition();
    public native double getDurationInMilli();
    public native double getDurationInSec();
    public native void setCurrentPosition(double position);
    public native void setDefaultGain(int trackIndex);

    public native void startMetronome();
    public native void stopMetronome();
    public native void setMetronomeBpm(double bpm);

    public native void playSampleVoice();
    public native void stopSampleVoice();

    public native void setRecordFile(String path);
    public native void stopRecord();
    public native void startRecord();
    public native boolean isRecording();
    public native boolean isRecordPaused();
    public native void sortTracks();

    public native void changeRecordState(boolean state);

    //=============================================================================

    public native void disableFilter(int trackIndex, int index);
    public native void enableFilter(int trackIndex, int index);
    public native void enableAllFilters(int trackIndex);
    public native void disableAllFilters(int trackIndex);
    public native void resetAll(int trackIndex);
    public native void setSoloedIndex(int trackIndex);

    public native void changeFilterParam(int trackIndex, int filterIndex, int paramIndex, String paramId, float value);

    public native void changeEqType(int trackIndex, String param, int value);
    public native void changeEqValues(int trackIndex, String param, float value);
    public native void changeEqActiveState(int trackIndex, String param, boolean value);

    public native float getCurrentGain(int trackIndex);


    public native void offlineProcessing(String output);

    public native int[] getSamplesFromWav(String input);
    public native long getTotalTimeWav(String input);
    public native double getSampleRateWav(String input);
    public native int getTotalSamplesWav(String input);
    public native double getChannel(String input);
    public native double getDeviceSampleRate();

    //==============================================================================
    private native void constructAudioEngine(Context context);
    private native void destroyAudioEngine();


    //==============================================================================
    private void invokeFilePlaybackFinishedListener()
    {
        invokeListener();
    }

    //==============================================================================
    public void setListener(Listener listenerToAdd)
    {
        this.listener = listenerToAdd;
    }

    private void invokeListener()
    {
        if (listener != null)
        {
            listener.filePlaybackFinished();
        }
    }

    public void setRecordListener(RecordingListener listenerToAdd)
    {
        this.recordListener =  listenerToAdd;
    }

    private void invokeRecordListener(double amplitude) {
        if (recordListener != null)
            recordListener.onRecordingSamples(amplitude);
    }

    private void invokeFilePlaybackProgressListener(double curSamples) {
        if (listener != null)
            listener.fileProgress(curSamples);
    }

    //==============================================================================
    private final long cppCounterpartInstance = 0;

    private Listener listener = null;
    private RecordingListener recordListener = null;
}

