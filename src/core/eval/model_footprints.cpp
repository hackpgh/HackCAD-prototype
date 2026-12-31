#include "core/eval/model_footprints.h"

#include "core/attach/attachment.h"
#include "core/eval/model_imports.h"
#include "core/eval/model_library.h"
#include "core/eval/model_patterns.h"
#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/library/build.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_footprints {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::Vec3;
using model_steps::dot;
using model_steps::minus;
using model_steps::reference;
using model_steps::times;

constexpr std::string_view FOOTPRINT = "footprint", COPIES = "footprint_copies";
/** Nearer than this, in mm, a part touches a body. */
constexpr double TOUCHES = 1e-4;
/** How far, in mm, a mount is sunk to see whether it stands on the body with all of its foot. */
constexpr double SUNK = 0.05;

/** The IDs in a list with spaces between them. */
std::vector<std::string> ids_of(std::string_view list) {
    std::vector<std::string> ids;
    while (!list.empty()) {
        const auto end = std::min(list.find(' '), list.size());
        if (end > 0)
            ids.emplace_back(list.substr(0, end));
        list.remove_prefix(std::min(end + 1, list.size()));
    }
    return ids;
}

std::string list_of(const std::vector<std::string> &ids) {
    std::string list;
    for (const auto &id : ids)
        list += (list.empty() ? "" : " ") + id;
    return list;
}

/** Whether the host has a round hole along a piece's axis, as large or larger (R-LIB-006 C2). */
bool has_hole(const std::vector<kernel::Bore> &bores, const Vec3 &at, const Vec3 &axis, double diameter) {
    return std::any_of(bores.begin(), bores.end(), [&](const auto &bore) {
        const double along = dot(bore.direction, axis);
        const auto off = minus(at, bore.start);
        const auto aside = minus(off, times(bore.direction, dot(off, bore.direction)));
        return 1 - along * along < 1e-10 && dot(aside, aside) < 1e-4 && bore.diameter >= diameter - 1e-3;
    });
}

/** Where the footprint is cut: the part itself, or the copies that Inputs::left has of it. */
kernel::Result<std::vector<Copy>> places_of(const Inputs &inputs, const library::Part &part) {
    const auto &step = inputs.step;
    const auto from = ids_of(reference(step, "from"));
    if (from.empty()) {
        const auto at = model_library::placement(inputs, part);
        if (!at)
            return at.failure();
        return std::vector<Copy>{{*at, step.id, {}}};
    }
    std::vector<Copy> copies;
    for (const auto &[id, solid] : inputs.left)
        if (const auto at = id.find('@'); at != std::string::npos && solid && solid->copies &&
                                          std::find(from.begin(), from.end(), id.substr(at + 1)) != from.end())
            std::copy_if(solid->copies->begin(), solid->copies->end(), std::back_inserter(copies),
                         [&](const Copy &copy) { return reference(step, "all") == "yes" || copy.by == step.id; });
    return copies;
}

/** A piece of the part at the place of a copy, its faces called `name` and their number. */
kernel::Result<features::Named> named_at(const kernel::Shape &shape, const Copy &copy, const std::string &name) {
    const auto placed = kernel::placed(shape, copy.at);
    if (!placed)
        return placed.failure();
    features::Named named{placed->shape, {}};
    for (const auto &from : placed->faces)
        named.faces.push_back(from.empty() ? std::vector<std::string>{} : std::vector{name + std::to_string(from.front().number)});
    return named;
}

/** The volume that two shapes have in common; 0 when they have none. */
kernel::Result<double> common_volume(const kernel::Shape &a, const kernel::Shape &b) {
    const auto common = kernel::combine(kernel::Boolean::intersect, a, b);
    if (!common)
        return common.failure().error == Error::empty_result ? kernel::Result<double>(0.0) : kernel::Result<double>(common.failure());
    const auto measured = kernel::measure(*common);
    if (!measured)
        return measured.failure();
    return measured->volume;
}

/** The host as it is cut so far, and what is needed to cut it. */
struct Host {
    const Step &step;
    const library::Part &part;
    const std::vector<library::PlacedCut> &cuts;
    std::vector<kernel::Bore> bores;
    bool chosen = false; ///< By the member: whatever a piece meets is cut, whether the part touches the body or not.
    Solid solid;
    std::optional<kernel::Shape> shape = {}; ///< Of the part, once it is needed.
    std::size_t missed = 0;

    /** Whether a copy of the part touches the body. */
    kernel::Result<bool> touched_by(const Copy &copy) {
        if (!shape) {
            auto built = library::build(part, reference(step, "size"), model_library::settings_of(step));
            if (const auto *refusal = std::get_if<core::Refusal>(&built))
                return Failure{Error::bad_input, refusal->reason};
            shape = std::get<kernel::Shape>(std::move(built));
        }
        const auto placed = kernel::placed(*shape, copy.at);
        if (!placed)
            return placed.failure();
        const auto apart = kernel::gap(solid.shape, placed->shape);
        if (!apart)
            return apart.failure();
        return *apart <= TOUCHES;
    }

    /** How the faces of a piece of a copy are called: `<step>/cut-1/face-2`, or `add-1` or `trim-1` for the pieces of a mount. */
    std::string name_of(const Copy &copy, std::string_view piece, std::size_t n) const {
        return step.id + (copy.label.empty() ? "" : "/copy-" + copy.label) + "/" + std::string(piece) + "-" + std::to_string(n) + "/face-";
    }

    /** What holds a copy, at its place, its faces named (R-ASM-007 C1). */
    kernel::Result<features::Named> mount_at(const Copy &copy, const library::MountPieces &pieces) const {
        std::optional<features::Named> mount;
        for (std::size_t n = 1; n <= pieces.add.size(); ++n) {
            auto piece = named_at(pieces.add[n - 1].shape, copy, name_of(copy, "add", n));
            if (!piece)
                return piece.failure();
            if (auto problem = model_steps::join_into(mount, std::move(*piece)))
                return std::move(*problem);
        }
        if (!mount)
            return Failure{Error::bad_input, "The mount adds nothing."};
        Solid trimmed{mount->shape, mount->faces};
        for (std::size_t n = 1; n <= pieces.cut.size(); ++n) {
            const auto piece = named_at(pieces.cut[n - 1].shape, copy, name_of(copy, "trim", n));
            if (!piece)
                return piece.failure();
            auto made = model_steps::cut_by(trimmed, *piece);
            if (!made)
                return made.failure();
            trimmed = std::move(*made);
        }
        return features::Named{trimmed.shape, trimmed.faces};
    }

    /** Joins what holds a copy to the body; false when it does not stand on the body with all of its foot (C6). */
    kernel::Result<bool> add_mount(const Copy &copy, const library::MountPieces &pieces) {
        const auto mount = mount_at(copy, pieces);
        if (!mount)
            return mount.failure();
        // Sunk a little into the seat, what is below it is all in the body when the foot stands on material everywhere.
        const auto down = times(kernel::turned_by(copy.at, {0, 0, -1}), SUNK);
        const auto sunk = kernel::moved(mount->shape, down);
        if (!sunk)
            return sunk.failure();
        const auto whole = kernel::measure(mount->shape);
        const auto above = common_volume(*sunk, mount->shape), inside = common_volume(*sunk, solid.shape);
        if (!whole)
            return whole.failure();
        if (!above)
            return above.failure();
        if (!inside)
            return inside.failure();
        const double foot = whole->volume - *above;
        if (*inside < foot * (1 - 1e-3) || foot <= 0)
            return false;
        double tolerance = 0;
        const auto made = kernel::combine_traced(kernel::Boolean::join, solid.shape, mount->shape, &tolerance);
        if (!made)
            return made.failure();
        solid = Solid{made->shape, naming::follow(made->faces, {&solid.faces, &mount->faces}), std::max(tolerance, solid.tolerance)};
        return true;
    }

    /** Cuts piece `n` of a copy; false when it meets no material. */
    kernel::Result<bool> cut(const Copy &copy, std::size_t n) {
        const auto &piece = cuts[n - 1];
        if (has_hole(bores, kernel::applied(copy.at, piece.at), kernel::turned_by(copy.at, {0, 0, -1}), piece.diameter))
            return true;
        const auto tool = named_at(piece.shape, copy, name_of(copy, "cut", n));
        if (!tool)
            return tool.failure();
        const auto apart = kernel::gap(solid.shape, tool->shape);
        if (!apart)
            return apart.failure();
        if (*apart > 1e-6)
            return false;
        auto made = model_steps::cut_by(solid, *tool);
        if (!made && made.failure().error == Error::touches_nothing)
            return false;
        if (!made)
            return made.failure();
        const auto before = kernel::measure(solid.shape), after = kernel::measure(made->shape);
        if (before && after && std::abs(before->volume - after->volume) <= 1e-6 * std::max(1.0, before->volume))
            return false;
        solid = std::move(*made);
        return true;
    }

    /** Cuts the pieces of a copy; a problem when that cannot be done. */
    std::optional<Failure> cut_all(const Copy &copy, bool only) {
        if (!chosen) {
            const auto touched = touched_by(copy);
            if (!touched)
                return touched.failure();
            if (!*touched)
                return {};
        }
        std::size_t without = 0;
        for (std::size_t n = 1; n <= cuts.size(); ++n) {
            const auto done = cut(copy, n);
            if (!done)
                return done.failure();
            without += *done ? 0 : 1;
        }
        if (without > 0 && !only && chosen) { // a copy that stands on another body misses this one, which is no fault
            const auto touched = touched_by(copy);
            if (!touched)
                return touched.failure();
            if (!*touched)
                return {};
        }
        missed += without;
        return {};
    }
};

/** Whether a body can be one that a copy is cut into: made in the project, and not part of another by now. */
bool can_be_cut(const Plan &plan, const Body &body, std::string_view part) {
    return body.part == part && body.merged_into.empty() && !body.steps.empty() && !origin_of(plan, body) &&
           !model_imports::is_left_out(body) && body.steps.front().type != "library_part" && body.steps.front().type != "board_component";
}

/** The last step of a body that is on, named with the body. */
std::string last_step(const Body &body) {
    const auto last = std::find_if(body.steps.rbegin(), body.steps.rend(), [](const Step &step) { return !step.suppressed; });
    return last == body.steps.rend() ? std::string() : last->id + "@" + body.id;
}

/** Whether a body is made from the whole of another, not from it as a step left it: that one cannot wait for it then. */
bool takes_all_of(const Body &body, const Body &other) {
    const auto left_by = [&](const std::string &after) {
        return std::any_of(other.steps.begin(), other.steps.end(), [&](const Step &one) { return after == one.id || after == one.id + "@" + other.id; });
    };
    return std::any_of(body.steps.begin(), body.steps.end(), [&](const Step &step) {
        return std::find(step.uses.begin(), step.uses.end(), other.id) != step.uses.end() &&
               std::none_of(step.after.begin(), step.after.end(), left_by);
    });
}

/** The step that cuts copies of a part into one more body: as its footprint `like`, without the place of the part itself. */
Step copies_step(const Step &like, const Step &made) {
    Step step{made.id, made.name, std::string(COPIES), {}, {}};
    for (const auto &[name, value] : like.values)
        if (name.starts_with("gap."))
            step.values.emplace(name, value);
    for (const auto &[name, text] : like.references)
        if (name == "part" || name == "size" || name == "of" || name == "data" || name == "mount" || name.starts_with("set."))
            step.references.emplace(name, text);
    step.data = like.data;
    step.problem = like.problem;
    step.suppressed = made.suppressed || like.suppressed;
    step.off = made.suppressed ? made.off : like.off;
    return step;
}

/** Puts a step onto every body that a copy in `from` may touch, beside those in `without`. */
void onto_others(Plan &plan, const Step &step, const std::vector<std::string> &from, const std::set<std::string> &without,
                 const std::set<std::string> &chosen, std::string_view part) {
    for (auto &body : plan.bodies) {
        if (without.contains(body.id) || !can_be_cut(plan, body, part) ||
            std::any_of(from.begin(), from.end(), [&](const auto &id) { return takes_all_of(*body_in(plan, id), body); }))
            continue;
        auto one = step;
        one.references["body"] = body.id;
        if (chosen.contains(body.id))
            one.references["chosen"] = "yes";
        body.steps.push_back(std::move(one));
    }
}

/** Leaves the copies in a body out of the steps that cut them so far: a pattern places each of them anew. */
void leave_out(Plan &plan, const std::string &from) {
    for (auto &body : plan.bodies)
        for (auto &step : body.steps) {
            if (step.type != FOOTPRINT && step.type != COPIES)
                continue;
            auto ids = ids_of(reference(step, "from"));
            if (ids.empty() ? reference(step, "of") != from : std::erase(ids, from) == 0)
                continue;
            if (ids.empty())
                step.references["dropped"] = "yes";
            else
                step.references["from"] = list_of(ids);
        }
}

} // namespace

const Body *origin_of(const Plan &plan, const Body &body) {
    const auto *at = &body;
    for (std::size_t i = 0; at && i <= plan.bodies.size(); ++i) {
        if (at->steps.empty())
            return nullptr;
        const auto &first = at->steps.front();
        if (first.type == "library_part" || (first.type == "mirror" && !reference(first, "part").empty())) // or an unlinked mirror
            return at;
        if (first.type != "mirror")
            return nullptr;
        at = body_in(plan, reference(first, "original"));
    }
    return nullptr;
}

std::size_t copies_in(const Plan &plan, const Body &body) {
    if (body.steps.empty() || body.steps.front().suppressed)
        return 0;
    auto copies = static_cast<std::size_t>(model_steps::value(body.steps.front(), "copies", 1)); // an unlinked mirror may have several
    if (const auto *original = body_in(plan, reference(body.steps.front(), "original")); original && original != &body)
        copies = copies_in(plan, *original);
    for (const auto &step : body.steps)
        if (step.type == "pattern" && !step.suppressed && step.repeats.empty())
            copies *= model_patterns::copies_of(step);
    return copies;
}

std::optional<Cutter> cutter_of(const Plan &plan, const Body &origin) {
    if (const auto &first = origin.steps.front(); first.type == "mirror") {
        const auto hosts = ids_of(reference(first, "hosts"));
        return reference(first, "cuts") == "yes" ? std::optional(Cutter{first, {hosts.begin(), hosts.end()}}) : std::nullopt;
    }
    std::optional<Cutter> cutter;
    for (const auto &one : plan.bodies)
        for (const auto &step : one.steps)
            if (step.type == FOOTPRINT && reference(step, "of") == origin.id) {
                if (!cutter)
                    cutter = Cutter{step, {}};
                else if (cutter->like.suppressed)
                    cutter->like = step;
                cutter->chosen.insert(one.id);
            }
    return cutter;
}

void take_gaps(Step &step, const core::Model &model, std::string_view part) {
    const core::Part *in = nullptr;
    for (const auto &one : model.parts)
        if (one->id == part)
            in = one.get();
    for (const auto fit : {features::Fit::clearance, features::Fit::running, features::Fit::slip, features::Fit::press})
        step.values["gap." + std::string(features::name(fit))] = features::gap_of(model, in, fit).value;
}

kernel::Result<std::vector<library::PlacedCut>> cuts_of(const Step &step, const library::Part &part) {
    library::Gaps gaps;
    for (const auto &[name, gap] : step.values)
        if (name.starts_with("gap."))
            gaps.emplace(name.substr(4), gap);
    const auto cuts = library::cuts_of(part, reference(step, "size"), model_library::settings_of(step), gaps);
    if (const auto *refusal = std::get_if<core::Refusal>(&cuts))
        return Failure{Error::bad_input, refusal->reason};
    return std::get<std::vector<library::PlacedCut>>(cuts);
}

kernel::Result<Solid> footprint(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!inputs.body)
        return Failure{Error::lost_reference, "There is no body to cut the footprint into."};
    if (reference(step, "dropped") == "yes")
        return *inputs.body;
    const auto part = model_library::part_of(step);
    if (!part)
        return part.failure();
    const auto copies = places_of(inputs, *part);
    if (!copies)
        return copies.failure();
    if (copies->empty())
        return *inputs.body;
    const auto cuts = cuts_of(step, *part);
    if (!cuts)
        return cuts.failure();
    auto bores = kernel::bores(inputs.body->shape);
    if (!bores)
        return bores.failure();
    const bool chosen = step.type == FOOTPRINT || reference(step, "chosen") == "yes", only = reference(step, "from").empty();
    Host host{step, *part, *cuts, std::move(*bores), chosen, *inputs.body};
    const bool mounts = reference(step, "mount") == "yes";
    if (mounts) {
        const auto pieces = library::mount_of(*part, reference(step, "size"), model_library::settings_of(step));
        if (const auto *refusal = std::get_if<core::Refusal>(&pieces))
            return Failure{Error::bad_input, refusal->reason};
        for (const auto &copy : *copies) {
            const auto touched = only ? kernel::Result<bool>(true) : host.touched_by(copy);
            if (!touched)
                return touched.failure();
            if (!*touched)
                continue;
            const auto stands = host.add_mount(copy, std::get<library::MountPieces>(pieces));
            if (!stands)
                return stands.failure();
            if (!*stands) // R-ASM-007 C6
                return Failure{Error::touches_nothing, "What holds " + part->name + " does not stand on the body with all of its foot any longer."};
        }
    }
    for (const auto &copy : *copies)
        if (auto problem = host.cut_all(copy, only))
            return std::move(*problem);
    if (mounts && host.missed > 0)
        return Failure{Error::touches_nothing, "A hole for " + part->name + " does not meet the body any longer."};
    if (host.missed > 0) // R-LIB-006 C7: reported, and the part stays
        host.solid.check = host.missed == 1 ? std::string("1 hole misses the part.") : std::to_string(host.missed) + " holes miss the part.";
    return std::move(host.solid);
}

void read_footprint(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto *of = model_steps::text_of(feature.params, "of");
    const auto owner = of ? core::attach::feature_of(model, *of) : nullptr;
    if (!owner || owner->type != "library_part")
        return model_steps::refuse(step, Error::lost_reference, "The part it belongs to is not there any longer.");
    if (feature.params.contains("joint")) { // of a part placed in Assembly, which stands in a part of its own (R-ASM-006 C5)
        auto here = feature;
        for (const char *name : {"part", "size", "as"})
            if (const auto found = owner->params.find(name); found != owner->params.end())
                here.params.insert_or_assign(name, found->second);
        model_library::take_part(step, here, model, plan);
        model_library::take_settings(step, *owner, model);
        step.references["own"] = "yes";
    } else {
        model_library::take_part(step, *owner, model, plan);
        model_library::take_settings(step, *owner, model);
    }
    if (feature.params.contains("mount"))
        step.references["mount"] = "yes";
    step.references["of"] = owner->id;
    if (const auto *body = model_steps::text_of(feature.params, "body"))
        step.references["body"] = *body;
    else
        step.references["body"] = reference(step, "jointBody");
    take_gaps(step, model, part);
}

void place_footprint(Plan &plan, Step step, std::string_view part) {
    if (reference(step, "own") == "yes") // its place is its own, not that of the part's body
        return onto_body(plan, std::move(step), part);
    const auto of = reference(step, "of"), into = reference(step, "body");
    std::vector<std::string> from, after;
    bool copied = false;
    for (const auto &body : plan.bodies)
        if (const auto *origin = origin_of(plan, body); origin && origin->id == of)
            if (auto last = last_step(body); !last.empty()) {
                copied = copied || &body != origin ||
                         std::any_of(body.steps.begin(), body.steps.end(), [](const Step &one) { return one.type == "pattern" && !one.suppressed; });
                from.push_back(body.id);
                after.push_back(std::move(last));
            }
    if (!copied || step.problem)
        return onto_body(plan, std::move(step), part);
    auto others = copies_step(step, step);
    for (auto *one : {&step, &others}) {
        one->references["from"] = list_of(from);
        one->references["all"] = "yes";
        one->after.insert(one->after.end(), after.begin(), after.end());
    }
    for (auto &body : plan.bodies) // that another footprint of the part cut as one that its copies touch
        if (body.id == into)
            for (auto &one : body.steps)
                if (one.type == COPIES && reference(one, "of") == of)
                    one.references["dropped"] = "yes";
    onto_others(plan, others, from, {into}, {}, part);
    onto_body(plan, std::move(step), part);
}

void add_copies(Plan &plan, const Step &made, const std::string &of, std::string_view part) {
    const auto *body = body_in(plan, of);
    const auto *origin = body && !made.problem ? origin_of(plan, *body) : nullptr;
    if (!origin)
        return;
    const auto cutter = cutter_of(plan, *origin);
    if (!cutter)
        return;
    auto step = copies_step(cutter->like, made);
    step.references["from"] = of;
    step.after.push_back(made.id + "@" + of);
    if (!step.suppressed && made.type == "pattern" && model_patterns::places_all(made))
        leave_out(plan, of);
    onto_others(plan, step, {of}, {}, cutter->chosen, part);
}

} // namespace eval::model_footprints
