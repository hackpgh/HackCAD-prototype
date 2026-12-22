/**
 * @file
 * The steps of lips (R-FEAT-022 C3 to C5, R-FEAT-034): a ring on the inner side of the wall of one half, as high as the
 * wall is thick, and the groove for it in the other half, wider and deeper by the clearance. The halves are those of a
 * split, or two bodies that meet on a plane: then each step reads the other body as it was before the lip, finds the plane
 * and the wall along it, and the lip stops where an opening crosses the seam.
 *
 * The faces of the lip are `lip-1/lip-base`, `lip-1/lip-top`, `lip-1/(outer)/side0` and up along the outer side and
 * `lip-1/(inner)/side0` and up along the inner one; those of the groove `lip-1/groove-floor`, `lip-1/(groove)/side0` and up.
 */
#include "core/eval/model_splits.h"

#include "core/attach/attachment.h"
#include "core/eval/model_flex.h"
#include "core/eval/model_steps.h"
#include "core/units.h"
#include "core/kernel/history.h"
#include "core/kernel/splits.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_splits {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using kernel::Vec3;
using model_steps::moved_by;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** The name of a face of a lip or groove, or of what a lip is cut back to, by what it was made from. */
std::string ring_face(const From &one, const std::string &id, bool groove) {
    switch (one.what) {
    case From::What::start: return id + (groove ? "/groove-start" : "/lip-base");
    case From::What::end: return id + (groove ? "/groove-floor" : "/lip-top");
    case From::What::piece:
        return naming::made_from(id, groove ? (one.operand == 0 ? "groove" : "groove-inner") : (one.operand == 0 ? "outer" : "inner"),
                                 "side" + std::to_string(one.number));
    default: return {};
    }
}

/** A profile extruded along the normal of its plane, its faces named by ring_face(). */
kernel::Result<Solid> extruded(const kernel::Profile &profile, double way, double length, const std::string &id, bool groove) {
    const auto &normal = profile.plane.normal;
    const auto made = kernel::extrude_traced(profile, {way * normal.x, way * normal.y, way * normal.z}, length);
    if (!made)
        return made.failure();
    naming::FaceNames names(made->faces.size());
    for (std::size_t i = 0; i < made->faces.size(); ++i)
        for (const auto &one : made->faces[i])
            if (auto name = ring_face(one, id, groove); !name.empty())
                names[i].push_back(std::move(name));
    return Solid{made->shape, std::move(names)};
}

/** `piece` joined into the running `all`; the first becomes it. */
std::optional<Failure> join_into(std::optional<Solid> &all, Solid piece) {
    if (!all) {
        all.emplace(std::move(piece));
        return std::nullopt;
    }
    double tolerance = 0;
    const auto joined = kernel::combine_traced(kernel::Boolean::join, all->shape, piece.shape, &tolerance);
    if (!joined)
        return joined.failure();
    all.emplace(Solid{joined->shape, naming::follow(joined->faces, {&all->faces, &piece.faces}), tolerance});
    return std::nullopt;
}

/**
 * A ring along the inside of the wall, extruded from `from` by `length` towards the side `way`: from each hole of the
 * section out by `width`, and in by `inside`.
 */
kernel::Result<Solid> ring(const std::vector<kernel::Loop> &loops, const kernel::Plane &plane, double width, double from, double length,
                           double way, const std::string &id, bool groove, double inside = 0) {
    std::optional<Solid> all;
    for (const auto &loop : loops) {
        if (loop.outer)
            continue;
        const auto outer = kernel::grown(loop.outline, plane, width);
        if (!outer)
            return outer.failure();
        const auto hole = inside > 0 ? kernel::grown(loop.outline, plane, -inside) : kernel::Result<kernel::Outline>(loop.outline);
        if (!hole)
            return hole.failure();
        auto piece = extruded({*outer, {*hole}, moved_by(plane, from)}, way, length, id, groove);
        if (!piece)
            return piece.failure();
        if (auto failed = join_into(all, std::move(*piece)))
            return *failed;
    }
    if (!all)
        return Failure{Error::bad_input, "A lip needs a hollow body: shell it before the split."};
    return *all;
}

/** Where the lip goes: the plane it stands on, towards its normal, and the sections of its wall there. */
struct Seam {
    kernel::Plane plane;
    double way = 1;                        ///< 1 when the lip stands along the normal of `plane`, -1 against it.
    std::vector<kernel::Loop> lip, groove; ///< Of the wall of the body with the lip, and with the groove, each closed round.
    double wall = 0;                       ///< How high the lip stands, and from what it is sized.
    double shift = 0;                      ///< How far the lip moves out from the holes of `lip`, onto a thinner wall.
    std::optional<Solid> keep;             ///< What of the lip to keep where an opening crosses the seam.
};

/** The seam of a lip on one half of a split: on its plane, at the wall that the step names (R-FEAT-022 C3). */
kernel::Result<Seam> split_seam(const Inputs &in) {
    const auto &step = in.step;
    const bool groove = reference(step, "side") == "groove";
    const double way = reference(step, "on") != "front" ? 1 : -1; // the lip stands from its half towards the other one
    const auto plane = core::attach::origin_plane(reference(step, "plane"), value(step, "offset"));
    const auto loops = kernel::section(in.body->shape, moved_by(plane, groove ? way * 0.01 : -way * 0.01));
    if (!loops)
        return loops.failure();
    if (loops->empty())
        return Failure{Error::bad_input, "This half does not reach the plane of the split."};
    return Seam{plane, way, *loops, *loops, value(step, "wall"), 0, std::nullopt};
}

/** The first section of a body from the seam into it (`way` -1 against the normal) that has a closed wall, and how deep. */
kernel::Result<std::pair<std::vector<kernel::Loop>, double>> closed_wall(const Solid &body, const kernel::Plane &plane, double way) {
    for (double depth = 0.01; depth < 1000; depth += 0.5) {
        const auto loops = kernel::section(body.shape, moved_by(plane, way * depth));
        if (!loops)
            return loops.failure();
        if (loops->empty())
            break;
        if (std::any_of(loops->begin(), loops->end(), [](const auto &loop) { return !loop.outer; }))
            return std::pair{*loops, depth};
    }
    return Failure{Error::no_wall_on_seam, "No wall runs all round the plane where the bodies meet."};
}

/** What is kept of a lip where an opening crosses the seam: the section of the body there, as high as the lip. */
kernel::Result<Solid> footprint(const Solid &body, const kernel::Plane &plane, double wall, const std::string &id) {
    const auto loops = kernel::section(body.shape, moved_by(plane, -0.01));
    if (!loops)
        return loops.failure();
    std::optional<Solid> all;
    for (std::size_t i = 0; i < loops->size(); ++i) {
        if (!(*loops)[i].outer)
            continue;
        kernel::Profile profile{(*loops)[i].outline, {}, moved_by(plane, -1)};
        for (std::size_t j = i + 1; j < loops->size() && !(*loops)[j].outer; ++j)
            profile.holes.push_back((*loops)[j].outline);
        auto piece = extruded(profile, 1, wall + 2, id + "/(keep)", false);
        if (!piece)
            return piece.failure();
        if (auto failed = join_into(all, std::move(*piece)))
            return *failed;
    }
    if (!all)
        return Failure{Error::no_wall_on_seam, "No wall runs along the plane where the bodies meet."};
    return *all;
}

/** The seam of a lip on two bodies: where they meet, sized from the thinnest wall along it (R-FEAT-034 C1 to C4). */
kernel::Result<Seam> found_seam(const Inputs &in) {
    const auto &step = in.step;
    const bool groove = reference(step, "side") == "groove";
    const Solid *other = model_steps::solid_of(in, reference(step, "other"), reference(step, "otherAfter"));
    if (!other)
        return Failure{Error::lost_reference, "The other body is not there."};
    const Solid &with_lip = groove ? *other : *in.body, &with_groove = groove ? *in.body : *other;
    const auto plane = kernel::seam_of(with_lip.shape, with_groove.shape);
    if (!plane)
        return plane.failure();
    const auto lip = closed_wall(with_lip, *plane, -1);
    if (!lip)
        return lip.failure();
    const auto under = closed_wall(with_groove, *plane, 1);
    if (!under)
        return under.failure();
    const auto lip_wall = kernel::thinnest(lip->first, *plane), groove_wall = kernel::thinnest(under->first, *plane);
    if (!lip_wall || !groove_wall)
        return Failure{Error::no_wall_on_seam, "No wall runs all round the plane where the bodies meet."};
    Seam seam{*plane, 1, lip->first, under->first, std::min(*lip_wall, *groove_wall), std::max(0.0, *lip_wall - *groove_wall), std::nullopt};
    if (lip->second > 0.02) { // an opening crosses the seam: the lip stops at its sides (C3)
        auto keep = footprint(with_lip, *plane, seam.wall, step.id);
        if (!keep)
            return keep.failure();
        seam.keep = std::move(*keep);
    }
    return seam;
}

/** The holes of the wall moved out by `by`, where the lip goes on a thinner wall. */
kernel::Result<std::vector<kernel::Loop>> shifted(const std::vector<kernel::Loop> &loops, const kernel::Plane &plane, double by) {
    if (by <= 0)
        return loops;
    std::vector<kernel::Loop> moved;
    for (const auto &loop : loops)
        if (!loop.outer) {
            const auto out = kernel::grown(loop.outline, plane, by);
            if (!out)
                return out.failure();
            moved.push_back({*out, {}, false});
        }
    return moved;
}

/** The lip or its groove as a tool, from the seam. */
kernel::Result<Solid> tool_of(const Seam &seam, double thick, double clearance, bool groove, bool found, const std::string &id) {
    const auto loops = shifted(groove && !found ? seam.groove : seam.lip, seam.plane, seam.shift);
    if (!loops)
        return loops.failure();
    if (groove) // with two bodies the groove has the gap on the inner side too: their walls need not line up
        return ring(*loops, seam.plane, thick + clearance, -seam.way, seam.wall + clearance + 1, seam.way, id, true, found ? clearance : 0);
    auto lip = ring(*loops, seam.plane, thick, -seam.way * 0.5, seam.wall + 0.5, seam.way, id, false);
    if (!lip || !seam.keep)
        return lip;
    double tolerance = 0;
    const auto kept = kernel::combine_traced(kernel::Boolean::intersect, lip->shape, seam.keep->shape, &tolerance);
    if (!kept)
        return kept.failure();
    return Solid{kept->shape, naming::follow(kept->faces, {&lip->faces, &seam.keep->faces}), tolerance};
}

} // namespace

kernel::Result<Solid> lip(const Inputs &in) {
    const auto &step = in.step;
    if (!in.body)
        return Failure{Error::bad_input, "There is no half of a split before it."};
    const bool found = step.references.contains("otherAfter");
    const auto seam = found ? found_seam(in) : split_seam(in);
    if (!seam)
        return seam.failure();
    const double wall = seam->wall, clearance = value(step, "clearance", 0.2), nozzle = value(step, "nozzle", 0.4);
    const double thick = (wall - clearance) / 2;
    if (!(wall > 0) || !(clearance >= 0))
        return Failure{Error::bad_input, "A lip needs a wall thicker than 0 and a clearance of 0 or more."};
    if (thick < nozzle - 1e-9) // R-FEAT-022 C5
        return Failure{Error::bad_input,
                       "The lip would be " + core::show_mm(thick) + " mm thick, thinner than the nozzle (" + core::show_mm(nozzle) +
                           " mm): the smallest wall for a lip is " + core::show_mm(2 * nozzle + clearance) + " mm.",
                       2 * nozzle + clearance};
    const bool groove = reference(step, "side") == "groove";
    const auto tool = tool_of(*seam, thick, clearance, groove, found, step.id);
    if (!tool)
        return tool.failure();
    double tolerance = 0;
    const auto made = kernel::combine_traced(groove ? kernel::Boolean::cut : kernel::Boolean::join, in.body->shape, tool->shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&in.body->faces, &tool->faces}), std::max(tolerance, in.body->tolerance)};
}

namespace {

/** Takes the two bodies of a lip that names them (R-FEAT-034): each as it was before the lip. */
void read_bodies(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan) {
    const auto *on = text_of(feature.params, "lip");
    const auto *under = text_of(feature.params, "groove");
    if (!on || !under)
        return refuse(step, Error::bad_input, std::string("It names no `") + (on ? "groove" : "lip") + "` body.");
    if (*on == *under)
        return refuse(step, Error::bad_input, "It needs two different bodies.");
    for (const auto *id : {on, under})
        if (!body_in(plan, *id))
            return refuse(step, Error::lost_reference, "The body " + *id + " is not before it.");
    const auto lip_after = model_steps::last_before(plan, model, *on, feature);
    const auto groove_after = model_steps::last_before(plan, model, *under, feature);
    if (lip_after.empty() || groove_after.empty())
        return refuse(step, Error::lost_reference, "Both bodies must be made before the lip.");
    step.references["body"] = *on;
    step.references["other"] = *under;
    step.references["otherAfter"] = groove_after;
    step.references["lipAfter"] = lip_after;
    step.references["side"] = "lip";
    step.after.push_back(groove_after);
}

} // namespace

void read_lip(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view) {
    const auto &params = feature.params;
    model_flex::from_printer(step, model, "clearance", "slip", 0.2); // R-FEAT-022 C4: the printer's slip fit
    model_flex::from_printer(step, model, "nozzle", "nozzle", 0.4);
    const auto *split = text_of(params, "split");
    if (!split && (text_of(params, "lip") || text_of(params, "groove")))
        return read_bodies(step, feature, model, plan);
    const auto *front = split ? body_in(plan, *split) : nullptr;
    const Step *cut = nullptr;
    if (front)
        for (const auto &one : front->steps)
            if (one.id == *split)
                cut = &one;
    if (!cut)
        return refuse(step, Error::lost_reference, "The split that the lip goes on is not before it.");
    if (cut->references.contains("face"))
        return refuse(step, Error::bad_input, "A lip needs a split on an origin plane.");
    const auto *on = text_of(params, "on");
    const bool on_back = !on || *on != "front";
    const auto back = reference(*cut, "original");
    step.references["split"] = *split;
    step.references["on"] = on_back ? "back" : "front";
    step.references["plane"] = reference(*cut, "plane");
    step.values["offset"] = value(*cut, "offset");
    step.references["body"] = on_back ? back : *split;
    step.references["other"] = on_back ? *split : back;
    step.references["side"] = "lip";
}

void place_lip(Plan &plan, Step step, std::string_view part) {
    if (!step.references.contains("other"))
        return onto_body(plan, std::move(step), part);
    Step groove = step;
    groove.references["body"] = reference(step, "other");
    groove.references["side"] = "groove";
    if (step.references.contains("otherAfter")) { // two bodies: each reads the other as it was before the lip
        groove.references["other"] = reference(step, "body");
        groove.references["otherAfter"] = reference(step, "lipAfter");
        groove.after = {reference(step, "lipAfter")};
    }
    onto_body(plan, std::move(step), part);
    onto_body(plan, std::move(groove), part);
}

} // namespace eval::model_splits
