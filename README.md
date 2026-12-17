<div align="center">

# 🎙️ WeJammin

### A mobile music studio: record vocals over beats, mix them with a real-time C++ audio engine, and turn the song into a shareable music video.

![React Native](https://img.shields.io/badge/React_Native-0.73-61DAFB?logo=react&logoColor=white)
![TypeScript](https://img.shields.io/badge/TypeScript-5-3178C6?logo=typescript&logoColor=white)
![C++](https://img.shields.io/badge/C++-JUCE-00599C?logo=cplusplus&logoColor=white)
![iOS](https://img.shields.io/badge/iOS-Objective--C++-000000?logo=apple&logoColor=white)
![Android](https://img.shields.io/badge/Android-JNI-3DDC84?logo=android&logoColor=white)

</div>

---

## ✨ What it does

WeJammin turns a phone into a pocket recording studio. Pick a beat, write your lyrics, hit record after a 3-2-1 count-in, and the app captures your vocals in sync with the track. Then shape the sound with studio effects, all processed natively on the device, and send the finished track to the backend to come back as a **music video** ready to share.

| | Feature |
|---|---|
| 🎚️ | **Multi-track playback and recording**: beats and vocal takes laid out on a timeline with per-track offsets and trimming |
| 🎛️ | **Studio effects chain**: compressor, reverb, delay, state-variable filter EQ, with solo and per-track gain |
| ⏱️ | **Metronome and count-in**: BPM-aware metronome and a full-screen pre-record countdown |
| 📏 | **Latency calibration**: measures round-trip device latency so recorded vocals land on the beat |
| 🎧 | **Offline render and mastering**: bounces the mix to a file and runs it through a master chain |
| 🎬 | **Music video creation**: the mastered track and your chosen visuals go to the backend, which renders a shareable video |
| ✍️ | **Lyrics writer**: full-screen lyrics editor next to the recording studio |
| 🌗 | **Themed UI**: NativeBase theme with custom typography (Montserrat and Poppins) and gradient visuals |

---

## 🏗️ Architecture

The interesting part is under the UI. The audio is not done in JavaScript. A **shared C++ engine built on JUCE** runs on both platforms, and each platform has its own native bridge to React Native.

```
┌──────────────────────────────────────────────────────────┐
│                React Native (TypeScript)                 │
│   Splash → Home → Studio → Lyrics Writer → Settings      │
│   NativeBase UI · React Navigation · Context + Reducer   │
└────────────────────────────┬─────────────────────────────┘
                             │  NativeModules.WejamminAudio
              ┌──────────────┴──────────────┐
              ▼                             ▼
   ┌─────────────────────┐       ┌─────────────────────┐
   │ iOS: Objective-C++  │       │ Android: Java       │
   │ RCT_EXPORT_MODULE   │       │ ReactPackage + JNI  │
   └──────────┬──────────┘       └──────────┬──────────┘
              └──────────────┬──────────────┘
                             ▼
   ┌──────────────────────────────────────────────────────┐
   │           DemoAudioEngine: shared C++ / JUCE         │
   │  Mixer · SequenceAudioSource · Resampling            │
   │  Recorder · Metronome · Latency tester               │
   │  DSP: Compressor · Reverb · Delay · SVF EQ           │
   │  MasterChain · offline render / mastering            │
   └──────────────────────────┬───────────────────────────┘
                              │  mastered audio + visuals (HTTPS upload)
                              ▼
   ┌──────────────────────────────────────────────────────┐
   │                  WeDigit backend API                 │
   │  Receives the upload · renders the music video       │
   │  Stores the result and returns it to the app         │
   └──────────────────────────────────────────────────────┘
```

### 🎬 Video creation pipeline

Making the video is split between the phone and the server. Each side does the work it's best at.

1. **Record and mix on the device.** Vocals and beats are captured and mixed in real time by the C++ engine, so the musician hears effects with low latency.
2. **Render and master offline.** `offlineProcessing()` bounces the full multi-track session to a file, and `mastering()` runs it through the master chain to produce a finished, loudness-ready track.
3. **Pick the visuals.** The user picks cover art or images with the native image and document pickers.
4. **Upload to the backend.** The mastered audio and the visuals are sent to the WeDigit API over an authenticated Axios client.
5. **Render the video on the server.** The backend combines the track with the visuals into a music video. Heavy video encoding stays off the phone, which saves battery, avoids thermal throttling, and gives the same output on every device.
6. **Share it.** The finished video comes back to the app, ready to post.

**Why split it this way:** audio has to be real-time and low-latency, so it runs natively on the device. Video encoding is slow and power-hungry, so it runs on the server.

### Engineering highlights

- **One C++ engine for both platforms.** The engine is written once against JUCE and compiled for iOS (through Objective-C++) and Android (through the NDK and JNI). There is no duplicated audio logic.
- **Hand-written JNI bindings** (`DemoAudioEngine/Source/AndroidBindings.cpp`) map Java methods to C++. Weak global refs carry callbacks for playback progress, record amplitude, and latency-test events back to Java.
- **Custom DSP** (`DemoAudioEngine/Source/dsp/`): a look-ahead compressor with gain computer, crest factor, and level/envelope detection, plus delay lines, reverb, and a state-variable filter.
- **Timeline mixer** (`Mixer/`): `SequenceAudioSource` and a positionable resampling source place tracks at sample-accurate offsets with different sample rates.
- **Client/server media split.** Latency-sensitive audio runs natively on the device. Video rendering is moved to the backend, so it doesn't depend on how fast the phone is.
- **Pimpl-isolated engine API.** `DemoAudioEngine.h` exposes a small, copy-safe interface and keeps JUCE internals out of the bridge layers.

---

## 🧰 Tech stack

| Layer | Tools |
|---|---|
| **App** | React Native 0.73, TypeScript, React 18 |
| **UI** | NativeBase, react-native-svg (SVG-as-component), Linear Gradient, Vector Icons |
| **Navigation** | React Navigation (native stack and bottom tabs) |
| **State and data** | React Context + reducer, Axios, AsyncStorage |
| **Backend** | WeDigit REST API: upload and server-side music video rendering |
| **Media** | Document Picker, Image Crop Picker |
| **Native audio** | C++17, JUCE, Objective-C++ (iOS), Java + JNI/NDK (Android) |
| **Tooling** | ESLint, Prettier, Jest, Babel module resolver, CocoaPods, Gradle |

---

## 📁 Project structure

```
.
├── App.tsx                  # Theme + navigation root
├── src/
│   ├── screens/             # splash · home · creation (Studio, LyricsWriter) · settings
│   ├── components/          # Shared UI components
│   ├── contexts/ providers/ reducers/   # App-wide state
│   ├── apis/ utils/         # Axios instance, uploads, helpers
│   ├── styles/              # Colors and spacing tokens
│   └── assets/              # Fonts, SVG icons, images
├── DemoAudioEngine/         # Shared C++ audio engine (JUCE project)
│   └── Source/              # Engine, DSP, mixer, metronome, JNI bindings
├── ios/                     # Xcode project + Objective-C++ bridge (WejamminAudio.mm)
└── android/                 # Gradle project + Java bridge (WejamminAudio, AudioPackage)
```

---

## 🚀 Getting started

**Prerequisites:** Node 18+, Yarn, Xcode with CocoaPods (iOS), Android Studio with the NDK (Android). See the [React Native environment setup](https://reactnative.dev/docs/set-up-your-environment).

```bash
# Install JS dependencies
yarn install

# iOS
cd ios && pod install && cd ..
yarn ios

# Android
yarn android

# Metro bundler
yarn start
```

> **Note:** `google-services.json` and `android/app/debug.keystore` are not in the repo. Generate a debug keystore with `keytool` or copy one from a fresh React Native project before building Android.

---

## 🗺️ Status

WeJammin is an **active prototype**. The UI flow (splash, home, studio, lyrics, settings) and the native engine are in place. Wiring every engine feature into the React Native UI is still in progress.

---

<div align="center">

Built with ❤️ for musicians.

</div>
