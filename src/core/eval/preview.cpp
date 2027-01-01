/**
 * @file
 * Previews beside the rebuild.
 */
#include "core/eval/preview.h"
#include "core/assembly/interfaces.h"
#include "core/attach/attachment.h"
#include "core/eval/next_job.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <exception>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <system_error>
#include <utility>
#include <vector>

namespace eval {
namespace {

/** The length of the diagonal of the box around a shape; 0 when it has none. */
double diagonal(const kernel::Measures &measures) {
    const double x = measures.high.x - measures.low.x, y = measures.high.y - measures.low.y, z = measures.high.z - measures.low.z;
    return std::sqrt(x * x + y * y + z * z);
}

/** A failure in the words of a step that waits for another one. */
kernel::Failure waiting_for(const StepReport &step) {
    if (!step.because.empty())
        return {kernel::Error::bad_input, "It needs " + step.because + ", which is off."};
    return {kernel::Error::bad_input, "It needs " + step.waits_for + ", which cannot be built."};
}

} // namespace

std::string changed_feature(const core::Model &before, const core::Model &after) {
    std::set<std::string> old;
    std::map<std::string, const core::Feature *> was;
    for (const auto &part : before.parts)
        for (const auto &feature : part->features) {
            old.insert(feature->id);
            was.emplace(feature->id, feature.get());
        }
    std::string different, added;
    for (const auto &part : after.parts)
        for (const auto &feature : part->features) {
            if (!old.contains(feature->id)) {
                if (feature->type == "footprint") // what a library part cuts into its host, rather than the part itself (R-LIB-013 C1)
                    return feature->id;
                if (added.empty())
                    added = feature->id;
            } else if (different.empty() && was.at(feature->id) != feature.get())
                different = feature->id;
        }
    const auto &changed = added.empty() ? different : added;
    const auto feature = core::attach::feature_of(after, changed);
    const auto main = feature ? assembly::main_step(after, *feature) : nullptr;
    const auto cuts = main ? assembly::cutting_step(after, *main) : nullptr;
    return cuts ? cuts->id : changed;
}

namespace {

/** What a body needs up to and with one of its steps; nothing when no body has it. */
std::optional<PreviewPlan> up_to(const core::Model &model, const Plan &all, std::string_view step) {
    const auto holds = [&](const Body &body) { return std::ranges::any_of(body.steps, [&](const Step &one) { return one.id == step && !is_added(one); }); };
    const auto found = std::ranges::find_if(all.bodies, holds);
    if (found == all.bodies.end())
        return {};
    PreviewPlan preview{plan_of(model, found->id), found->id, std::string(step)};
    for (auto &body : preview.plan.bodies)
        if (body.id == preview.body) {
            const auto it = std::ranges::find_if(body.steps, [&](const Step &one) { return one.id == step; });
            body.steps.erase(it + 1, body.steps.end()); // what comes after it is not being set
        }
    return preview;
}

/** The step in the other part that belongs to an interface step; empty for none. */
std::string partner_of(const core::Model &model, std::string_view step) {
    const auto feature = core::attach::feature_of(model, step);
    const auto main = feature ? assembly::main_step(model, *feature) : nullptr;
    if (!main)
        return {};
    if (main->id != step)
        return main->id;
    const auto others = assembly::other_steps(model, main->id);
    return others.empty() ? std::string() : others.front()->id;
}

} // namespace

std::optional<PreviewPlan> preview_plan(const core::Model &model, std::string_view step) {
    const auto all = plan_of(model);
    auto preview = up_to(model, all, step);
    const auto partner = preview ? partner_of(model, step) : std::string();
    if (partner.empty())
        return preview;
    if (auto other = up_to(model, all, partner)) {
        preview->also_body = other->body;
        preview->also = partner;
        for (auto &body : other->plan.bodies)
            if (std::ranges::find(preview->plan.bodies, body.id, &Body::id) == preview->plan.bodies.end())
                preview->plan.bodies.push_back(std::move(body));
    }
    return preview;
}

Ghost ghost_of(const Results &results, const PreviewPlan &plan, Measured *before_known) {
    Ghost ghost{.number = 0, .body = plan.body, .step = plan.step};
    ghost.evaluated = results.evaluated;
    const auto *body = results.body(plan.body);
    const auto it = body ? std::ranges::find(body->steps, plan.step, &StepReport::id) : std::vector<StepReport>::const_iterator{};
    if (!body || it == body->steps.end()) {
        ghost.failure = kernel::Failure{kernel::Error::bad_input, "This step makes no shape."};
        return ghost;
    }
    if (it->state == State::failed) {
        ghost.failure = it->failure;
        return ghost;
    }
    if (it->state == State::not_built) {
        ghost.failure = waiting_for(*it);
        for (const auto &other : results.bodies) // a step on two bodies, as a snap fit: why the other half failed
            for (const auto &one : other.steps)
                if (one.id == plan.step && one.state == State::failed && one.failure)
                    ghost.failure = one.failure;
        return ghost;
    }
    if (const auto *other = plan.also.empty() ? nullptr : results.body(plan.also_body))
        for (const auto &one : other->steps)
            if (one.id == plan.also && one.state == State::failed) {
                ghost.failure = one.failure;
                return ghost;
            }
    if (it->state == State::suppressed || !it->solid)
        return ghost;
    if (it->state == State::check)
        ghost.check = it->check;
    ghost.about = it->solid->about;
    if (it->solid->mesh) { // a mesh from a file: it is drawn as it is
        ghost.mesh = it->solid->mesh;
        return ghost;
    }
    const auto before = it == body->steps.begin() ? nullptr : std::prev(it)->solid;
    const auto &after = it->solid->shape;
    // Only the volume and the box: the area and the counts of measure() are of no use here.
    const auto after_size = kernel::volume_and_box(after);
    if (!after_size) {
        ghost.failure = after_size.failure();
        return ghost;
    }
    kernel::Shape shape = after;
    double reach = diagonal(*after_size);
    if (before && before.get() != it->solid.get()) {
        // The body before the step comes from the cache and stays the same while a value of the step is set: measured once.
        const bool known = before_known && before_known->solid == before;
        const auto before_size = known ? kernel::Result<kernel::Measures>(before_known->size) : kernel::volume_and_box(before->shape);
        if (!before_size) {
            ghost.failure = before_size.failure();
            return ghost;
        }
        if (before_known && !known)
            *before_known = Measured{.solid = before, .size = *before_size};
        // The faces that the step made: the walls of what it adds, or of the hole that it leaves (R-FEAT-009 C2). Cheaper
        // than a boolean of before and after, which would take as long as the step (R-FEAT-008 C1).
        ghost.removes = after_size->volume < before_size->volume;
        reach = std::max(reach, diagonal(*before_size));
        const auto made = kernel::changed_faces(before->shape, after);
        if (!made) {
            ghost.failure = made.failure();
            return ghost;
        }
        shape = *made;
    } else if (before) {
        return ghost; // it changes nothing
    }
    const auto mesh = kernel::tessellate(shape, std::max(reach * PREVIEW_CHORD_SHARE, 0.001), PREVIEW_ANGLE);
    if (!mesh) {
        ghost.failure = mesh.failure();
        return ghost;
    }
    if (!mesh->triangles.empty())
        ghost.mesh = std::make_shared<const kernel::Mesh>(*mesh);
    return ghost;
}

Previewer::~Previewer() {
    {
        const std::scoped_lock guard(lock_);
        closing_ = true;
        listener_ = nullptr;
        drop();
    }
    changed_.notify_all();
    if (thread_.joinable())
        thread_.join();
}

void Previewer::drop() {
    if (running_)
        running_->stop = true;
    waiting_.reset();
    running_.reset();
    ready_.reset();
}

void Previewer::start_thread() {
    thread_ = std::thread(&Previewer::work, this);
}

std::uint64_t Previewer::request(PreviewPlan plan) {
    auto job = std::make_shared<Job>();
    job->plan = std::move(plan);
    job->number = ++last_;
    job->asked = std::chrono::steady_clock::now();
    bool failed = false;
    {
        const std::scoped_lock guard(lock_);
        drop();
        waiting_ = job;
        if (!thread_.joinable())
            try {
                start_thread();
            } catch (const std::system_error &) { // no preview this time; the next one tries again
                waiting_.reset();
                ready_ = Ghost{.number = job->number, .body = job->plan.body, .step = job->plan.step,
                               .failure = kernel::Failure{kernel::Error::out_of_memory, "The computer could not start another thread."}};
                failed = true;
            }
    }
    changed_.notify_all();
    if (failed) { // the shell wakes only through the listener, as for the failure of the worker
        const std::scoped_lock guard(lock_);
        if (listener_)
            listener_();
    }
    return job->number;
}

void Previewer::cancel() {
    {
        const std::scoped_lock guard(lock_);
        drop();
    }
    changed_.notify_all();
}

std::optional<Ghost> Previewer::take() {
    const std::scoped_lock guard(lock_);
    return std::exchange(ready_, std::nullopt);
}

bool Previewer::wait(std::chrono::milliseconds longest) const {
    std::unique_lock guard(lock_);
    return changed_.wait_for(guard, longest, [&] { return !waiting_ && !running_; });
}

void Previewer::set_listener(std::function<void()> listener) {
    const std::scoped_lock guard(lock_);
    listener_ = std::move(listener);
}

void Previewer::work() {
    while (true) {
        const auto job = next_job(lock_, changed_, closing_, waiting_, running_);
        if (!job)
            return;
        How how{cache_, types_};
        how.stop = &job->stop;
        how.steps = true;
        how.unkept = job->plan.step;
        std::optional<Ghost> ghost;
        try {
            if (const auto results = evaluate(job->plan.plan, how))
                ghost = ghost_of(*results, job->plan, &measured_);
        } catch (const std::exception &problem) {
            ghost = Ghost{.number = 0, .body = job->plan.body, .step = job->plan.step,
                          .failure = kernel::Failure{kernel::Error::out_of_memory, std::string("The preview stopped: ") + problem.what()}};
        }
        {
            const std::scoped_lock guard(lock_);
            // One that a newer one replaced, or that was cancelled meanwhile, is of no use (R-FEAT-008 C4).
            if (running_ == job) {
                running_.reset();
                if (ghost) {
                    ghost->number = job->number;
                    ghost->time = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - job->asked);
                    ready_ = std::move(ghost);
                    if (listener_)
                        listener_();
                }
            }
        }
        changed_.notify_all();
    }
}

} // namespace eval
