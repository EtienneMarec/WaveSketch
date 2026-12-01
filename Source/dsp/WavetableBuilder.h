#pragma once

#include "TablePublisher.h"

#include <juce_core/juce_core.h>

#include <mutex>

namespace wavesketch
{

// Background thread that turns a drawn waveform into a WavetableSet and publishes it.
// The UI stays smooth while drawing, and the audio thread does no heavy computation.
// If several requests arrive during a computation, only the most recent one is processed.
class WavetableBuilder final : private juce::Thread
{
public:
    explicit WavetableBuilder (TablePublisher& publisherToUse)
        : juce::Thread ("WaveSketch table builder"), publisher (publisherToUse)
    {
        startThread (juce::Thread::Priority::low);
    }

    ~WavetableBuilder() override
    {
        signalThreadShouldExit();
        wakeUp.signal();
        stopThread (4000);
    }

    // Called from the UI. Only blocks for the time it takes to copy 2048 values.
    void requestBuild (const WaveformData& waveform)
    {
        {
            const std::scoped_lock lock (mutex);
            pendingWaveform = waveform;
            hasPendingRequest = true;
        }

        wakeUp.signal();
    }

private:
    void run() override
    {
        while (! threadShouldExit())
        {
            wakeUp.wait (-1);

            for (;;)
            {
                WaveformData waveform;
                {
                    const std::scoped_lock lock (mutex);
                    if (! hasPendingRequest)
                        break;

                    waveform = pendingWaveform;
                    hasPendingRequest = false;
                }

                if (threadShouldExit())
                    return;

                publisher.publish (WavetableSet::create (waveform));
            }
        }
    }

    TablePublisher& publisher;
    juce::WaitableEvent wakeUp;
    std::mutex mutex; // shared only between the UI and this thread, never with the audio thread
    WaveformData pendingWaveform {};
    bool hasPendingRequest = false;

    JUCE_DECLARE_NON_COPYABLE (WavetableBuilder)
};

} // namespace wavesketch
