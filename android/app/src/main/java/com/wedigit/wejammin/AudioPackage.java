package com.wedigit.wejammin;

import android.view.View;
import com.facebook.react.ReactPackage;
import com.facebook.react.bridge.NativeModule;
import com.facebook.react.bridge.ReactApplicationContext;
import com.facebook.react.uimanager.ReactShadowNode;
import com.facebook.react.uimanager.ViewManager;

import org.jetbrains.annotations.NotNull;

import java.util.ArrayList;
import java.util.Collection;
import java.util.List;

import kotlin.collections.CollectionsKt;
import kotlin.jvm.internal.Intrinsics;

public final class AudioPackage implements ReactPackage {
    DemoAudioEngine demoAudioEngine;

    public AudioPackage(DemoAudioEngine demoAudioEngine) {
        this.demoAudioEngine = demoAudioEngine;
    }

    @NotNull
    public List createViewManagers(@NotNull ReactApplicationContext reactContext) {
        Intrinsics.checkNotNullParameter(reactContext, "reactContext");
        return (List)(new ArrayList());
    }

    @NotNull
    public List createNativeModules(@NotNull ReactApplicationContext reactContext) {
        Intrinsics.checkNotNullParameter(reactContext, "reactContext");
        return CollectionsKt.toMutableList((Collection)CollectionsKt.listOf(new WejamminAudio(reactContext, demoAudioEngine)));
    }
}
