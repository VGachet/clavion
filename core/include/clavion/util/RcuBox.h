// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace clv {

/** Single-reader RCU slot: one writer side (any non-audio thread, serialised
    by a mutex) publishes immutable objects; one real-time reader (the audio
    thread) reads them without locking or allocating.

    Reader protocol, once per audio block:
        const T* p = box.beginRead();   // use p until endRead()
        ...
        box.endRead();

    A replaced object is freed only after the reader has finished at least one
    complete block that started after the replacement, so the reader never sees
    a dangling pointer. If the reader is not running (transport idle, plugin
    suspended), call reclaimAll() from a point where no block is in flight,
    such as releaseResources() or the destructor. */
template <typename T>
class RcuBox
{
public:
    RcuBox() = default;
    RcuBox(const RcuBox&) = delete;
    RcuBox& operator=(const RcuBox&) = delete;

    ~RcuBox()
    {
        delete current_.load(std::memory_order_acquire);
        reclaimAll();
    }

    // ---- writer side ------------------------------------------------------

    void publish(std::unique_ptr<T> next)
    {
        std::lock_guard<std::mutex> lock(writerMutex_);
        T* old = current_.exchange(next.release(), std::memory_order_acq_rel);
        if (old != nullptr)
            retired_.push_back({ old, readerEpoch_.load(std::memory_order_acquire) });

        collectLocked();
    }

    /** Frees retired objects the reader can no longer be using. */
    void collect()
    {
        std::lock_guard<std::mutex> lock(writerMutex_);
        collectLocked();
    }

    /** Frees every retired object. Only call when no read is in flight. */
    void reclaimAll()
    {
        std::lock_guard<std::mutex> lock(writerMutex_);
        for (auto& r : retired_)
            delete r.object;
        retired_.clear();
    }

    std::size_t retiredCount() const
    {
        std::lock_guard<std::mutex> lock(writerMutex_);
        return retired_.size();
    }

    // ---- reader side (real-time) -----------------------------------------

    const T* beginRead() const noexcept { return current_.load(std::memory_order_acquire); }
    void endRead() noexcept { readerEpoch_.fetch_add(1, std::memory_order_acq_rel); }

private:
    struct Retired
    {
        T* object;
        std::uint64_t epoch;
    };

    void collectLocked()
    {
        const auto now = readerEpoch_.load(std::memory_order_acquire);
        auto keep = retired_.begin();
        for (auto it = retired_.begin(); it != retired_.end(); ++it)
        {
            // A block in flight at retirement time ends by bumping the epoch to
            // epoch + 1; after that the reader can only see the new object.
            if (now >= it->epoch + 1)
                delete it->object;
            else
                *keep++ = *it;
        }
        retired_.erase(keep, retired_.end());
    }

    std::atomic<T*> current_ { nullptr };
    std::atomic<std::uint64_t> readerEpoch_ { 0 };
    mutable std::mutex writerMutex_;
    std::vector<Retired> retired_;
};

} // namespace clv
