/**
 * @file
 * Computing a plan: only what changed, each step from the results of those before it (R-HIST-001, R-HIST-003).
 */
#pragma once

#include "core/eval/plan.h"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace eval {

/** How a step stands (R-HIST-003 C1). */
enum class State {
    built,
    check,      ///< Built, but someone should look at it.
    failed,     ///< Cannot be computed.
    not_built,  ///< Waits for a step that failed, or needs one that is off because of its condition.
    suppressed,
};

/** The name of a state as the events and views have it, such as `not_built`. */
const char *name(State state);

/** What became of a part that a step works on. */
struct Pick {
    naming::Reference reference;
    naming::Outcome outcome;
    /** What it looks like now, when it was found and How::renew is set. To be stored once all is rebuilt, not before. */
    std::optional<naming::Fingerprint> now = {};
};

/** What became of a step. */
struct StepReport {
    std::string id, name;
    State state = State::built;
    std::optional<kernel::Failure> failure = {}; ///< Of a failed one.
    std::string waits_for = {};                  ///< Of one not built: the name of the step that failed.
    double tolerance = 0;                        ///< As in Solid.
    std::string check = {};                      ///< The same.
    std::vector<Pick> picks = {};                ///< Of a step that works on parts of the body, unless it was not looked at.
    std::size_t unnamed = 0;                     ///< As in Solid.
    std::map<std::string, double> values = {};   ///< What it was computed with.
    std::shared_ptr<const Solid> solid = {};     ///< With How::steps: the body after it, or before it when it made nothing.
    std::optional<Key> key = {};                 ///< Of `solid`.
    std::string off = {};     ///< Of a suppressed one that is off because of its condition: the condition (R-PRM-012 C2).
    /**
     * Of one not built because it needs a step, or the shape of a step, that is off because of its condition: the name of that
     * step (R-PRM-012 C4). It passes on what it is given and is no failure; it is built again once that step is on.
     */
    std::string because = {};
    bool added = false; ///< As is_added(): the step of its ID is on another body.
};

/** What became of a body. */
struct BodyReport {
    std::string id, part;
    std::vector<StepReport> steps;
    bool up_to_date = true; ///< False while a step of it, or of a body that it uses, failed: it is then the last good one.
    std::string failed;     ///< The name of the first step that failed, when not up to date.
    std::shared_ptr<const Solid> solid;       ///< Null when it never had a shape.
    std::shared_ptr<const kernel::Mesh> mesh; ///< For the screen; null as `solid`, or when no meshes were asked for.
    std::optional<Key> key;                   ///< Of `solid`.
    std::string merged_into = {};             ///< As in Body: it is then not shown.
    std::string name = {};                    ///< As in Body.
    std::string material = {};                ///< As in Body.
};

/** The bodies of a document at one revision. */
struct Results {
    std::uint64_t job = 0, revision = 0;
    std::vector<BodyReport> bodies;
    std::size_t evaluated = 0; ///< Steps that were computed; the others came from the cache.
    std::size_t meshed = 0;    ///< Bodies that got new triangles.

    const BodyReport *body(std::string_view id) const; ///< Null when there is none.
};

/** How far the triangles for the screen may be from the surface, and the largest angle between two of them. */
inline constexpr double SCREEN_CHORD = 0.05, SCREEN_ANGLE = 12;

/** The triangles of a solid; those of a reference that has only triangles are as they are, whatever is asked for. */
kernel::Result<std::shared_ptr<const kernel::Mesh>> triangles_of(const Solid &solid, double chord, double angle);

/** With what, and for whom, a plan is computed. */
struct How {
    Cache &cache;
    const Registry &types = registry();
    bool meshes = false;                     ///< Whether bodies get their triangles for the screen.
    const Results *last_good = nullptr;      ///< Where the shape of a body comes from when it cannot be built now.
    const std::atomic<bool> *stop = nullptr; ///< Looked at before each step and before each mesh.
    std::function<void(const Body &, const StepReport &)> finished = {}; ///< Called after each step.
    naming::Resolver resolve = &naming::resolve; ///< For the tests of the corpus, which must notice a wrong one.
    bool renew = false;                          ///< Whether found picks get a new fingerprint.
    bool steps = false; ///< Whether each StepReport keeps the shape after it, for the pictures of the timeline (R-HIST-011).
    std::string unkept = {}; ///< A step whose result is computed but never kept in the cache: the one of a preview (R-FEAT-008 C2).
};

/** The key of a step that gets these results: everything it depends on (R-HIST-001 C2). Of a pick that is its path and
 * the parts that were found; what it looked like does not change the result. */
Key key_of(const Step &step, const StepType &type, const std::optional<Key> &body, const std::vector<Key> &others,
           const std::vector<naming::Outcome> &picks = {});

/** Computes a plan; nothing when it was stopped. What was finished until then stays in the cache. */
std::optional<Results> evaluate(const Plan &plan, const How &how);

/** What a member can do about a failure, in plain words. */
std::string advice(const kernel::Failure &failure);

} // namespace eval
