package com.wedigit.wejammin;

import android.os.Handler;
import android.os.Looper;
import android.util.Log;

import com.facebook.react.bridge.ReactApplicationContext;
import com.facebook.react.bridge.ReactContextBaseJavaModule;
import com.facebook.react.bridge.ReactMethod;

import org.jetbrains.annotations.NotNull;

import java.util.Objects;

public final class WejamminAudio extends ReactContextBaseJavaModule {
    private final DemoAudioEngine demoAudioEngine;

    @NotNull
    public String getName() {
        return "WejamminAudio";
    }

    @ReactMethod
    public void initializeEngine(double sampleRate) {
        this.demoAudioEngine = DemoAudioEngine();
        if(this.demoAudioEngine != null) this.demoAudioEngine.initialize(sampleRate);
    }

    public WejamminAudio(ReactApplicationContext reactContext) {
        this.demoAudioEngine = demoAudioEngine;
    }

    public void addTrackToPlayer(String uriToPlay, long trackOffset, long sourceEnd, int trackType) {
        if(this.demoAudioEngine != null) this.demoAudioEngine.addTrackToPlayer(uriToPlay, trackOffset, sourceEnd, trackType);   
    }

    public void play() {
        if(this.demoAudioEngine != null) this.demoAudioEngine.play();   
    }

    public void pause() {
        if(this.demoAudioEngine != null) this.demoAudioEngine.pause();   
    }

    public void stop() {
        if(this.demoAudioEngine != null) this.demoAudioEngine.stop();   
    }

    public void resume() {
        if(this.demoAudioEngine != null) this.demoAudioEngine.resume();   
    }

    public double getDurationInMilli() {
        if(this.demoAudioEngine != null) return this.demoAudioEngine.getDurationInMilli();
        else return 0.0;
    }

    public double getCurrentPosition() {
        if(this.demoAudioEngine != null) return this.demoAudioEngine.getCurrentPosition();
        else return 0.0;
    }

    public void setCurrentPosition(double position) {
        if(this.demoAudioEngine != null) this.demoAudioEngine.setCurrentPosition(position);
    }

    public void setRecordFile(String path) {
        if(this.demoAudioEngine != null) this.demoAudioEngine.setRecordFile(path);
    }

    public void startRecord() {
        if(this.demoAudioEngine != null) this.demoAudioEngine.startRecord();
    }

    public void stopRecord() {
        if(this.demoAudioEngine != null) this.demoAudioEngine.stopRecord();
    }

    public boolean isRecording() {
        if(this.demoAudioEngine != null) return this.demoAudioEngine.isRecording();
        else return false;
    }
}
