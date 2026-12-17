#if JUCE_ANDROID

// Ensure that JUCE also includes some jni helpers
#define JUCE_CORE_INCLUDE_JNI_HELPERS 1

#include <JuceHeader.h>
#include "DemoAudioEngine.h"

namespace juce
//==============================================================================
static void setCppInstance(JNIEnv* env, jobject javaInstance, DemoAudioEngine* cppInstance);
static DemoAudioEngine* getCppInstance (JNIEnv* env, jobject javaInstance);

//==============================================================================
class DemoAudioEngineAndroidBindings
{
    public:
    DemoAudioEngineAndroidBindings (jobject javaInstance)
    {
        javaCounterpartInstance = juce::getEnv()->NewWeakGlobalRef (javaInstance);
        audioEngine.setPlaybackFinishedCallback ([this] () { filePlaybackFinished(); });
        audioEngine.setRecordSamplesListener([this] (int amplitude) { onRecordsSample(amplitude);  });
        audioEngine.setPlaybackProgressListener([this] (int curSamples) { onPlayerProgress(curSamples);  });
        audioEngine.setLatencyTestCompleteListener([this] (float latency) { latencyTestCompleted(latency); });
        audioEngine.setLatencyTestProgressListener([this] (float progress) { latencyTestProgress(progress); });
    }

    ~DemoAudioEngineAndroidBindings()
    {
        audioEngine.setPlaybackFinishedCallback ({});
    }

    private:
    //==============================================================================
    juce::ScopedJuceInitialiser_GUI juceInitialiser;
    DemoAudioEngine audioEngine;
    jweak javaCounterpartInstance = nullptr;

    #define JNI_CLASS_MEMBERS(METHOD, STATICMETHOD, FIELD, STATICFIELD, CALLBACK)                       \
    CALLBACK (constructAudioEngine,   "constructAudioEngine",   "(Landroid/content/Context;)V")       \
    CALLBACK (destroyAudioEngine,     "destroyAudioEngine",     "()V")                                \
                                                                                                    \
    CALLBACK (initialize,     "initialize",     "(D)V")                                                \
    CALLBACK (cleanup,     "cleanup",     "(Z)V")                                                \
    CALLBACK (addTrackToPlayer,     "addTrackToPlayer",     "(Ljava/lang/String;JJFI)V")               \
    CALLBACK (updateTrack,     "updateTrack",     "(IJJ)I")                                          \
    CALLBACK (removeTrack,     "removeTrack",     "(II)V")                                            \
    CALLBACK (play,     "play",     "()V")                                                            \
    CALLBACK (stop,     "stop",     "()V")                                                            \
                                                                                                    \
    CALLBACK (pause,    "pause",    "()V")                                                            \
    CALLBACK (resume,   "resume",   "()V")                                                        \
                                                                                                \
    CALLBACK (disableFilter,    "disableFilter",    "(II)V")                                       \
    CALLBACK (enableFilter,   "enableFilter",   "(II)V")                                          \
    CALLBACK (changeFilterParam,        "changeFilterParam",      "(IIILjava/lang/String;F)V")                       \
    CALLBACK (changeEqType,            "changeEqType",      "(ILjava/lang/String;I)V")             \
    CALLBACK (changeEqValues,           "changeEqValues",      "(ILjava/lang/String;F)V")          \
    CALLBACK (changeEqActiveState,        "changeEqActiveState",      "(ILjava/lang/String;Z)V")   \
                                                                                                \
    CALLBACK (getCurrentPosition,        "getCurrentPosition",      "()D")                        \
    CALLBACK (getDurationInMilli,        "getDurationInMilli",      "()D")                        \
    CALLBACK (getDurationInSec,         "getDurationInSec",      "()D")                           \
    CALLBACK (setCurrentPosition,         "setCurrentPosition",      "(D)V")                       \
    CALLBACK (offlineProcessing,         "offlineProcessing",      "(Ljava/lang/String;)V")       \
    CALLBACK (mastering,         "mastering",      "(Ljava/lang/String;Ljava/lang/String;)V") \
    CALLBACK (offlineProcessingWithoutFilter,         "offlineProcessingWithoutFilter",      "(Ljava/lang/String;)V") \
    CALLBACK (getSamplesFromWav,         "getSamplesFromWav",      "(Ljava/lang/String;)[I") \
    CALLBACK (getTotalTimeWav,         "getTotalTimeWav",      "(Ljava/lang/String;)J") \
    CALLBACK (getSampleRateWav,         "getSampleRateWav",      "(Ljava/lang/String;)D")         \
    CALLBACK (getCurrentGain,         "getCurrentGain",      "(I)F")         \
    CALLBACK (setDefaultGain,         "setDefaultGain",      "(I)V")         \
    CALLBACK (getDeviceSampleRate,         "getDeviceSampleRate",      "()D")         \
    CALLBACK (getChannel,         "getChannel",      "(Ljava/lang/String;)D")         \
    CALLBACK (getTotalSamplesWav,         "getTotalSamplesWav",      "(Ljava/lang/String;)I")     \
    CALLBACK (sortTracks,     "sortTracks",     "()V")           \
    CALLBACK (enableAllFilters,   "enableAllFilters",   "(I)V")                                           \
    CALLBACK (disableAllFilters,   "disableAllFilters",   "(I)V")                                  \
    CALLBACK (setSoloedIndex,   "setSoloedIndex",   "(I)V")                                  \
    CALLBACK (resetAll,   "resetAll",   "(I)V")                                                    \
    CALLBACK (setRecordFile,     "setRecordFile",     "(Ljava/lang/String;)V")                    \
    CALLBACK (stopRecord,     "stopRecord",     "()V")                                                            \
    CALLBACK (startRecord,     "startRecord",     "()V")                                                            \
    CALLBACK (isRecordPaused,     "isRecordPaused",     "()Z")                                    \
    CALLBACK (isRecording,     "isRecording",     "()Z")                                                            \
    CALLBACK (changeRecordState,     "changeRecordState",     "(Z)V")                             \
    FIELD    (cppCounterpartInstance,    "cppCounterpartInstance", "J")                               \
                                                                                                    \
    CALLBACK (startMetronome,    "startMetronome",    "()V")                                       \
    CALLBACK (stopMetronome,    "stopMetronome",    "()V")                                       \
    CALLBACK (setMetronomeBpm,    "setMetronomeBpm",    "(D)V")                                   \
    CALLBACK (playSampleVoice,    "playSampleVoice",    "()V")                                       \
    CALLBACK (stopSampleVoice,    "stopSampleVoice",    "()V")                                       \
    CALLBACK (startLatencyTest,    "startLatencyTest",    "()V")                                       \
    CALLBACK (stopLatencyTest,    "stopLatencyTest",    "()V")                                       \
    METHOD (invokeRecordListener, "invokeRecordListener", "(D)V")                                     \
    METHOD (invokeFilePlaybackFinishedListener, "invokeFilePlaybackFinishedListener", "()V")      \
    METHOD (invokeFilePlaybackProgressListener, "invokeFilePlaybackProgressListener", "(D)V")     \
    METHOD (invokeLatencyTestCompleteListener, "invokeLatencyTestCompleteListener", "(D)V")       \
    METHOD (invokeLatencyProgressListener, "invokeLatencyProgressListener", "(D)V")       \

    DECLARE_JNI_CLASS(DemoAudioEngineJavaClass, "com/wedigit/wejammin/DemoAudioEngine")
    #undef JNI_CLASS_MEMBERS

    //==============================================================================
    // simple glue wrappers to invoke the native code
    static void JNICALL constructAudioEngine (JNIEnv* env, jobject javaInstance, jobject context)
    {
        juce::Thread::initialiseJUCE (env, context);

        auto* cppCounterpartObject = new DemoAudioEngineAndroidBindings (javaInstance);
        env->SetLongField (javaInstance, DemoAudioEngineJavaClass.cppCounterpartInstance, reinterpret_cast<jlong> (cppCounterpartObject));
    }

    static void JNICALL destroyAudioEngine (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            delete myself;
    }

    static void JNICALL play (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.play ();
    }

    static void JNICALL initialize (JNIEnv* env, jobject javaInstance, double sampleRate) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.initialize(sampleRate);
    }

    static void JNICALL cleanup (JNIEnv* env, jobject javaInstance, bool isTrackClean) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.cleanup(isTrackClean);
    }

    static void JNICALL addTrackToPlayer (JNIEnv* env, jobject javaInstance, jstring filePath, long trackOffset, long sourceEnd, float bpm, int trackType) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.addTrackToPlay(juce::juceString(filePath).toRawUTF8(), trackOffset, sourceEnd, bpm,trackType);
    }

    static int JNICALL updateTrack (JNIEnv* env, jobject javaInstance, int trackIndex, long trackOffset, long sourceEnd) {
        if (auto *myself = getCppInstance(env, javaInstance))
            return myself->audioEngine.updateTrack(trackIndex, trackOffset, sourceEnd);
    }

    static void JNICALL removeTrack (JNIEnv* env, jobject javaInstance, int index,  int trackIndex) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.removeTrack(index, trackIndex);
    }

    static void JNICALL stop (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.stop();
    }

    static void JNICALL pause (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.pause();
    }

    static void JNICALL resume (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.resume();
    }

    static void JNICALL disableFilter (JNIEnv* env, jobject javaInstance, int trackIndex, int index)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.disableFilter(trackIndex, index);
    }

    static void JNICALL sortTracks (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.sortTracks();
    }

    static void JNICALL enableFilter (JNIEnv* env, jobject javaInstance, int trackIndex, int index)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.enableFilter(trackIndex, index);
    }

    static void JNICALL enableAllFilters (JNIEnv* env, jobject javaInstance, int trackIndex) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.enableAll(trackIndex);
    }

    static void JNICALL disableAllFilters (JNIEnv* env, jobject javaInstance, int trackIndex) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.disableAll(trackIndex);
    }

    static void JNICALL changeFilterParam(JNIEnv* env, jobject javaInstance, int trackIndex, int filterIndex,
                                          int paramIndex, jstring paramId, float value) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.changeParam(trackIndex, filterIndex, paramIndex, juce::juceString(paramId).toRawUTF8(), value);
    }

    static double JNICALL getDurationInMilli (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getDurationInMilli();
        else return 0;
    }

    static double JNICALL getDurationInSec (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getDurationInSec();
        else return 0;
    }

    static double JNICALL getCurrentPosition (JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getCurrentPosition();
        else return 0;
    }

    static void JNICALL setCurrentPosition(JNIEnv* env, jobject javaInstance, double pos)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.setCurrentPosition(pos);
    }

    static void JNICALL resetAll(JNIEnv* env, jobject javaInstance, int trackIndex)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.resetAll(trackIndex);
    }

    static void JNICALL setSoloedIndex(JNIEnv* env, jobject javaInstance, int trackIndex)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.setSoloedIndex(trackIndex);
    }

    static void JNICALL changeEqType(JNIEnv* env, jobject javaInstance, int trackIndex, jstring param, int value) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.changeEqType(trackIndex, juce::juceString (param).toRawUTF8(), value);
    }

    static void JNICALL changeEqValues(JNIEnv* env, jobject javaInstance, int trackIndex, jstring param, float value) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.changeEqValues(trackIndex, juce::juceString (param).toRawUTF8(), value);
    }

    static void JNICALL changeEqActiveState(JNIEnv* env, jobject javaInstance, int trackIndex, jstring param, bool value) {
        if (auto *myself = getCppInstance(env, javaInstance))
            myself->audioEngine.changeEqActiveState(trackIndex, juce::juceString (param).toRawUTF8(), value);
    }

    static void JNICALL offlineProcessing(JNIEnv* env, jobject javaInstance, jstring output)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.offlineProcessing(juce::juceString (output).toRawUTF8());
    }

    static void JNICALL mastering(JNIEnv* env, jobject javaInstance,jstring input, jstring output)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.mastering(juce::juceString (input).toRawUTF8(), juce::juceString (output).toRawUTF8());
    }

    static void JNICALL offlineProcessingWithoutFilter(JNIEnv* env, jobject javaInstance, jstring output)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.offlineProcessingWithoutFilter(juce::juceString (output).toRawUTF8());
    }

    static jintArray JNICALL getSamplesFromWav(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance)) {
            int total = 0;

            jint *arr = myself->audioEngine.getSamplesFromWav(
                    juce::juceString(input).toRawUTF8(), total);
            jintArray samples = env->NewIntArray(total);

            env->SetIntArrayRegion(samples, 0, total, arr);

            return samples;
        }
    }

    static long JNICALL getTotalTimeWav(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getTotalTimeWav(juce::juceString (input).toRawUTF8());
    }

    static double JNICALL getSampleRateWav(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getSampleRateWav(juce::juceString (input).toRawUTF8());
    }

    static double JNICALL getWavDuration(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getWavDuration(juce::juceString (input).toRawUTF8());
    }

    static double JNICALL getDeviceSampleRate(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getDeviceSampleRate();
    }

    static double JNICALL getChannel(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getChannel(juce::juceString (input).toRawUTF8());
    }

    static int JNICALL getTotalSamplesWav(JNIEnv* env, jobject javaInstance, jstring input)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.getTotalSamplesWav(juce::juceString (input).toRawUTF8());
    }

    static float JNICALL getCurrentGain(JNIEnv* env, jobject javaInstance, jint trackIndex)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.currentGainTrack(trackIndex);
        else return 1;
    }

    static void JNICALL setDefaultGain(JNIEnv* env, jobject javaInstance, jint trackIndex)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.setDefaultGain(trackIndex);
    }

    static void JNICALL setRecordFile(JNIEnv* env, jobject javaInstance, jstring recordPath)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.setRecordFile(juce::juceString (recordPath).toRawUTF8());
    }

    static void JNICALL stopRecord(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.stopRecord();
    }

    static void JNICALL startRecord(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.startRecord();
    }

    static void JNICALL startMetronome(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.startMetronome();
    }

    static void JNICALL startLatencyTest(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.startLatencyTest();
    }

    static void JNICALL stopLatencyTest(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.stopLatencyTest();
    }

    static void JNICALL stopMetronome(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.stopMetronome();
    }

    static void JNICALL setMetronomeBpm(JNIEnv* env, jobject javaInstance, jdouble bpm)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.setMetronomeBpm(bpm);
    }

    static void JNICALL playSampleVoice(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.playSampleVoice();
    }

    static void JNICALL stopSampleVoice(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.stopSampleVoice();
    }

    static bool JNICALL isRecordPaused(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.isRecordPaused();
    }

    static void JNICALL changeRecordState(JNIEnv* env, jobject javaInstance, jboolean state)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            myself->audioEngine.switchRecordState(state);
    }

    static bool JNICALL isRecording(JNIEnv* env, jobject javaInstance)
    {
        if (auto* myself = getCppInstance (env, javaInstance))
            return myself->audioEngine.isRecording();
    }

    //==============================================================================
    void filePlaybackFinished()
    {
        auto* env = juce::getEnv();

        juce::LocalRef<jobject> javaThis (env->NewLocalRef (javaCounterpartInstance));

        if (javaThis != nullptr)
            env->CallVoidMethod (javaThis.get(), DemoAudioEngineJavaClass.invokeFilePlaybackFinishedListener);
    }

    void latencyTestCompleted(double latency)
    {
        auto* env = juce::getEnv();

        juce::LocalRef<jobject> javaThis (env->NewLocalRef (javaCounterpartInstance));

        if (javaThis != nullptr)
            env->CallVoidMethod (javaThis.get(), DemoAudioEngineJavaClass.invokeLatencyTestCompleteListener, latency);
    }

    void latencyTestProgress(double progress)
    {
        auto* env = juce::getEnv();

        juce::LocalRef<jobject> javaThis (env->NewLocalRef (javaCounterpartInstance));

        if (javaThis != nullptr)
            env->CallVoidMethod (javaThis.get(), DemoAudioEngineJavaClass.invokeLatencyProgressListener, progress);
    }

    void onPlayerProgress(double curSamples)
    {
        auto* env = juce::getEnv();

        juce::LocalRef<jobject> javaThis (env->NewLocalRef (javaCounterpartInstance));

        if (javaThis != nullptr)
            env->CallVoidMethod(javaThis.get(), DemoAudioEngineJavaClass.invokeFilePlaybackProgressListener, curSamples);
    }

    void onRecordsSample(double amplitude)
    {
        auto* env = juce::getEnv();

        juce::LocalRef<jobject> javaThis (env->NewLocalRef (javaCounterpartInstance));

        if (javaThis != nullptr)
            env->CallVoidMethod(javaThis.get(), DemoAudioEngineJavaClass.invokeRecordListener, amplitude);
    }

    //==============================================================================
    static DemoAudioEngineAndroidBindings* getCppInstance (JNIEnv* env, jobject javaInstance)
    {
        return reinterpret_cast<DemoAudioEngineAndroidBindings*> (env->GetLongField (javaInstance,
                                                                                     DemoAudioEngineJavaClass.cppCounterpartInstance));
    }
};

DemoAudioEngineAndroidBindings::DemoAudioEngineJavaClass_Class DemoAudioEngineAndroidBindings::DemoAudioEngineJavaClass;

#endif // JUCE_ANDROID
