/**
 * @file
 * Previews: what one step that is being set would make, computed beside the rebuild against the shapes it already has, and
 * never kept (R-FEAT-008).
 *
 * Who owns what: the caller's thread gives an unchangeable plan and takes the ghost over with take(); the thread of the
 * previewer owns a job until then. Only the newest request counts: one that waits is replaced, and what an older one makes
 * is dropped.
 */
#pragma once

#include "core/eval/evaluator.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <string_view>
#include <thread>

namespace eval {

/** How coarse the triangles of a ghost are: the chord as a share of the diagonal of the body, and the largest angle (R-FEAT-008 C2). */
inline constexpr double PREVIEW_CHORD_SHARE = 0.005, PREVIEW_ANGLE = 20;

/** What a preview computes: the body of a step, with the bodies it uses, up to and with that step. */
struct PreviewPlan {
    Plan plan;
    std::string body, step; ///< The IDs.
    std::string also_body = {}, also = {}; ///< The other half of an interface of two parts (R-SKT-045), which has to be possible too; else empty.
};

/** The ID of the feature that is new in `after`, or else the first one that is different; empty when there is none. Of an interface of two parts it is the step that cuts. */
std::string changed_feature(const core::Model &before, const core::Model &after);

/** The plan to preview a step of a model with; nothing when the step makes no shape, or is behind the rollback bar. */
std::optional<PreviewPlan> preview_plan(const core::Model &model, std::string_view step);

/** What a preview made. */
struct Ghost {
    std::uint64_t number = 0;
    std::string body, step;
    std::optional<kernel::Failure> failure = {}; ///< Why the step cannot be built; then there is no mesh.
    bool removes = false;                        ///< Whether the mesh is the material that the step takes away.
    std::string check = {};                      ///< Of a step that is built but worth a look: what to look at.
    std::string about = {};                      ///< As in Solid.
    std::shared_ptr<const kernel::Mesh> mesh = {}; ///< Coarse; null when the step fails or changes nothing.
    std::size_t evaluated = 0;                   ///< Steps that were computed for it.
    std::chrono::milliseconds time{0};           ///< From the request to the end.
};

/** The volume and box of a body before the step, kept from one preview to the next: while a value is set, that body stays the same. */
struct Measured {
    std::shared_ptr<const Solid> solid = {};
    kernel::Measures size = {};
};

/**
 * The ghost of a step that was computed: the part that it adds, or the one that it takes away, as a coarse mesh.
 * @param before what an earlier call measured of the body before the step; used when it is that body, and then kept for the next
 */
Ghost ghost_of(const Results &results, const PreviewPlan &plan, Measured *before = nullptr);

/** Computes one preview at a time, always the newest. All functions are for one thread, that of the document. */
class Previewer {
  public:
    explicit Previewer(Cache &cache = shared_cache(), const Registry &types = registry()) : cache_(cache), types_(types) {}

    /** Stops what runs and waits for its current step, which the kernel cannot interrupt. */
    ~Previewer();
    Previewer(const Previewer &) = delete;
    Previewer &operator=(const Previewer &) = delete;

    /** Asks for a preview and returns its number at once; an older one that waits or runs is dropped (R-FEAT-008 C4). */
    std::uint64_t request(PreviewPlan plan);

    /** Drops what waits, runs or was not taken: the tool has ended. */
    void cancel();

    /** The ghost that is ready, once; nothing when none is. */
    std::optional<Ghost> take();

    /** Waits until nothing waits or runs, but not longer than this; false when something still does. */
    bool wait(std::chrono::milliseconds longest) const;

    /** Called from the other thread when take() has something new. It must only wake its own thread. */
    void set_listener(std::function<void()> listener);

  protected:
    /** Starts the thread of the previewer; a test replaces it with one that fails. */
    virtual void start_thread();

  private:
    struct Job {
        PreviewPlan plan;
        std::uint64_t number = 0;
        std::chrono::steady_clock::time_point asked;
        std::atomic<bool> stop{false};
    };

    void work();
    void drop(); ///< Needs the lock.

    Cache &cache_;
    const Registry &types_;
    std::uint64_t last_ = 0;
    Measured measured_; ///< Only for the thread of the previewer.

    mutable std::mutex lock_; ///< For all that follows.
    mutable std::condition_variable changed_;
    std::shared_ptr<Job> waiting_, running_;
    std::optional<Ghost> ready_;
    std::function<void()> listener_;
    bool closing_ = false;
    std::thread thread_; ///< Started by the first request.
};

} // namespace eval
