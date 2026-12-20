/**
 * @file
 * The steps of lips (R-FEAT-022 C3 to C5): a ring on the inner side of the wall of one half, as high as the wall is
 * thick, and the groove for it in the other half, wider and deeper by the clearance.
 *
 * The faces of the lip are `lip-1/lip-base`, `lip-1/lip-top`, `lip-1/(outer)/side0` and up along the outer side and
 * `lip-1/(inner)/side0` and up along the inner one; those of the groove `lip-1/groove-floor`, `lip-1/(groove)/side0` and up.
 */
#include "core/eval/model_splits.h"

#include "core/attach/attachment.h"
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
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** A length as people write it, with one decimal at least: `0.3`, `1.0`, `0.25`. */
std::string mm(double length) {
    auto text = core::show_length(length, {}).text;
    if (text.find('.') == std::string::npos)
        text += ".0";
    return text;
}

/** The plane moved along its normal. */
kernel::Plane moved_by(const kernel::Plane &plane, double by) {
    auto moved = plane;
    moved.origin = {plane.origin.x + by * plane.normal.x, plane.origin.y + by * plane.normal.y, plane.origin.z + by * plane.normal.z};
    return moved;
}

/** The name of a face of a lip or groove by what it was made from. */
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

/** A ring along the inside of the wall, extruded from `from` by `length` towards the side `way`. */
kernel::Result<Solid> ring(const std::vector<kernel::Loop> &loops, const kernel::Plane &plane, double width, double from, double length,
                           double way, const std::string &id, bool groove) {
    std::optional<Solid> all;
    for (const auto &loop : loops) {
        if (loop.outer)
            continue;
        const auto outer = kernel::grown(loop.outline, plane, width);
        if (!outer)
            return outer.failure();
        const kernel::Profile profile{*outer, {loop.outline}, moved_by(plane, from)};
        const Vec3 direction{way * plane.normal.x, way * plane.normal.y, way * plane.normal.z};
        const auto made = kernel::extrude_traced(profile, direction, length);
        if (!made)
            return made.failure();
        naming::FaceNames names(made->faces.size());
        for (std::size_t i = 0; i < made->faces.size(); ++i)
            for (const auto &one : made->faces[i])
                if (auto name = ring_face(one, id, groove); !name.empty())
                    names[i].push_back(std::move(name));
        Solid piece{made->shape, std::move(names)};
        if (!all) {
            all.emplace(std::move(piece));
            continue;
        }
        double tolerance = 0;
        const auto joined = kernel::combine_traced(kernel::Boolean::join, all->shape, piece.shape, &tolerance);
        if (!joined)
            return joined.failure();
        all.emplace(Solid{joined->shape, naming::follow(joined->faces, {&all->faces, &piece.faces}), tolerance});
    }
    if (!all)
        return Failure{Error::bad_input, "A lip needs a hollow body: shell it before the split."};
    return *all;
}

} // namespace

kernel::Result<Solid> lip(const Inputs &in) {
    const auto &step = in.step;
    if (!in.body)
        return Failure{Error::bad_input, "There is no half of a split before it."};
    const double wall = value(step, "wall"), clearance = value(step, "clearance", 0.2), nozzle = value(step, "nozzle", 0.4);
    const double thick = (wall - clearance) / 2;
    if (!(wall > 0) || !(clearance >= 0))
        return Failure{Error::bad_input, "A lip needs a wall thicker than 0 and a clearance of 0 or more."};
    if (thick < nozzle - 1e-9) // R-FEAT-022 C5
        return Failure{Error::bad_input,
                       "The lip would be " + mm(thick) + " mm thick, thinner than the nozzle (" + mm(nozzle) +
                           " mm): the smallest wall for a lip is " + mm(2 * nozzle + clearance) + " mm.",
                       2 * nozzle + clearance};
    const bool groove = reference(step, "side") == "groove";
    const double way = reference(step, "on") != "front" ? 1 : -1; // the lip stands from its half towards the other one
    const auto plane = core::attach::origin_plane(reference(step, "plane"), value(step, "offset"));
    const auto loops = kernel::section(in.body->shape, moved_by(plane, groove ? way * 0.01 : -way * 0.01));
    if (!loops)
        return loops.failure();
    if (loops->empty())
        return Failure{Error::bad_input, "This half does not reach the plane of the split."};
    const auto tool = groove ? ring(*loops, plane, thick + clearance, -way, wall + clearance + 1, way, step.id, true)
                             : ring(*loops, plane, thick, -way * 0.5, wall + 0.5, way, step.id, false);
    if (!tool)
        return tool.failure();
    double tolerance = 0;
    const auto made = kernel::combine_traced(groove ? kernel::Boolean::cut : kernel::Boolean::join, in.body->shape, tool->shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&in.body->faces, &tool->faces}), std::max(tolerance, in.body->tolerance)};
}

void read_lip(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view) {
    const auto &params = feature.params;
    const auto *split = text_of(params, "split");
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
    if (!step.values.contains("clearance")) { // R-FEAT-022 C4: the printer's slip fit
        step.values["clearance"] = 0.2;
        if (model.printer)
            if (const auto slip = model.printer->values.find("slip"); slip != model.printer->values.end())
                step.values["clearance"] = slip->second;
    }
    step.values["nozzle"] = 0.4;
    if (model.printer)
        if (const auto nozzle = model.printer->values.find("nozzle"); nozzle != model.printer->values.end())
            step.values["nozzle"] = nozzle->second;
}

void place_lip(Plan &plan, Step step, std::string_view part) {
    if (!step.references.contains("other"))
        return onto_body(plan, std::move(step), part);
    Step groove = step;
    groove.references["body"] = reference(step, "other");
    groove.references["side"] = "groove";
    onto_body(plan, std::move(step), part);
    onto_body(plan, std::move(groove), part);
}

} // namespace eval::model_splits
