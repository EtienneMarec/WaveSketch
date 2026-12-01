#pragma once

#include "Wavetable.h"

#include <juce_core/juce_core.h>

#include <atomic>

namespace wavesketch
{

// Hands WavetableSets over from the UI thread to the audio thread, without locks
// and without the audio thread ever having to allocate or free memory.
//
//  - publish()        : non-audio thread. Drops a new set into an atomic "mailbox".
//                       If the audio thread had not taken the previous one yet, that one
//                       was never seen by the audio thread, so it can be deleted right away.
//  - takePending()    : audio thread. Takes the pending set (or nullptr).
//  - retire()         : audio thread. Returns a set that is no longer needed through a lock-free queue.
//  - collectGarbage() : UI thread (message thread) only. Deletes the sets
//                       returned by the audio thread.
class TablePublisher
{
public:
    TablePublisher() = default;

    // Only destroy once the audio thread has stopped (which is the case when the plugin is destroyed).
    ~TablePublisher()
    {
        delete pending.exchange (nullptr);
        collectGarbage();
    }

    void publish (std::unique_ptr<WavetableSet> set)
    {
        delete pending.exchange (set.release(), std::memory_order_acq_rel);
    }

    WavetableSet* takePending() noexcept
    {
        return pending.exchange (nullptr, std::memory_order_acq_rel);
    }

    // Returns false if the queue is full: the caller then keeps the set and tries again later.
    bool retire (WavetableSet* set) noexcept
    {
        const auto scope = fifo.write (1);

        if (scope.blockSize1 > 0)
        {
            retired[static_cast<size_t> (scope.startIndex1)] = set;
            return true;
        }

        if (scope.blockSize2 > 0)
        {
            retired[static_cast<size_t> (scope.startIndex2)] = set;
            return true;
        }

        return false;
    }

    void collectGarbage()
    {
        const auto scope = fifo.read (fifo.getNumReady());
        scope.forEach ([this] (int index)
        {
            auto& slot = retired[static_cast<size_t> (index)];
            delete slot;
            slot = nullptr;
        });
    }

private:
    static constexpr int kRetireCapacity = 64;

    std::atomic<WavetableSet*> pending { nullptr };
    juce::AbstractFifo fifo { kRetireCapacity };
    std::array<WavetableSet*, kRetireCapacity> retired {};

    static_assert (std::atomic<WavetableSet*>::is_always_lock_free);

    JUCE_DECLARE_NON_COPYABLE (TablePublisher)
};

} // namespace wavesketch
