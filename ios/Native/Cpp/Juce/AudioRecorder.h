#pragma once
#include "JuceHeader.h"

class AudioRecorder : private juce::Timer
{
public:
	AudioRecorder() : accumulator(0)
	{
		backgroundThread.startThread();
	}

	~AudioRecorder()
	{
		stopRecord();
	}

	//==============================================================================
	void setRecordingPath (const juce::String& recordPath) {
		if (isRecording())
			stopRecord();

		if (sampleRate > 0) {
			// Now create a WAV writer object that writes to our output stream...
			juce::WavAudioFormat wavFormat;

			if (auto writer = wavFormat.createWriterFor(new juce::FileOutputStream(recordPath),
														sampleRate,
														numChannels,
														32,
														{},
														0)) {
				// Now we'll create one of these helper objects which will act as a FIFO buffer, and will
				// write the data to disk on our background thread.
				threadedWriter = std::make_unique<juce::AudioFormatWriter::ThreadedWriter>
						(writer, backgroundThread, 32768);

				// And now, swap over our active writer pointer so that the audio callback will start using it..
				const juce::ScopedLock sl(writerLock);
				activeWriter = threadedWriter.get();
			}
		}
	}

	void switchRecordState(bool state) {
		recordAudio = state;
	}

	bool isPaused() {
		return recordAudio;
	}

	void startRecord() {
		recordAudio = true;
		startTimer(100);
	}

	void stopRecord()
	{
		switchRecordState(false);
		stopTimer();

		// First, clear this pointer to stop the audio callback from using our writer object..
		{
			const juce::ScopedLock sl(writerLock);
			activeWriter = nullptr;
		}

		// Now we can delete the writer object. It's done in this order because the deletion could
		// take a little time while remaining data gets flushed to disk, so it's best to avoid blocking
		// the audio callback while this happens.
		threadedWriter.reset();
	}

	bool isRecording() const
	{
		return activeWriter.load() != nullptr;
	}

	void setSampleRate(double rate, int channels)
	{
		sampleRate = rate;
		numChannels = channels;
	}

	//==============================================================================

	void timerCallback() override
	{
		sendSample = true;
	}

	double sampleRate = 0.0;
	int numChannels = 1;

	juce::CriticalSection writerLock;
	float accumulator;

	bool recordAudio = false, sendSample = true;
	std::atomic<juce::AudioFormatWriter::ThreadedWriter*> activeWriter{ nullptr };

private:
	juce::TimeSliceThread backgroundThread{ "Audio Recorder Thread" }; // the thread that will write our audio data to disk
	std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> threadedWriter; // the FIFO used to buffer the incoming data
};
