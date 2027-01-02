#include "core/eval/model_carving.h"

#include "core/attach/attachment.h"
#include "core/eval/face_place.h"
#include "core/eval/key.h"
#include "core/eval/model_steps.h"
#include "core/features/hole.h"
#include "core/json.h"
#include "core/kernel/carved.h"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_carving {
namespace {

using core::carving::Depths;
using core::carving::Poles;
using core::carving::Sizes;
using kernel::Error;
using kernel::Failure;
using kernel::Plane;
using model_steps::plus;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::times;
using model_steps::value;

/** The settings of the step; the height follows the picture when it was not given. */
Sizes sizes_of(const Step &step, const Depths &depths) {
    Sizes sizes{.width = value(step, "width"),
                .depth = value(step, "depth"),
                .base = value(step, "base"),
                .smoothing = value(step, "smoothing"),
                .fade = value(step, "fade"),
                .black_high = reference(step, "high") == "black",
                .raised = reference(step, "raised") == "yes"};
    sizes.height = value(step, "height", core::carving::linked_height(depths, sizes.width));
    if (step.values.contains("stock"))
        sizes.stock = value(step, "stock");
    return sizes;
}

/** The picture of the step; nothing when it is missing or is not the one that the relief was made with. */
std::optional<Depths> picture_of(const Step &step) {
    return step.data && text_of(sha256(*step.data)) == reference(step, "data") ? core::carving::depths_from(*step.data) : std::nullopt;
}

std::string problem_with(const Step &step, const Sizes &sizes) {
    return core::carving::problem_of(sizes, reference(step, "units") == "in" ? core::Units::inch_decimals : core::Units::mm);
}

/** Where it lies. */
struct Lying {
    Plane plane;
    const kernel::Shape *body = nullptr; ///< That of a round face.
    std::uint32_t face = 0;
};

/** The plane moved and turned on itself. On a round face only the point and the turn are right: kernel::carved() wraps it. */
Plane moved(Plane plane, const Step &step) {
    plane.origin = features::on_frame(plane, value(step, "x"), value(step, "y"));
    const double angle = value(step, "angle") * std::numbers::pi / 180;
    const auto y_axis = across(plane.normal, plane.x_axis);
    plane.x_axis = plus(times(plane.x_axis, std::cos(angle)), times(y_axis, std::sin(angle)));
    return plane;
}

kernel::Result<Lying> lying_of(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!step.references.contains("face"))
        return Lying{moved({{0, 0, 0}, {1, 0, 0}, {0, 0, 1}}, step)};
    const auto *body = model_steps::solid_of(inputs, reference(step, "faceBody"), reference(step, "after"));
    if (!body)
        return Failure{Error::lost_reference, "The body that the relief lies on is not there."};
    const auto faces = model_steps::face_of(*body, reference(step, "face"), naming::Takes::plane);
    if (!faces)
        return faces.failure();
    const auto found = kernel::flat_face(body->shape, *faces);
    const auto flat = found ? std::optional(*found) : std::nullopt;
    const auto room = room_of(*body, *faces, flat, reference(step, "at"));
    if (!room)
        return room.failure();
    if (flat)
        return Lying{moved(room->plane, step)};
    // On a round face x and y would leave it: the point that was clicked says where.
    Plane plane = room->plane;
    const auto origin = plane.origin;
    plane = moved(plane, step);
    plane.origin = origin;
    return Lying{plane, &body->shape, faces->front()};
}

const char *name_of(kernel::CarvedPart part) {
    switch (part) {
    case kernel::CarvedPart::top: return "/carving";
    case kernel::CarvedPart::left: return "/side-1";
    case kernel::CarvedPart::right: return "/side-2";
    case kernel::CarvedPart::front: return "/side-3";
    case kernel::CarvedPart::back: return "/side-4";
    case kernel::CarvedPart::base: break;
    }
    return "/base";
}

/** What the panel tells of it (DLG-CAM-05): its size, how near it is to the picture and how high the steps between two shades are. */
std::string about(const Depths &depths, const Sizes &sizes, const Poles &poles) {
    return json::write(json::Value{json::Object{{"carving",
                                                 {json::Object{{"width", {sizes.width}},
                                                               {"height", {sizes.height}},
                                                               {"step", {sizes.depth / static_cast<double>(depths.levels - 1)}},
                                                               {"levels", {static_cast<double>(depths.levels)}},
                                                               {"off", {poles.off}},
                                                               {"shareOff", {poles.share_off}}}}}}});
}

} // namespace

// trace: R-CAM-031.C4, C5, C6, C7, C8, C9
kernel::Result<Solid> carved_relief(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!step.data)
        return Failure{Error::bad_input, "The depth picture is missing in the project file. Choose it again."};
    const auto depths = picture_of(step);
    if (!depths)
        return Failure{Error::bad_input, "The depth picture is damaged in the project file. Choose it again."};
    const auto sizes = sizes_of(step, *depths);
    if (const auto why = problem_with(step, sizes); !why.empty())
        return Failure{Error::bad_input, why};
    const auto lying = lying_of(inputs);
    if (!lying)
        return lying.failure();
    const auto poles = core::carving::poles_of(*depths, sizes);
    const auto made = kernel::carved({.columns = poles.columns, .rows = poles.rows, .heights = poles.heights, .width = sizes.width, .height = sizes.height, .base = poles.base},
                                     lying->plane, lying->body ? std::optional(kernel::CarvedRound{*lying->body, lying->face}) : std::nullopt);
    if (!made)
        return made.failure();
    Solid solid{made->shape, {}};
    for (const auto part : made->faces)
        solid.faces.push_back({step.id + name_of(part)});
    solid.about = about(*depths, sizes, poles);
    return solid;
}

std::string problem_of(const Step &step) {
    const auto depths = picture_of(step);
    return depths ? problem_with(step, sizes_of(step, *depths)) : std::string();
}

void read_carved_relief(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view /*part*/) {
    const auto &params = feature.params;
    for (const char *name : {"data", "high"})
        if (const auto *text = text_of(params, name))
            step.references[name] = *text;
    if (const auto found = params.find("raised"); found != params.end())
        if (const auto *on = found->second.as<bool>(); on && *on)
            step.references["raised"] = "yes";
    for (const char *name : {"x", "y", "angle"})
        if (const auto found = params.find(name); found != params.end())
            if (const auto *number = found->second.as<double>())
                step.values[name] = *number;
    if (model.units != core::Units::mm)
        step.references["units"] = "in";
    if (const auto kept = model.geometry.find(reference(step, "data")); kept != model.geometry.end())
        step.data = kept->second;
    const auto given = params.find("face");
    if (given == params.end())
        return;
    const auto face = core::attach::part_name_from(&given->second);
    if (!face)
        return refuse(step, Error::bad_input, "It names no face to lie on.");
    step.references["faceBody"] = face->feature;
    step.references["face"] = face->path;
    if (const auto at = params.find("at"); at != params.end())
        step.references["at"] = json::write(at->second);
    // The face as it was where the relief is in the history: the relief can then be joined with the body that it lies on.
    if (auto after = model_steps::last_before(plan, model, face->feature, feature); !after.empty()) {
        step.references["after"] = after;
        step.after.push_back(std::move(after));
    } else {
        model_steps::use(step, plan, face->feature);
    }
}

} // namespace eval::model_carving
