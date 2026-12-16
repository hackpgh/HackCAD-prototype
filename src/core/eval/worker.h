/**
 * @file
 * The thread that rebuilds the model while the window goes on (R-HIST-002).
 *
 * Who owns what: the document belongs to the thread of the caller, who gives this thread an unchangeable plan of it. The
 * results belong to this thread until a job has ended; the caller takes them over with take(). Only then do shown() and
 * all that reads it change, so they never change behind the back of the caller.
 */
#pragma once

#include "core/eval/evaluator.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace eval {

/** Something a job did. */
struct Event {
    enum class Kind { started, step, ended, cancelled };
    Kind kind;
    std::uint64_t job, revision;
    std::string body = {}, step = {};       ///< Of a finished step: the IDs.
    State state = State::built;             ///< The same.
    std::vector<std::string> changed = {};  ///< Of an ended job: the bodies that look or stand differently now.
    std::vector<std::string> removed = {};  ///< The same: those that are gone.
    std::size_t evaluated = 0;              ///< The same: the steps that were computed.
    std::chrono::milliseconds time{0};      ///< The same: from the request to the end.
    std::size_t steps = 0;                  ///< Of a started job: how many steps it has.
};

/** Rebuilds one plan at a time, always the newest. All functions are for one thread, that of the document. */
class Worker {
  public:
    explicit Worker(Cache &cache = shared_cache(), const Registry &types = registry()) : cache_(cache), types_(types) {}

    /** Stops the job and waits for its current step, which the kernel cannot interrupt. */
    ~Worker();
    Worker(const Worker &) = delete;
    Worker &operator=(const Worker &) = delete;

    /**
     * Asks for a rebuild and returns at once. A job that runs is cancelled and goes no further than its current step;
     * one that ended and was not taken yet is dropped. Nothing happens when the plan is the one asked for last.
     */
    void request(Plan plan, std::uint64_t revision);

    /** Forgets everything, for another document. What runs is cancelled without an event. */
    void clear();

    /** The events since the last call. With that of the end, the results of the job become those of shown(). */
    std::vector<Event> take();

    /** The results taken last: those on the screen. Never null. */
    const std::shared_ptr<const Results> &shown() const { return shown_; }

    /** Whether the newest job has yet to end. */
    bool busy() const;

    /** Whether the newest job has yet to end, or to be taken. */
    bool has_news() const;

    /** Whether a body has another shape now than shown() says, which take() would bring. */
    bool replaced(std::string_view body) const;

    /** Waits until the newest job has ended, but not longer than this; false when it has not. */
    bool wait(std::chrono::milliseconds longest) const;

    /** Called from the other thread whenever take() has something new. It must only wake its own thread. */
    void set_listener(std::function<void()> listener);

  private:
    struct Job {
        Plan plan;
        std::uint64_t number, revision;
        std::shared_ptr<const Results> last_good;
        std::chrono::steady_clock::time_point asked;
        std::atomic<bool> stop{false};
    };

    void work();
    void run(const std::shared_ptr<Job> &job);
    void end(const Job &job, Results results); ///< Needs the lock.
    bool drop_all(); ///< Cancels the job that waits, runs or ended untaken; whether there was one. Needs the lock.
    void tell() const;

    Cache &cache_;
    const Registry &types_;
    std::optional<Plan> asked_; ///< The plan of the last request. Only the caller's thread uses it and the next two.
    std::shared_ptr<const Results> shown_ = std::make_shared<const Results>();
    std::uint64_t last_job_ = 0;

    mutable std::mutex lock_; ///< For all that follows.
    mutable std::condition_variable changed_;
    std::shared_ptr<Job> waiting_, running_; ///< The running one stays here until it is cancelled or has ended.
    std::shared_ptr<const Results> ended_;   ///< Not taken yet.
    std::vector<Event> events_;
    std::function<void()> listener_;
    bool closing_ = false;
    std::thread thread_; ///< Started by the first request.
};

} // namespace eval
