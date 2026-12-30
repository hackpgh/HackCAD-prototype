/**
 * @file
 * The steps of mirrors (R-FEAT-019), of the idler end of a mirrored motor mount (R-FEAT-020) and of combined bodies
 * (R-FEAT-035).
 *
 * A mirror of a body is a body of its own that uses the original; one of steps goes onto their body. The plane is one of the
 * project's (`top`, `front`, `right`) at an offset, a flat face of a body, or the middle of a body along an axis, worked out
 * from its box each time (C2). A mirror that is no longer linked keeps the copy it had as text (C5), and of a library part also
 * what model_kept_parts.h says (R-LIB-015 C5).
 */
#include "core/eval/model_patterns.h"

#include "core/attach/attachment.h"
#include "core/eval/model_footprints.h"
#include "core/eval/model_kept_parts.h"
#include "core/eval/model_steps.h"
#include "core/features/hole.h"
#include "core/features/hole_sizes.h"
#include "core/json.h"
#include "core/kernel/face.h"
#include "core/kernel/history.h"
#include "core/naming/names.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_patterns {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::Vec3;
using model_steps::dot;
using model_steps::minus;
using model_steps::plus;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::times;
using model_steps::value;


/** The normal of a plane of the project, or of an axis, by its name. */
std::optional<Vec3> normal_named(const std::string &name) {
    if (name == "top" || name == "z")
        return Vec3{0, 0, 1};
    if (name == "front" || name == "y")
        return Vec3{0, 1, 0};
    if (name == "right" || name == "x")
        return Vec3{1, 0, 0};
    return std::nullopt;
}

/** The plane of the mirror, as a motion. */
kernel::Result<kernel::Motion> mirror_motion(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (const auto named = normal_named(reference(step, "plane")))
        return kernel::mirrored(times(*named, value(step, "offset")), *named);
    if (const auto face = reference(step, "face"); !face.empty()) {
        const auto *solid = model_steps::solid_of(inputs, reference(step, "faceBody"));
        if (!solid)
            return Failure{Error::lost_reference, "The body of the face that it mirrors about is not there."};
        const auto numbers = model_steps::face_of(*solid, face, naming::Takes::plane);
        if (!numbers)
            return numbers.failure();
        const auto flat = kernel::flat_face(solid->shape, *numbers);
        if (!flat)
            return Failure{Error::bad_input, "A mirror needs a flat face."};
        return kernel::mirrored(flat->plane.origin, flat->plane.normal);
    }
    if (const auto axis = normal_named(reference(step, "midAxis"))) {
        const auto *solid = model_steps::solid_of(inputs, reference(step, "midBody"));
        if (!solid)
            return Failure{Error::lost_reference, "The body whose middle it mirrors about is not there."};
        const auto box = kernel::volume_and_box(solid->shape);
        if (!box)
            return box.failure();
        return kernel::mirrored(times(plus(box->low, box->high), 0.5), *axis);
    }
    return Failure{Error::bad_input, "It has no plane to mirror about."};
}

/** The copy that a mirror kept when it was unlinked (C5). */
kernel::Result<Solid> kept_copy(const Step &step) {
    const auto shape = kernel::shape_from_text(reference(step, "frozen"));
    if (!shape)
        return shape.failure();
    naming::FaceNames faces;
    const auto read = json::parse(reference(step, "frozenFaces"));
    if (const auto *list = read ? read->as<json::Array>() : nullptr)
        for (const auto &entry : *list) {
            faces.emplace_back();
            if (const auto *names = entry.as<json::Array>())
                for (const auto &name : *names)
                    if (const auto *text = name.as<std::string>())
                        faces.back().push_back(*text);
        }
    if (faces.size() != kernel::face_count(*shape)) // later steps look for the names of all faces
        return Failure{Error::bad_input, "The names of the faces of the kept shape cannot be read."};
    Solid copy{*shape, std::move(faces), 0, {}, 0};
    copy.copies = model_kept_parts::copies(step);
    return copy;
}

/** A cylinder that fills a hole, named after the step and the hole. */
kernel::Result<Solid> filler(const kernel::Bore &bore, const std::string &prefix) {
    const Vec3 across = std::abs(bore.direction.z) < 0.9 ? Vec3{0, 0, 1} : Vec3{1, 0, 0};
    const Vec3 x_axis{bore.direction.y * across.z - bore.direction.z * across.y, bore.direction.z * across.x - bore.direction.x * across.z,
                      bore.direction.x * across.y - bore.direction.y * across.x};
    const kernel::Profile profile{.outer = {kernel::Circle{{0, 0}, bore.diameter / 2}},
                                  .holes = {},
                                  .plane = {.origin = bore.start, .x_axis = x_axis, .normal = bore.direction}};
    const auto made = kernel::extrude_traced(profile, bore.direction, bore.length);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {}, [&](const kernel::From &) { return prefix + "/fill"; }), 0, {}, 0};
}

} // namespace

kernel::Result<Solid> mirror(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!reference(step, "frozen").empty())
        return kept_copy(step);
    const auto motion = mirror_motion(inputs);
    if (!motion)
        return motion.failure();
    if (step.repeats.empty()) {
        const auto *original = model_steps::solid_of(inputs, reference(step, "original"));
        if (!original)
            return Failure{Error::lost_reference, "The body that it mirrors is not there."};
        const auto copy = copy_of(*original, *motion, step.id, "1");
        if (!copy || !original->copies)
            return copy;
        auto of_part = *copy; // a library part (R-LIB-015)
        auto copies = *original->copies;
        for (auto &one : copies)
            one = Copy{kernel::then(one.at, *motion), step.id, one.label};
        of_part.copies = std::make_shared<const std::vector<Copy>>(std::move(copies));
        return of_part;
    }
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    const auto pieces = pieces_of(inputs);
    if (!pieces)
        return pieces.failure();
    bool missed = false;
    const auto made = with_copy(*inputs.body, *pieces, *motion, step.id, "1", &missed);
    if (!made || !missed)
        return made;
    Solid copy = *made;
    copy.check = missing_text(1);
    return copy;
}

namespace {

/**
 * A mirrored library part is a reference, bought or cut as the part is; and what it is mirrored about is read as it was before
 * the mirror, since the copy's footprint is cut into it afterwards (R-LIB-015 C2).
 */
void take_library_part(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan) {
    const auto *original = body_in(plan, reference(step, "original"));
    if (!original || !model_footprints::origin_of(plan, *original))
        return;
    for (const char *name : {"as", "bought", "process"})
        if (const auto text = reference(original->steps.front(), name); !text.empty())
            step.references[name] = text;
    for (const char *name : {"faceBody", "midBody"})
        if (const auto about = reference(step, name); !about.empty() && about != original->id)
            if (auto after = model_steps::last_before(plan, model, about, feature); !after.empty())
                step.after.push_back(std::move(after));
}

} // namespace

void read_mirror(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    if (const auto *frozen = text_of(params, "frozen"); frozen && !frozen->empty()) {
        step.references["frozen"] = *frozen;
        if (const auto faces = params.find("frozenFaces"); faces != params.end())
            step.references["frozenFaces"] = json::write(faces->second);
        return model_kept_parts::read(step, feature, model, part);
    }
    const auto *items = text_of(params, "items");
    if (items && *items == "steps") {
        take_items(step, feature, plan, part);
    } else {
        const auto *named = text_of(params, "body");
        const auto original = named ? *named : model_steps::last_body(plan, part);
        if (!body_in(plan, original))
            return refuse(step, Error::lost_reference, "The body " + original + " that it mirrors is not before it.");
        step.references["original"] = original;
        step.uses.push_back(original);
    }
    if (const auto plane = params.find("plane"); plane != params.end()) {
        const auto *name = plane->second.member("plane");
        const auto *offset = plane->second.member("offset");
        step.references["plane"] = name && name->as<std::string>() ? *name->as<std::string>() : "right";
        step.values["offset"] = offset && offset->as<double>() ? *offset->as<double>() : 0;
    } else if (const auto face = params.find("face"); face != params.end()) {
        const auto name = core::attach::part_name_from(&face->second);
        if (!name)
            return refuse(step, Error::bad_input, "The face to mirror about is not named.");
        step.references["face"] = name->path;
        step.references["faceBody"] = name->feature;
        model_steps::use(step, plan, name->feature);
    } else if (const auto middle = params.find("midPlane"); middle != params.end()) {
        const auto *body = middle->second.member("body");
        const auto *axis = middle->second.member("axis");
        if (!body || !body->as<std::string>() || !axis || !axis->as<std::string>() || !normal_named(*axis->as<std::string>()))
            return refuse(step, Error::bad_input, "The middle plane is `{\"body\", \"axis\"}`, the axis x, y or z.");
        step.references["midBody"] = *body->as<std::string>();
        step.references["midAxis"] = *axis->as<std::string>();
        if (step.references["midBody"] != reference(step, "original"))
            model_steps::use(step, plan, step.references["midBody"]);
    } else {
        refuse(step, Error::bad_input, "It has no plane to mirror about.");
    }
    take_library_part(step, feature, model, plan);
}

void place_mirror(Plan &plan, Step step, std::string_view part) {
    if (!step.repeats.empty())
        return onto_body(plan, std::move(step), part);
    const auto made = step;
    own_body(plan, std::move(step), part);
    model_footprints::add_copies(plan, made, made.id, part);
}

kernel::Result<Solid> combine(const Inputs &inputs) {
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    const auto operation = reference(inputs.step, "operation");
    Solid result = *inputs.body;
    for (std::size_t i = 0; i < inputs.others.size(); ++i) {
        const auto *other = inputs.others[i];
        if (!other)
            return Failure{Error::lost_reference, "A body that it combines is not there."};
        const auto name = i < inputs.step.uses.size() ? inputs.step.uses[i] : std::string();
        if (operation == "join") {
            const auto apart = kernel::gap(result.shape, other->shape);
            if (!apart)
                return apart.failure();
            if (*apart > 0)
                return Failure{Error::bodies_do_not_touch, "The body " + name + " does not touch it, so they cannot be joined."};
        }
        const auto how = operation == "cut" ? kernel::Boolean::cut : operation == "intersect" ? kernel::Boolean::intersect : kernel::Boolean::join;
        double tolerance = 0;
        const auto made = kernel::combine_traced(how, result.shape, other->shape, &tolerance);
        if (!made && made.failure().error == Error::empty_result)
            return Failure{Error::nothing_left, operation == "cut" ? "Cutting " + name + " leaves nothing." : "The bodies have nothing in common."};
        if (!made)
            return made.failure();
        if (how == kernel::Boolean::join && kernel::solid_count(made->shape) > 1)
            return Failure{Error::touches_on_edge_only,
                           "The body " + name + " touches it only along an edge or at a point, which cannot be printed as one."};
        result = Solid{made->shape, naming::follow(made->faces, {&result.faces, &other->faces}),
                       std::max({tolerance, result.tolerance, other->tolerance}), {}, 0};
    }
    return result;
}

void read_combine(Step &step, const core::Feature &feature, const core::Model &, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto body = model_steps::take_body(step, params, plan, part);
    const auto *operation = text_of(params, "operation");
    step.references["operation"] = operation ? *operation : "join";
    if (step.references["operation"] != "join" && step.references["operation"] != "cut" && step.references["operation"] != "intersect")
        return refuse(step, Error::bad_input, "Bodies are joined, cut or intersected, not " + *operation + ".");
    if (const auto keep = params.find("keep"); keep != params.end())
        if (const auto *on = keep->second.as<bool>(); on && *on)
            step.references["keep"] = "yes";
    const auto others = params.find("others");
    const auto *list = others == params.end() ? nullptr : others->second.as<json::Array>();
    if (!list || list->empty())
        return refuse(step, Error::bad_input, "It names no other body.");
    for (const auto &entry : *list) {
        const auto *id = entry.as<std::string>();
        if (!id || *id == body)
            return refuse(step, Error::bad_input, "A body is combined with others, not with itself.");
        if (!body_in(plan, *id))
            return refuse(step, Error::lost_reference, "The body " + *id + " is not in this part before it.");
        step.uses.push_back(*id);
    }
}

void place_combine(Plan &plan, Step step, std::string_view part) {
    const auto into = reference(step, "body");
    const bool keep = reference(step, "keep") == "yes";
    const auto others = step.uses;
    onto_body(plan, std::move(step), part);
    // A body that comes after the one it is combined into is computed before it, unless it uses it.
    put_before(plan, into, others);
    if (keep || !body_in(plan, into))
        return;
    for (const auto &id : others)
        for (auto &body : plan.bodies)
            if (body.id == id)
                body.merged_into = into;
}

kernel::Result<bool> motor_footprint(const kernel::Shape &shape, Footprint *found) {
    const auto holes = kernel::bores(shape);
    if (!holes)
        return holes.failure();
    for (const auto &bore : *holes) {
        if (std::abs(bore.diameter - 22) > 1)
            continue;
        std::vector<kernel::Bore> screws;
        for (const auto &hole : *holes) {
            if (hole.diameter < 3 - 1e-6 || hole.diameter > 3.6 + 1e-6 || std::abs(std::abs(dot(hole.direction, bore.direction)) - 1) > 1e-6)
                continue;
            const auto apart = minus(hole.start, bore.start);
            const auto off = minus(apart, times(bore.direction, dot(apart, bore.direction)));
            if (std::abs(std::sqrt(dot(off, off)) - 31 / std::sqrt(2.0)) <= 0.5)
                screws.push_back(hole);
        }
        if (screws.size() != 4)
            continue;
        if (found)
            *found = {bore, std::move(screws)};
        return true;
    }
    return false;
}

kernel::Result<Solid> idler_end(const Inputs &inputs) {
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    Footprint footprint;
    const auto has = motor_footprint(inputs.body->shape, &footprint);
    if (!has)
        return has.failure();
    if (!*has)
        return Failure{Error::lost_reference, "The copy has no motor footprint any more: a bore of 22 mm with four M3 holes on a 31 mm square."};
    const auto &id = inputs.step.id;
    Solid body = *inputs.body;
    std::vector<kernel::Bore> filled{footprint.bore};
    filled.insert(filled.end(), footprint.screws.begin(), footprint.screws.end());
    for (std::size_t i = 0; i < filled.size(); ++i) {
        const auto fill = filler(filled[i], id + "/hole-" + std::to_string(i + 1));
        if (!fill)
            return fill.failure();
        double tolerance = 0;
        const auto made = kernel::combine_traced(kernel::Boolean::join, body.shape, fill->shape, &tolerance);
        if (!made)
            return made.failure();
        body = Solid{made->shape, naming::follow(made->faces, {&body.faces, &fill->faces}), std::max(tolerance, body.tolerance), {}, 0};
    }
    // The slot, from the end of the bore through the plate, along the belt as it is seen on the plate (C1, C2).
    const auto &bore = footprint.bore;
    const auto end = plus(bore.start, times(bore.direction, bore.length));
    const auto frame = features::hole_frame({.origin = end, .x_axis = {1, 0, 0}, .normal = bore.direction});
    const auto at = features::in_frame(frame, end);
    const Vec3 belt{value(inputs.step, "beltX", 1), value(inputs.step, "beltY"), value(inputs.step, "beltZ")};
    const auto toward = features::in_frame(frame, plus(end, belt));
    if (std::hypot(toward.x - at.x, toward.y - at.y) < 1e-6)
        return Failure{Error::bad_input, "The belt runs through the plate, so the slot has no direction."};
    const features::HoleForm form{.kind = features::HoleKind::slot,
                                  .diameter = value(inputs.step, "clearance", 5.5),
                                  .head = 0,
                                  .head_depth = 0,
                                  .sink_angle = 90,
                                  .depth = 0,
                                  .through = true,
                                  .length = value(inputs.step, "length", 10) / 2,
                                  .angle = std::atan2(toward.y - at.y, toward.x - at.x) * 180 / std::numbers::pi};
    const auto tool = features::hole_tool(form, frame, at, bore.length + 2, id + "/slot");
    if (!tool)
        return tool.failure();
    return model_steps::cut_by(body, *tool);
}

void read_idler_end(Step &step, const core::Feature &feature, const core::Model &, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto *mirror = text_of(params, "mirror");
    if (!mirror)
        return refuse(step, Error::bad_input, "It names no mirror to change.");
    for (const auto &body : plan.bodies)
        if (body.part == part)
            for (const auto &done : body.steps)
                if (done.id == *mirror)
                    step.references["body"] = body.id;
    if (!step.references.contains("body"))
        return refuse(step, Error::lost_reference, "The mirror " + *mirror + " is not before it.");
    const auto belt = params.find("belt");
    const auto numbers = model_steps::numbers_of(belt == params.end() ? nullptr : &belt->second, 3);
    if (!numbers.empty()) {
        step.values["beltX"] = numbers[0];
        step.values["beltY"] = numbers[1];
        step.values["beltZ"] = numbers[2];
    }
    const auto *bolt = text_of(params, "bolt");
    const auto *size = features::matching_size(bolt ? *bolt : "M5", false);
    if (!size)
        return refuse(step, Error::bad_input, "The library has no bolt " + *bolt + ".");
    step.references["bolt"] = size->id;
    step.values["clearance"] = size->clearance;
    if (!step.values.contains("length"))
        step.values["length"] = 10;
}

} // namespace eval::model_patterns
