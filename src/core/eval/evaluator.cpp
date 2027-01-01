/**
 * @file
 * Computing a plan.
 */
#include "core/eval/evaluator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval {
namespace {

/** Computes the bodies of a plan one after the other. */
class Run {
  public:
    Run(const Plan &plan, const How &how) : plan_(plan), how_(how) {}

    std::optional<Results> all() {
        for (const auto &body : plan_.bodies)
            if (!one(body) || !retried())
                return {};
        waiting_ = false; // what still waits for a body is not built
        for (const auto &wait : waits_)
            if (!one(*wait.body))
                return {};
        std::map<std::string, std::size_t, std::less<>> order;
        for (const auto &body : plan_.bodies)
            order.emplace(body.id, order.size());
        std::stable_sort(results_.bodies.begin(), results_.bodies.end(),
                         [&](const auto &a, const auto &b) { return order[a.id] < order[b.id]; });
        return std::move(results_);
    }

  private:
    const Plan &plan_;
    const How &how_;
    Results results_;
    std::map<std::string, std::string> off_; ///< Steps that gave nothing, by ID, with that in words.
    /**
     * Steps that are off because of their condition, and those not built because they need one, by ID, with the name of the
     * step whose condition it is (R-PRM-012 C4); and the same for bodies that have no shape because of one.
     */
    std::map<std::string, std::string, std::less<>> gone_, gone_bodies_;
    /** A step that was built: on which body, the body before it and as it left it, and its key. */
    struct Built {
        std::string body;
        std::shared_ptr<const Solid> before; ///< Null for the first step of its body.
        std::shared_ptr<const Solid> solid;
        Key key;
    };
    /**
     * Of every body so far, by the ID of each step that was built. Step::repeats reads the steps of its own body from it,
     * Step::after those of any body. The shapes are shared with the results, so keeping them all costs no copy.
     *
     * A Run computes one plan on one thread (the only state shared with other threads is how_.stop, which is atomic), so
     * writing this across bodies needs no lock. It holds a step only once that step was built: the bodies of the plan
     * come in the order plan_of() gives them, and a step that names a step of another body in `after` uses that
     * body too (model_steps::use()), which puts it before. If bodies were ever computed in parallel, a step must still be
     * entered here before any step that names it runs, which that order and that link would have to keep guaranteeing.
     *
     * A feature that makes a step on two bodies, as a split does (R-FEAT-021), is kept twice: as `id@body` for each body,
     * and as `id` for the first body that built it. model_steps::last_before() names such a step with its body.
     */
    std::map<std::string, Built> after_;
    /**
     * Bodies that came to a step which names, in Step::after, a step of a body later in the plan: a lip on two bodies
     * (R-FEAT-034) reads each of them as it was before the lip. Each is computed again, from the cache up to that step, once
     * the step it waits for is built, though its body may wait for another one in turn: in a frame of four legs and four rails
     * every part waits for its neighbours (R-WOOD-006). Steps never wait in a ring, as each names only steps of features
     * before its own.
     */
    struct Wait {
        const Body *body;
        std::string later; ///< The ID of the body it waits for.
        std::string step;  ///< The step of that body, as in Step::after; empty when it needs the whole body.
    };
    std::vector<Wait> waits_;
    bool waiting_ = true; ///< Whether a body may still wait for a later one.

    /** Computes again the bodies that waited for a body or a step that is now computed; false when the run was stopped. */
    bool retried() {
        for (bool again = true; again;) {
            again = false;
            for (auto one_of = waits_.begin(); one_of != waits_.end(); ++one_of)
                if (results_.body(one_of->later) || after_.contains(one_of->step)) {
                    const auto *body = one_of->body;
                    waits_.erase(one_of);
                    if (!one(*body))
                        return false;
                    again = true;
                    break;
                }
        }
        return true;
    }

    /** The body of the plan, later than any computed so far, that has the step `id` (`step@body` or `step`); empty for none. */
    std::string later_body(const std::string &id) const {
        if (const auto at = id.find('@'); at != std::string::npos)
            return results_.body(id.substr(at + 1)) ? std::string() : id.substr(at + 1);
        for (const auto &body : plan_.bodies)
            for (const auto &step : body.steps)
                if (step.id == id && !results_.body(body.id))
                    return body.id;
        return {};
    }

    bool stopped() const { return how_.stop && how_.stop->load(); }

    /** A body as a step of Step::after left it, with the key of that step. */
    struct Left {
        std::string id; ///< Of the step.
        std::shared_ptr<const Solid> solid;
        Key key;
    };

    /** What a step gets from other bodies. */
    struct Others {
        std::vector<std::shared_ptr<const Solid>> solids; ///< Of Step::uses, in its order.
        std::vector<Key> keys;                            ///< Of `solids`.
        std::vector<Left> left;                           ///< Of Step::after, in its order.
        std::string outdated;                   ///< The step that failed in one of them.
        bool missing = false;                   ///< One has no shape at all.
        std::string later;                      ///< The body, not computed yet, of a step of Step::after.
        std::string awaited;                    ///< That step; empty when it is the whole body.
        std::optional<kernel::Failure> unknown; ///< One does not exist.

        /** What the key of the step takes from them: the keys of `solids`, then those of `left`. */
        std::vector<Key> all_keys() const {
            auto all = keys;
            for (const auto &one : left)
                all.push_back(one.key);
            return all;
        }
    };

    /** Whether a body waits for a later one. */
    bool waits_for_later(const std::string &id) const {
        return std::any_of(waits_.begin(), waits_.end(), [&](const auto &wait) { return wait.body->id == id; });
    }

    Others others_of(const Step &step) const {
        Others others;
        for (const auto &id : step.uses) {
            const auto *other = results_.body(id);
            if (!other) {
                if (const auto *left = waiting_for(step, id)) {
                    others.solids.push_back(left->solid);
                    others.keys.push_back(left->key);
                    continue;
                }
                if (waits_for_later(id)) { // so this one waits for it in turn
                    others.missing = true;
                    others.later = id;
                    others.outdated = name_of(id);
                    return others;
                }
                others.unknown = kernel::Failure{kernel::Error::bad_input, "What it is made from, " + id + ", is not there."};
                return others;
            }
            if (!other->up_to_date && others.outdated.empty())
                others.outdated = other->failed;
            if (!other->solid) {
                others.missing = true;
                return others;
            }
            others.solids.push_back(other->solid);
            others.keys.push_back(*other->key);
        }
        for (const auto &id : step.after) {
            const auto found = after_.find(id);
            if (found == after_.end()) {
                others.missing = true;
                others.later = later_body(id);
                others.awaited = id;
                if (others.outdated.empty())
                    others.outdated = name_of(id.substr(0, id.find('@')));
                return others;
            }
            others.left.push_back({id, found->second.solid, found->second.key});
        }
        return others;
    }

    /**
     * For a body `id` that waits for a later one, the step of it that `step` names in Step::after, as that step left it: the
     * body it uses goes no further than that (a split of a body with a lip on two bodies, R-FEAT-034). Null for none.
     */
    const Built *waiting_for(const Step &step, const std::string &id) const {
        if (!waits_for_later(id))
            return nullptr;
        for (const auto &after : step.after)
            if (const auto found = after_.find(after); found != after_.end() && found->second.body == id)
                return &found->second;
        return nullptr;
    }

    /** The name of a step of the plan, as people read it; its ID when there is none. */
    std::string name_of(const std::string &id) const {
        for (const auto &body : plan_.bodies)
            for (const auto &step : body.steps)
                if (step.id == id)
                    return step.name;
        return id;
    }

    /** Finds the parts that a step works on; why it cannot be computed when one is lost. */
    std::optional<kernel::Failure> find_picks(const Step &step, const std::shared_ptr<const Solid> &body,
                                              std::optional<naming::Index> &names, StepReport &now) const {
        // A body that a step switched off has no shape: what it made is lost for that reason (R-HIST-009 C3, R-HIST-005 C8).
        const bool switched_off = std::any_of(step.picks.begin(), step.picks.end(),
                                              [&](const auto &reference) { return !off(reference.path).first.empty(); });
        if (!body && !switched_off)
            return kernel::Failure{kernel::Error::bad_input, "There is no body before it."};
        if (body) {
            auto index = naming::Index::of(body->shape, {body, &body->faces});
            if (!index)
                return index.failure();
            names.emplace(std::move(*index));
        }
        std::size_t lost = 0, likely = 0;
        std::string reason;
        for (const auto &reference : step.picks) {
            Pick pick{reference, {}};
            if (auto maker = off(reference.path); !maker.first.empty()) {
                pick.outcome.maker = std::move(maker.first);
                pick.outcome.reason = std::move(maker.second);
            } else if (!names) {
                pick.outcome.reason = "There is no body before it";
            } else {
                auto outcome = how_.resolve(*names, reference);
                if (!outcome)
                    return outcome.failure();
                pick.outcome = std::move(*outcome);
            }
            lost += pick.outcome.state == naming::Outcome::State::lost;
            likely += pick.outcome.state == naming::Outcome::State::likely;
            if (reason.empty())
                reason = pick.outcome.reason;
            if (how_.renew && pick.outcome.state == naming::Outcome::State::found) {
                auto seen = naming::fingerprint(*names, reference.part, pick.outcome.numbers, reference.path);
                if (!seen)
                    return seen.failure();
                pick.now = std::move(*seen);
            }
            now.picks.push_back(std::move(pick));
        }
        const std::string kind = naming::name(step.picks.front().part);
        const auto some = [&](std::size_t count) {
            return count == 1 ? (kind == "edge" ? "An " : "A ") + kind : std::to_string(count) + " " + kind + "s";
        };
        if (lost > 0) {
            auto text = some(lost) + (lost == 1 ? " that it needs is" : " that it needs are") + " not there any longer";
            return kernel::Failure{kernel::Error::lost_reference, text + (reason.empty() ? "." : ": " + reason + ".")};
        }
        if (likely > 0)
            now.check = some(likely) + (likely == 1 ? " was" : " were") + " matched by likeness. Look whether it is right.";
        return {};
    }

    /** The name of the step off by its condition that `step` needs, through what it is given or what it picks; empty for none. */
    std::string gone_for(const Step &step, const std::string &body_gone) const {
        if (!step.because.empty())
            return step.because;
        const auto in = [](const auto &map, std::string_view id) {
            const auto found = map.find(id);
            return found == map.end() ? std::string() : found->second;
        };
        for (const auto &reference : step.picks)
            for (const auto &id : naming::ids_in(reference.path))
                if (auto root = in(gone_, id); !root.empty())
                    return root;
        for (const auto &id : step.repeats)
            if (auto root = in(gone_, id); !root.empty())
                return root;
        for (const auto &id : step.after)
            if (auto root = in(gone_, std::string_view(id).substr(0, id.find('@'))); !root.empty())
                return root;
        for (const auto &id : step.uses)
            if (auto root = in(gone_bodies_, id); !root.empty())
                return root;
        return body_gone;
    }

    /** The first step that made a part, or something that it was made from, and is not built: its ID, and that in words. */
    std::pair<std::string, std::string> off(const std::string &path) const {
        for (const auto &id : naming::ids_in(path))
            if (const auto found = off_.find(id); found != off_.end())
                return *found;
        return {};
    }

    /** The result of a step of the body `body_id`, from the cache or computed. */
    kernel::Result<std::shared_ptr<const Solid>> made(const std::string &body_id, const Step &step, const std::shared_ptr<const Solid> &body,
                                                      const std::optional<Key> &body_key, const Others &others, Key &key, StepReport &now) {
        if (step.problem)
            return *step.problem;
        if (others.unknown)
            return *others.unknown;
        const auto type = how_.types.find(step.type);
        if (type == how_.types.end())
            return kernel::Failure{kernel::Error::bad_input, "This HackCAD does not know this kind of step."};
        std::optional<naming::Index> names;
        std::vector<naming::Outcome> picks;
        if (!step.picks.empty()) {
            if (auto problem = find_picks(step, body, names, now))
                return std::move(*problem);
            for (const auto &pick : now.picks)
                picks.push_back(pick.outcome);
        }
        key = key_of(step, type->second, body_key, others.all_keys(), picks);
        const bool keep = step.id != how_.unkept;
        if (const auto known = keep ? how_.cache.find(key) : Kept{}; known.solid)
            return known.solid;
        else if (known.failure)
            return *known.failure;

        Inputs inputs{step, body.get(), {}, std::move(picks), names ? &*names : nullptr};
        for (const auto &other : others.solids)
            inputs.others.push_back(other.get());
        for (const auto &left : others.left)
            inputs.left.emplace(left.id, left.solid.get());
        for (const auto &id : step.repeats) {
            auto found = after_.find(id + "@" + body_id);
            if (found == after_.end())
                found = after_.find(id);
            if (found == after_.end() || found->second.body != body_id)
                return kernel::Failure{kernel::Error::lost_reference, "A step that it repeats, " + id + ", is not built before it."};
            inputs.repeated.emplace_back(found->second.before.get(), found->second.solid.get());
        }
        ++results_.evaluated;
        bool probed = false;
        auto result = run(type->second, inputs, &probed);
        if (!result) {
            // The same inputs fail again, except when there was no memory, or when a kept shape is not what its hash says.
            if (keep && !probed && !step.data && result.failure().error != kernel::Error::out_of_memory)
                how_.cache.keep(key, {{}, {}, std::make_shared<const kernel::Failure>(result.failure())});
            return result.failure();
        }
        auto solid = std::make_shared<const Solid>(*result);
        if (keep)
            how_.cache.keep(key, {solid, {}, {}});
        return solid;
    }

    /** The triangles of a body for the screen. */
    kernel::Result<std::shared_ptr<const kernel::Mesh>> mesh_of(const Solid &solid, const Key &of) {
        if (solid.mesh)
            return solid.mesh;
        const auto key = Hasher().add("mesh").add(of).add(SCREEN_CHORD).add(SCREEN_ANGLE).key();
        if (const auto known = how_.cache.find(key); known.mesh)
            return known.mesh;
        ++results_.meshed;
        auto mesh = triangles_of(solid, SCREEN_CHORD, SCREEN_ANGLE);
        if (mesh)
            how_.cache.keep(key, {{}, *mesh, {}});
        return mesh;
    }

    /** Computes a body; false when the run was stopped. */
    bool one(const Body &body) {
        BodyReport report{body.id, body.part, {}, true, {}, {}, {}, {}, body.merged_into, body.name, body.material};
        const auto fail = [&](const std::string &step) {
            if (report.up_to_date)
                report.failed = step;
            report.up_to_date = false;
        };
        bool waiting = false; // for a step that failed
        std::string body_gone; // the step off by its condition that left the body without a shape so far
        std::shared_ptr<const Solid> solid;
        std::optional<Key> key;
        for (const auto &step : body.steps) {
            if (stopped())
                return false;
            StepReport now{step.id, step.name};
            now.added = is_added(step);
            now.values = step.values;
            if (step.suppressed) {
                now.state = State::suppressed;
                now.off = step.off;
                if (!step.off.empty()) {
                    gone_[step.id] = step.name;
                    if (!solid && body_gone.empty())
                        body_gone = step.name;
                }
            } else if (waiting) {
                now.state = State::not_built;
                now.waits_for = report.failed;
            } else if (auto root = gone_for(step, solid ? std::string() : body_gone); !root.empty()) {
                now.state = State::not_built; // passes on what it is given, and is no failure (R-PRM-012 C4)
                now.because = root;
                gone_[step.id] = std::move(root);
            } else if (const auto others = others_of(step); others.missing) {
                if (waiting_ && !others.later.empty() && others.later != body.id) {
                    waits_.push_back({&body, others.later, others.awaited});
                    return true;
                }
                fail(others.outdated);
                waiting = true;
                now.state = State::not_built;
                now.waits_for = others.outdated;
            } else {
                Key its;
                const auto result = made(body.id, step, solid, key, others, its, now);
                if (result) {
                    after_[step.id + "@" + body.id] = {body.id, solid, *result, its};
                    after_.try_emplace(step.id, Built{body.id, solid, *result, its});
                    solid = *result;
                    key = its;
                    now.tolerance = solid->tolerance;
                    if (now.check.empty())
                        now.check = solid->check;
                    now.unnamed = solid->unnamed;
                    now.state = now.check.empty() ? State::built : State::check;
                    if (!others.outdated.empty())
                        fail(others.outdated); // built, but from the last good shape of another body
                } else {
                    now.state = State::failed;
                    now.failure = result.failure();
                    if (!step.missing.empty())
                        now.failure->reason = step.missing + " " + now.failure->reason;
                    fail(step.name);
                    waiting = true;
                }
            }
            if (now.state == State::suppressed)
                off_.emplace(step.id, step.name + " is suppressed");
            else if (now.state == State::failed || now.state == State::not_built)
                off_.emplace(step.id, step.name + " is not built");
            if (how_.steps) {
                now.solid = solid;
                now.key = key;
            }
            if (how_.finished)
                how_.finished(body, now);
            report.steps.push_back(std::move(now));
        }
        if (!waiting && !solid && !body_gone.empty())
            gone_bodies_[body.id] = body_gone;
        if (!waiting && solid && how_.meshes && body.merged_into.empty()) {
            if (stopped())
                return false;
            if (const auto mesh = mesh_of(*solid, *key)) {
                report.mesh = *mesh;
            } else {
                const auto last = std::find_if(report.steps.rbegin(), report.steps.rend(),
                                               [](const auto &step) { return step.state != State::suppressed; });
                last->state = State::failed;
                last->failure = mesh.failure();
                fail(last->name);
                waiting = true;
            }
        }
        if (!waiting) {
            report.solid = std::move(solid);
            report.key = key;
        } else if (const auto *good = how_.last_good ? how_.last_good->body(body.id) : nullptr) {
            report.solid = good->solid;
            report.mesh = good->mesh;
            report.key = good->key;
        }
        results_.bodies.push_back(std::move(report));
        return true;
    }
};

} // namespace

kernel::Result<std::shared_ptr<const kernel::Mesh>> triangles_of(const Solid &solid, double chord, double angle) {
    if (solid.mesh)
        return solid.mesh;
    auto made = kernel::tessellate(solid.shape, chord, angle);
    if (!made)
        return made.failure();
    return std::make_shared<const kernel::Mesh>(std::move(*made));
}

const char *name(State state) {
    switch (state) {
    case State::built: return "built";
    case State::check: return "check";
    case State::failed: return "failed";
    case State::not_built: return "not_built";
    case State::suppressed: break;
    }
    return "suppressed";
}

const BodyReport *Results::body(std::string_view id) const {
    for (const auto &one : bodies)
        if (one.id == id)
            return &one;
    return nullptr;
}

Key key_of(const Step &step, const StepType &type, const std::optional<Key> &body, const std::vector<Key> &others,
           const std::vector<naming::Outcome> &picks) {
    Hasher hasher;
    hasher.add("step").add(kernel::version()).add(step.type).add(static_cast<std::uint64_t>(type.version));
    hasher.add(step.id); // the names of its faces start with it
    hasher.add(static_cast<std::uint64_t>(step.values.size()));
    for (const auto &[name, value] : step.values)
        hasher.add(name).add(value);
    hasher.add(static_cast<std::uint64_t>(step.references.size()));
    for (const auto &[name, value] : step.references)
        hasher.add(name).add(value);
    hasher.add(static_cast<std::uint64_t>(step.repeats.size()));
    for (const auto &id : step.repeats)
        hasher.add(id);
    hasher.add(static_cast<std::uint64_t>(body ? 1 : 0));
    if (body)
        hasher.add(*body);
    for (const auto &other : others)
        hasher.add(other);
    hasher.add(static_cast<std::uint64_t>(picks.size()));
    for (std::size_t i = 0; i < picks.size(); ++i) {
        hasher.add(step.picks[i].path).add(static_cast<std::uint64_t>(step.picks[i].part));
        hasher.add(static_cast<std::uint64_t>(picks[i].numbers.size()));
        for (const auto number : picks[i].numbers)
            hasher.add(static_cast<std::uint64_t>(number));
    }
    return hasher.key();
}

std::optional<Results> evaluate(const Plan &plan, const How &how) { return Run(plan, how).all(); }

std::string advice(const kernel::Failure &failure) {
    using kernel::Error;
    switch (failure.error) {
    case Error::open_profile:
    case Error::self_crossing:
    case Error::hole_outside: return "Repair the outline in its sketch.";
    case Error::zero_distance: return "Give it a distance of more than 0.001 mm.";
    case Error::direction_in_plane: return "Choose a direction that leaves the plane of the sketch.";
    case Error::bad_input: return "Change its sizes, or the parameters that they come from.";
    case Error::empty_result: return "Move it or change its size, so that something is left of the shape.";
    case Error::lost_reference: return "Choose another one for it, or undo the last change.";
    case Error::taper_closes: return "Make the taper smaller, or the distance shorter.";
    case Error::touches_nothing: return "Turn the direction round, or move it onto the body.";
    case Error::end_not_met: return "Choose a face that the shape reaches, or give a distance.";
    case Error::face_vanishes: return "Make the distance smaller.";
    case Error::profile_crosses_axis: return "Move the profile or the axis, so that the profile lies on one side of it.";
    case Error::axis_not_in_plane: return "Choose an axis in the plane of the sketch.";
    case Error::path_too_tight: return "Make the profile smaller, or the bends of the path wider.";
    case Error::path_leaves_face: return "Keep the path on the face and the faces that continue it smoothly.";
    case Error::guide_misses_profile: return "Draw the guide curve so that it touches every profile.";
    case Error::same_plane: return "Put neighbouring profiles in different planes.";
    case Error::too_large: return "Make the size smaller.";
    case Error::cannot_round: return "Use a chamfer instead.";
    case Error::blend_failed: return "Use standard corners.";
    case Error::bad_count: return "Give a whole number of copies from 0 to 1000.";
    case Error::bodies_do_not_touch: return "Move the bodies so that they touch, or keep them apart.";
    case Error::touches_on_edge_only: return "Move the bodies so that they share a face, not only an edge or a corner.";
    case Error::nothing_left: return "Move the bodies, or choose another way to combine them.";
    case Error::wall_too_thick: return "Make the wall thinner, or open another face.";
    case Error::layers_do_not_fit: return "Make the wall, the gap or the liner thinner.";
    case Error::cannot_draft: return "Leave out the faces it names, or choose another pull direction.";
    case Error::corner_too_tight: return "Make the profile narrower, round the corner more, or move the profile with Inset.";
    case Error::not_closed_opening: return "Pick the edge of a closed opening.";
    case Error::no_common_plane: return "Pick two bodies whose walls meet on one flat plane, such as the two halves of a split.";
    case Error::no_wall_on_seam: return "Shell the bodies first, so that a wall runs round the plane where they meet.";
    case Error::out_of_memory: return "Close other projects or programs, then change a size.";
    case Error::kernel_failure: break;
    }
    return "Try a slightly different size, or undo the last change.";
}

} // namespace eval
