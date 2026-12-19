/**
 * @file
 * The step shared by the threads of Worker and Previewer (A-EVAL-1): wait for a job or for closing.
 */
#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>
#include <utility>

namespace eval {

/** Waits until a job is waiting or the thread is closing; then the waiting job becomes the running one and is returned,
 *  or null when closing. `lock` guards all the others. */
template <class Job>
std::shared_ptr<Job> next_job(std::mutex &lock, std::condition_variable &changed, const bool &closing,
                              std::shared_ptr<Job> &waiting, std::shared_ptr<Job> &running) {
    std::unique_lock guard(lock);
    changed.wait(guard, [&] { return closing || waiting; });
    if (closing)
        return nullptr;
    running = std::exchange(waiting, nullptr);
    return running;
}

} // namespace eval
