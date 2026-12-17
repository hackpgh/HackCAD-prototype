/**
 * @file
 * Work that the shell does beside the window, of which only the latest result counts (A-UI-1 K6).
 */
#pragma once

#include "window_thread.h"

#include <QDebug>
#include <QObject>
#include <QThread>

#include <atomic>
#include <exception>
#include <functional>
#include <list>
#include <memory>
#include <optional>
#include <utility>

template <typename Input, typename Result> class LatestJob;

/** Tells one job that its result is no longer wanted. The work looks at it as often as it can, and stops early. */
class JobToken {
public:
    bool isCancelled() const { return m_cancelled.load(); }
    /** The flag itself, for functions that take one, such as render::find_ghosts(). */
    const std::atomic<bool> &flag() const { return m_cancelled; }

private:
    template <typename, typename> friend class LatestJob;
    std::atomic<bool> m_cancelled = false;
};

/**
 * Runs work on a thread of its own and hands its result to the window, if it is still wanted then.
 *
 * The rule for state and threads in the shell, which every piece of background work keeps by going through this class:
 * - One owner per piece of state. Project alone writes the copies of the model that the windows read; a LatestJob owns the input of
 *   each job, its thread and its result until it hands the result over; its owner alone keeps what was handed over.
 * - No widget, and nothing else of the window's, is touched from a worker: the work gets its input, a copy that it alone uses with the
 *   window's thread reading it but never changing it, and gives back a result. Both live in the job.
 * - A result carries what it was made for: deliver() gets the input with it, and is called on the window's thread only when no newer
 *   start() or cancel() came since that job started and isCurrent(input) still holds, so that a result for what is no longer on the
 *   screen is never shown. A result is handed over once at most.
 *
 * start() cancels the job before it, whose thread is joined when it ends, and at the latest by the destructor: none is detached, so no
 * work outlives its owner. The owner holds a LatestJob as its last member, so that it is destroyed first and the owner's other members
 * are still there while it waits. Every function is called on the window's thread.
 *
 * @tparam Input what one job works on; its owner reads it on the window's thread, the work on the job's own
 * @tparam Result what one job gives back
 */
template <typename Input, typename Result> class LatestJob {
public:
    /** The work, on the job's thread: it reads the input and returns early when the token says so. */
    using Work = std::function<Result(const Input &, const JobToken &)>;
    /** Whether a result for this input would still belong to what is on the screen; on the window's thread. */
    using IsCurrent = std::function<bool(const Input &)>;
    /** Takes a result that is still wanted, with the input it was made for; on the window's thread. */
    using Deliver = std::function<void(const Input &, Result)>;

    /** @param priority of the jobs' threads; the window's thread keeps its own. */
    LatestJob(Work work, IsCurrent isCurrent, Deliver deliver, QThread::Priority priority = QThread::InheritPriority)
        : m_work(std::move(work)), m_isCurrent(std::move(isCurrent)), m_deliver(std::move(deliver)), m_priority(priority) {}
    LatestJob(const LatestJob &) = delete;
    LatestJob &operator=(const LatestJob &) = delete;
    /** Cancels every job, and waits for their threads. */
    ~LatestJob() {
        for (const auto &run : m_runs)
            run->token.m_cancelled = true;
        for (const auto &run : m_runs) {
            run->thread->wait();
            delete run->thread;
        }
    }

    /** Starts a job for this input; the one before it, if any, is cancelled and its result will not be handed over. */
    void start(Input input) {
        Q_ASSERT(onWindowThread());
        cancel();
        auto run = std::make_shared<Run>(std::move(input));
        run->thread = QThread::create([run, work = m_work] {
            try {
                run->result = work(run->input, run->token);
            } catch (const std::exception &error) { // nothing to hand over
                qWarning() << "Work beside the window failed:" << error.what();
            }
        });
        QObject::connect(run->thread, &QThread::finished, &m_receiver, [this, run] { ended(run); });
        m_runs.push_back(run);
        m_latest = run;
        run->thread->start(m_priority);
    }

    /** Cancels the latest job: its result will not be handed over. Its thread ends when the work sees it. */
    void cancel() {
        Q_ASSERT(onWindowThread());
        if (const auto run = std::exchange(m_latest, nullptr))
            run->token.m_cancelled = true;
    }

    /** Cancels the latest job when isCurrent() no longer holds for its input, so that its work stops early; true when it did. */
    bool cancelIfOutdated() {
        if (!m_latest || m_isCurrent(m_latest->input))
            return false;
        cancel();
        return true;
    }

    /** Whether a job runs whose result may still be handed over. */
    bool isRunning() const { return m_latest != nullptr; }

    /** The input of that job; null when there is none. */
    const Input *input() const { return m_latest ? &m_latest->input : nullptr; }

private:
    /** One job: written by the window's thread before its thread starts, then only its result by that thread until it ends. */
    struct Run {
        explicit Run(Input wanted) : input(std::move(wanted)) {}
        const Input input;
        JobToken token;
        std::optional<Result> result;
        QThread *thread = nullptr;
    };

    /** On the window's thread, once the job's thread has finished: joins it, and hands its result over if it is still wanted. */
    void ended(std::shared_ptr<Run> run) { // a copy: deliver() may end the connection that holds the other one
        run->thread->wait();
        delete std::exchange(run->thread, nullptr);
        m_runs.remove(run);
        if (run != m_latest)
            return; // a newer start() or a cancel() came
        m_latest.reset();
        if (!run->token.isCancelled() && run->result && m_isCurrent(run->input))
            m_deliver(run->input, std::move(*run->result)); // last: it may start another job, or destroy the owner
    }

    Work m_work;
    IsCurrent m_isCurrent;
    Deliver m_deliver;
    QThread::Priority m_priority;
    std::list<std::shared_ptr<Run>> m_runs; ///< Every job whose thread is not joined yet, the latest last.
    std::shared_ptr<Run> m_latest;          ///< The job whose result may still be handed over.
    QObject m_receiver;                     ///< Hears on the window's thread that a job's thread has finished; its calls go with it.
};
