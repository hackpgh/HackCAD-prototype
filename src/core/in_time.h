/**
 * @file
 * Work on a folder that may be on a drive that is gone, waited for no longer than a given time (R-LIB-007 C4).
 */
#pragma once

#include <chrono>
#include <condition_variable>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

namespace core {

/**
 * `work()` on another thread, waited for at most `patience`. A drive that is gone can keep a program waiting for minutes, and
 * such a wait cannot be broken off, so nobody waits for that thread: it ends whenever the system lets it. Nothing when the
 * work gave nothing, did not end in time, or threw.
 */
template <typename Result>
std::optional<Result> in_time(std::function<std::optional<Result>()> work, std::chrono::milliseconds patience) {
    /** What the two threads share. The one that works may outlive the one that waits. */
    struct Shared {
        std::mutex mutex;
        std::condition_variable done;
        bool finished = false;
        std::optional<Result> result;
    };
    const auto shared = std::make_shared<Shared>();
    std::thread([shared, work = std::move(work)] {
        std::optional<Result> result;
        try {
            result = work();
        } catch (const std::exception &) {
            result.reset(); // the same as a folder that is not there
        }
        const std::lock_guard lock(shared->mutex);
        shared->result = std::move(result);
        shared->finished = true;
        shared->done.notify_all();
    }).detach();

    std::unique_lock lock(shared->mutex);
    shared->done.wait_for(lock, patience, [&] { return shared->finished; });
    if (!shared->finished)
        return std::nullopt;
    return std::move(shared->result);
}

} // namespace core
