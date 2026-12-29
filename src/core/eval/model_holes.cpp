/**
 * @file
 * The step of holes (R-FEAT-016, R-FEAT-017).
 *
 * The holes are cut one after the other into the body of the face, each named after its position: `hole-1/point-2/bore`.
 * A modelled thread is cut last into each tapped hole; its faces are the hole's `flank`.
 */
#include "core/eval/model_holes.h"

#include "core/attach/attachment.h"
#include "core/eval/model_fits.h"
#include "core/eval/model_steps.h"
#include "core/features/hole.h"
#include "core/features/hole_sizes.h"
#include "core/json.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/face.h"
#include "core/kernel/history.h"
#include "core/kernel/thread.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"
#include "core/units.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_holes {
namespace {

/** What a modelled thread finer than the printer can make says (R-FEAT-017 C5, SCR-MODEL-08 S4). */
constexpr std::string_view TOO_FINE = "This thread may not print: use a heat-set insert.";
/** What the drill for a thread says that comes out or almost does; the panel offers a through hole for both (R-MACH-004 C6, SCR-MACH-03 S1). */
constexpr std::string_view DRILL_COMES_OUT = "The drill comes out the other side.", DRILL_NEARLY_OUT = "The drill leaves less than 1 mm below it.";
/** This much material stays below a drill for a thread and below a head, in mm (R-MACH-004 C6, R-MACH-005 C6). */
constexpr double LEFT_BELOW = 1;

using kernel::Error;
using kernel::Failure;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** A number of a JSON object, or `otherwise`. */
double number_in(const json::Value &object, std::string_view name, double otherwise = 0) {
    const auto *member = object.member(name);
    const auto *number = member ? member->as<double>() : nullptr;
    return number ? *number : otherwise;
}

/** A number setting of a feature, or `otherwise`. */
double number_of(const json::Object &params, std::string_view name, double otherwise) {
    const auto found = params.find(name);
    const auto *number = found == params.end() ? nullptr : found->second.as<double>();
    return number ? *number : otherwise;
}

/** The sizes of the hole as the step has them. */
features::HoleForm form_of(const Step &step) {
    return {.kind = features::hole_kind(reference(step, "kind")).value_or(features::HoleKind::simple),
            .diameter = value(step, "diameter"),
            .head = value(step, "head"),
            .head_depth = value(step, "headDepth"),
            .sink_angle = value(step, "sinkAngle", 90),
            .depth = value(step, "drilled", value(step, "depth")),
            .through = reference(step, "through") == "yes",
            .length = value(step, "length"),
            .angle = value(step, "angle")};
}

/** Where each position lies in the frame: by its x and y, or centred on a round edge that the step picks. */
kernel::Result<std::vector<kernel::Point2>> places_of(const Inputs &inputs, const kernel::Plane &frame) {
    const auto read = json::parse(reference(inputs.step, "positions"));
    const auto *list = read ? read->as<json::Array>() : nullptr;
    if (!list || list->empty())
        return Failure{Error::bad_input, "It has no position."};
    std::vector<kernel::Point2> places;
    for (const auto &entry : *list) {
        const auto *edge = entry.member("edge");
        const auto *pick = edge ? edge->as<double>() : nullptr;
        if (!pick) {
            places.push_back({number_in(entry, "x"), number_in(entry, "y")});
            continue;
        }
        const auto n = static_cast<std::size_t>(*pick);
        if (n >= inputs.picks.size() || inputs.picks[n].numbers.empty())
            return Failure{Error::bad_input, "The edge that a hole is centred on is not there."};
        const auto at = features::on_round_edge(inputs.body->shape, inputs.picks[n].numbers.front(), frame,
                                                number_in(entry, "radius"), number_in(entry, "angle"));
        if (!at)
            return at.failure();
        places.push_back(*at);
    }
    return places;
}

/** The modelled thread of a tapped hole, cut into the hole as far as it goes (R-FEAT-017 C3). */
kernel::Result<Solid> threaded(const Solid &body, const Inputs &inputs, const kernel::Plane &frame, const kernel::Point2 &at,
                               double length, const std::string &prefix) {
    const auto *size = features::hole_size(reference(inputs.step, "size"));
    if (!size || size->insert)
        return Failure{Error::bad_input, "Only a screw from the library can have a modelled thread."};
    const auto cutter = kernel::thread_cutter({.origin = features::on_frame(frame, at.x, at.y),
                                               .axis = {-frame.normal.x, -frame.normal.y, -frame.normal.z},
                                               .major = size->nominal,
                                               .pitch = size->pitch,
                                               .length = length,
                                               .inside = true,
                                               .clear = value(inputs.step, "clear"),
                                               .left = reference(inputs.step, "hand") == "left"});
    if (!cutter)
        return cutter.failure();
    double tolerance = 0;
    const auto made = kernel::combine_traced(kernel::Boolean::cut, body.shape, *cutter, &tolerance);
    if (!made)
        return made.failure();
    const naming::FaceNames flanks(kernel::face_count(*cutter), {prefix + "/flank"});
    return Solid{made->shape, naming::follow(made->faces, {&body.faces, &flanks}), std::max(tolerance, body.tolerance)};
}

/** The positions with the number of a pick in place of each edge, which is added to the picks; nothing, and a problem, when one is wrong. */
std::optional<json::Value> positions_json(Step &step, const json::Value &given) {
    const auto *list = given.as<json::Array>();
    if (!list || list->empty()) {
        refuse(step, Error::bad_input, "It has no position.");
        return std::nullopt;
    }
    json::Array positions;
    for (const auto &entry : *list) {
        const auto *object = entry.as<json::Object>();
        if (!object) {
            refuse(step, Error::bad_input, "A position is not {\"x\", \"y\"} or {\"edge\", \"radius\", \"angle\"}.");
            return std::nullopt;
        }
        auto position = *object;
        if (const auto *edge = entry.member("edge")) {
            const auto name = core::attach::part_name_from(edge);
            if (!name || name->feature != reference(step, "body")) {
                refuse(step, Error::bad_input, "A hole is centred on an edge that is not of the face's body.");
                return std::nullopt;
            }
            position["edge"] = json::Value{static_cast<double>(step.picks.size())};
            step.picks.push_back({kernel::Part::edge, name->path,
                                  name->seen ? std::optional<naming::Fingerprint>(*name->seen) : std::nullopt, naming::Takes::one});
        }
        positions.push_back(json::Value{std::move(position)});
    }
    return json::Value{std::move(positions)};
}

} // namespace

kernel::Result<Solid> hole(const Inputs &inputs) {
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    if (inputs.picks.empty())
        return Failure{Error::bad_input, "It names no face to start on."};
    const auto flat = kernel::flat_face(inputs.body->shape, inputs.picks.front().numbers);
    if (!flat)
        return Failure{Error::bad_input, "Holes start on a flat face."};
    const auto frame = features::hole_frame(flat->plane);
    const auto places = places_of(inputs, frame);
    if (!places)
        return places.failure();
    const auto reach = kernel::diagonal(inputs.body->shape);
    if (!reach)
        return reach.failure();
    auto form = form_of(inputs.step);
    if (!reference(inputs.step, "fit").empty()) { // R-FEAT-023: the size of the part that goes in, with the gap of its fit
        const auto diameter = model_fits::fitted_diameter(inputs);
        if (!diameter)
            return diameter.failure();
        form.diameter = *diameter;
    }
    const bool thread = reference(inputs.step, "thread") == "modelled"; // read_hole() takes it for a tapped hole only
    const double bottom = form.depth + (features::is_drilled(form.kind) ? features::tip_length(form.diameter) : 0);
    const bool tapped = form.kind == features::HoleKind::tapped;
    const double thread_depth = value(inputs.step, "depth");
    const double recess = features::head_recess(form);
    Solid body = *inputs.body;
    std::string check;
    for (std::size_t i = 0; i < places->size(); ++i) {
        const auto &at = (*places)[i];
        const auto room = features::room_at(body.shape, frame, at);
        if (!room)
            return room.failure();
        if (!*room)
            return Failure{Error::touches_nothing, "This hole misses the part."};
        if (recess > **room - LEFT_BELOW + 1e-6) // R-MACH-005 C6
            return Failure{Error::bad_input, "The recess for the head goes " + core::show_mm(recess) + " mm deep and the part is " + core::show_mm(**room) + " mm" +
                                                 " thick here: at least 1 mm must stay below the head."};
        if (!form.through && bottom >= **room - 1e-6)
            check = tapped ? DRILL_COMES_OUT : "Breaks through the other side.";
        else if (!form.through && tapped && bottom > **room - LEFT_BELOW + 1e-6 && check.empty())
            check = DRILL_NEARLY_OUT;
        const auto prefix = inputs.step.id + "/point-" + std::to_string(i + 1);
        const auto tool = features::hole_tool(form, frame, at, *reach + 2, prefix);
        if (!tool)
            return tool.failure();
        auto made = model_steps::cut_by(body, *tool);
        if (!made)
            return made.failure();
        body = std::move(*made);
        if (thread) {
            auto cut = threaded(body, inputs, frame, at, form.through ? **room : std::min(thread_depth, **room), prefix);
            if (!cut)
                return cut.failure();
            body = std::move(*cut);
        }
    }
    // R-FEAT-017 C5: a thread finer than twice the nozzle may not print.
    if (const auto *size = features::hole_size(reference(inputs.step, "size"));
        thread && size && size->pitch < 2 * value(inputs.step, "nozzle"))
        check = check.empty() ? std::string(TOO_FINE) : check + " " + std::string(TOO_FINE);
    body.check = check;
    return body;
}

void read_hole(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto *kind_name = text_of(params, "kind");
    const auto kind = features::hole_kind(kind_name ? *kind_name : "simple");
    if (!kind)
        return refuse(step, Error::bad_input, "There is no type of hole " + *kind_name + ".");
    step.references["kind"] = std::string(features::name(*kind));
    const auto *size_id = text_of(params, "size");
    const std::string size = size_id ? *size_id : "custom";
    step.references["size"] = size;
    std::optional<std::string> wrong_drill; // a parameter can move the member's own drill after the command took it
    if (size != "custom") {
        const auto *found = features::matching_size(size, *kind == features::HoleKind::insert);
        if (!found)
            return refuse(step, Error::bad_input, "The library has no size " + size + ".");
        step.references["size"] = found->id;
        const auto *closeness = text_of(params, "closeness");
        const auto library = features::form_of(*kind, *found, closeness ? *closeness : "normal");
        const auto standard = [&](const char *name, double size_of_library) {
            if (!params.contains(name)) // else it is the member's own (R-MACH-004 C4, R-MACH-005 C7)
                step.values[name] = size_of_library;
        };
        standard("diameter", library.diameter);
        standard("head", library.head);
        standard("headDepth", library.head_depth);
        if (*kind == features::HoleKind::tapped) {
            wrong_drill = features::refused_drill(*found, step.values["diameter"]);
            step.values["drilled"] = features::drilled_depth(*found, step.values["depth"]);
        }
        step.values["sinkAngle"] = library.sink_angle;
        if (found->insert && !step.values.contains("depth"))
            step.values["depth"] = library.depth;
    } else {
        step.values["sinkAngle"] = number_of(params, "sinkAngle", 90);
    }
    step.values["angle"] = number_of(params, "angle", 0);
    if (const auto through = params.find("through"); through != params.end())
        if (const auto *on = through->second.as<bool>(); on && *on)
            step.references["through"] = "yes";
    if (const auto *hand = text_of(params, "hand"); hand && *hand == "left")
        step.references["hand"] = "left";
    if (const auto *thread = text_of(params, "thread"); thread && *thread == "modelled" && *kind == features::HoleKind::tapped) {
        step.references["thread"] = "modelled";
        step.values["clear"] = 0;
        if (model.printer) {
            if (const auto clear = model.printer->values.find("clear"); clear != model.printer->values.end())
                step.values["clear"] = clear->second;
            if (const auto nozzle = model.printer->values.find("nozzle"); nozzle != model.printer->values.end())
                step.values["nozzle"] = nozzle->second;
        }
    }
    const auto face_entry = params.find("face");
    const auto face = core::attach::part_name_from(face_entry == params.end() ? nullptr : &face_entry->second);
    if (!face)
        return refuse(step, Error::bad_input, "It names no face to start on.");
    step.references["body"] = face->feature;
    if (wrong_drill) // only now, as the step has to belong to its body to say it there
        refuse(step, Error::bad_input, *wrong_drill);
    step.picks.push_back({kernel::Part::face, face->path,
                          face->seen ? std::optional<naming::Fingerprint>(*face->seen) : std::nullopt, naming::Takes::plane});
    const auto given = params.find("positions");
    if (given == params.end())
        return refuse(step, Error::bad_input, "It has no position.");
    if (const auto positions = positions_json(step, given->second))
        step.references["positions"] = json::write(*positions);
    if (size == "custom")
        model_fits::take_fit(step, feature, model, plan, part); // R-FEAT-023 C4: the fit and the part, never the number
}

} // namespace eval::model_holes
