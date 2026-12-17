/**
 * @file
 * The thread that rebuilds the model.
 */
#include "core/eval/worker.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <exception>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace eval {
namespace {

/** Whether a body looks or stands differently. */
bool differs(const BodyReport &was, const BodyReport &is) {
    return was.key != is.key || was.mesh != is.mesh || was.up_to_date != is.up_to_date || was.failed != is.failed ||
           !std::equal(was.steps.begin(), was.steps.end(), is.steps.begin(), is.steps.end(), [](const auto &a, const auto &b) {
               return a.id == b.id && a.name == b.name && a.state == b.state && a.failure == b.failure &&
                      a.waits_for == b.waits_for && a.check == b.check;
           });
}

/** Writes into the event of an ended job what is different from the results before it. */
void compare(const Results &before, const Results &after, Event &event) {
    for (const auto &body : after.bodies) {
        const auto *was = before.body(body.id);
        if (!was || differs(*was, body))
            event.changed.push_back(body.id);
    }
    for (const auto &body : before.bodies)
        if (!after.body(body.id))
            event.removed.push_back(body.id);
}

/** The results of a plan that could not even be tried: every body is as it was. */
Results nothing_built(const Plan &plan, const Results &last_good, const std::string &why) {
    Results results;
    for (const auto &body : plan.bodies) {
        BodyReport report{body.id, body.part, {}, false, body.steps.front().name, {}, {}, {}};
        for (const auto &step : body.steps)
            report.steps.push_back({step.id, step.name, State::not_built, {}, report.failed});
        report.steps.front() = {report.steps.front().id, report.failed, State::failed, kernel::Failure{kernel::Error::out_of_memory, why}};
        if (const auto *good = last_good.body(body.id)) {
            report.solid = good->solid;
            report.mesh = good->mesh;
            report.key = good->key;
        }
        results.bodies.push_back(std::move(report));
    }
    return results;
}

} // namespace

Worker::~Worker() {
    {
        const std::scoped_lock guard(lock_);
        closing_ = true;
        listener_ = nullptr;
        drop_all();
    }
    changed_.notify_all();
    if (thread_.joinable())
        thread_.join();
}

bool Worker::drop_all() {
    const bool any = waiting_ || running_ || ended_;
    if (running_)
        running_->stop = true;
    waiting_.reset();
    running_.reset();
    ended_.reset();
    return any;
}

void Worker::request(Plan plan, std::uint64_t revision) {
    if (asked_ ? *asked_ == plan : plan.bodies.empty())
        return;
    auto job = std::make_shared<Job>();
    job->plan = plan;
    job->number = ++last_job_;
    job->revision = revision;
    job->last_good = shown_;
    job->asked = std::chrono::steady_clock::now();
    {
        const std::scoped_lock guard(lock_);
        // The events of the job before are still here when nobody took them, so its revision is too.
        const auto before = running_ ? running_ : waiting_;
        const auto old_revision = before ? before->revision : ended_ ? ended_->revision : 0;
        if (drop_all()) {
            std::erase_if(events_, [](const Event &event) { return event.kind == Event::Kind::ended; });
            events_.push_back({Event::Kind::cancelled, last_job_ - 1, old_revision});
        }
        Event started{Event::Kind::started, job->number, revision};
        for (const auto &body : job->plan.bodies)
            started.steps += body.steps.size();
        events_.push_back(std::move(started));
        waiting_ = job;
        asked_ = std::move(plan);
        if (!thread_.joinable())
            try {
                thread_ = std::thread(&Worker::work, this);
            } catch (const std::system_error &) { // the next change tries again
                waiting_.reset();
                end(*job, nothing_built(job->plan, *job->last_good, "The computer could not start another thread."));
            }
    }
    changed_.notify_all();
    tell();
}

void Worker::clear() {
    const std::scoped_lock guard(lock_);
    drop_all();
    events_.clear();
    asked_.reset();
    shown_ = std::make_shared<const Results>();
}

std::vector<Event> Worker::take() {
    const std::scoped_lock guard(lock_);
    if (ended_)
        shown_ = std::exchange(ended_, nullptr);
    return std::exchange(events_, {});
}

bool Worker::busy() const {
    const std::scoped_lock guard(lock_);
    return waiting_ || running_;
}

bool Worker::has_news() const {
    const std::scoped_lock guard(lock_);
    return waiting_ || running_ || ended_;
}

bool Worker::replaced(std::string_view body) const {
    const std::scoped_lock guard(lock_);
    const auto *was = ended_ ? shown_->body(body) : nullptr;
    const auto *is = was ? ended_->body(body) : nullptr;
    return was && (!is || is->key != was->key);
}

bool Worker::wait(std::chrono::milliseconds longest) const {
    std::unique_lock guard(lock_);
    return changed_.wait_for(guard, longest, [&] { return !waiting_ && !running_; });
}

void Worker::set_listener(std::function<void()> listener) {
    const std::scoped_lock guard(lock_);
    listener_ = std::move(listener);
}

void Worker::tell() const {
    const std::scoped_lock guard(lock_);
    if (listener_)
        listener_();
}

void Worker::work() {
    while (true) {
        std::shared_ptr<Job> job;
        {
            std::unique_lock guard(lock_);
            changed_.wait(guard, [&] { return closing_ || waiting_; });
            if (closing_)
                return;
            job = running_ = std::move(waiting_);
            waiting_.reset();
        }
        run(job);
    }
}

void Worker::run(const std::shared_ptr<Job> &job) {
    How how{cache_, types_};
    how.meshes = true;
    how.last_good = job->last_good.get();
    how.stop = &job->stop;
    how.finished = [&](const Body &body, const StepReport &step) {
        {
            const std::scoped_lock guard(lock_);
            if (running_ != job) // cancelled: it has no more to say
                return;
            events_.push_back({Event::Kind::step, job->number, job->revision, body.id, step.id, step.state});
        }
        tell();
    };
    std::optional<Results> results;
    try {
        results = evaluate(job->plan, how);
    } catch (const std::exception &problem) { // not of a step, whose own are caught: no memory for what is around it
        results = nothing_built(job->plan, *job->last_good, std::string("The rebuild stopped: ") + problem.what());
    }
    {
        const std::scoped_lock guard(lock_);
        if (running_ != job || !results)
            return;
        running_.reset();
        end(*job, std::move(*results));
    }
    changed_.notify_all();
    tell();
}

void Worker::end(const Job &job, Results results) {
    results.job = job.number;
    results.revision = job.revision;
    Event event{Event::Kind::ended, job.number, job.revision};
    compare(*job.last_good, results, event);
    event.evaluated = results.evaluated;
    event.time = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - job.asked);
    events_.push_back(std::move(event));
    ended_ = std::make_shared<const Results>(std::move(results));
}

} // namespace eval
