/**
 * @file
 * The steps of splits (R-FEAT-021).
 *
 * Both halves name the face along the plane `split-1/cut`. What a split adds is named after the pin, boss or dovetail and
 * its role: `split-1/(pin1)/side`, `/chamfer`, `/tip` and `/column` of a pin; `/hole`, `/hole-end` of its hole;
 * `split-1/(boss1)/tap`, `/clearance`, `/seat`; `split-1/(dovetail1)/tongue0` to `tongue3` and `groove0` to `groove3`.
 */
#include "core/eval/model_splits.h"

#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/eval/split_layout.h"
#include "core/features/hole_sizes.h"
#include "core/json.h"
#include "core/kernel/face.h"
#include "core/kernel/history.h"
#include "core/kernel/splits.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numbers>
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
using split_layout::at;
using split_layout::Spot;

/** The most pins, bosses or dovetails of one split. */
constexpr int MOST = 12;

/** How a face of a tool is called by what it was made from. */
using Role = std::function<std::string(const From &)>;

/** The faces of an extruded tool: its start, its end and the pieces of its outline. */
std::string extruded(const From &from, std::string_view start, std::string_view end, std::string_view side) {
    switch (from.what) {
    case From::What::start: return std::string(start);
    case From::What::end: return std::string(end);
    case From::What::piece: return std::string(side);
    default: return {};
    }
}

/** A tool as a solid with names: `step/(parts)/role`, or `step/role` without parts. */
kernel::Result<Solid> named(const kernel::Result<kernel::Made> &made, const std::string &step, const std::string &parts, const Role &role) {
    if (!made)
        return made.failure();
    naming::FaceNames names(made->faces.size());
    for (std::size_t i = 0; i < made->faces.size(); ++i)
        for (const auto &from : made->faces[i])
            if (const auto what = role(from); !what.empty())
                names[i].push_back(parts.empty() ? step + "/" + what : naming::made_from(step, parts, what));
    return Solid{made->shape, std::move(names)};
}

/** Two solids made one, the names of both followed. */
kernel::Result<Solid> combined(const Solid &first, kernel::Boolean how, const kernel::Result<Solid> &second) {
    if (!second)
        return second.failure();
    double tolerance = 0;
    const auto made = kernel::combine_traced(how, first.shape, second->shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&first.faces, &second->faces}), std::max(tolerance, first.tolerance)};
}

/** The plane moved along its normal. */
kernel::Plane moved_by(const kernel::Plane &plane, double by) {
    auto moved = plane;
    moved.origin = at(plane, {0, 0}, by);
    return moved;
}

/** A round tool at a spot, from `from` to `to` along the normal of the plane. */
kernel::Result<kernel::Made> rod(const kernel::Plane &plane, const Spot &spot, double radius, double from, double to, double taper = 0) {
    const kernel::Profile profile{{kernel::Circle{{spot.u, spot.v}, radius}}, {}, moved_by(plane, from)};
    return kernel::extrude_traced(profile, plane.normal, to - from, taper);
}

/** The body before the split: of the back half the one it works on, of the front half as the step before the split left it. */
const Solid *base_of(const Inputs &in) {
    if (reference(in.step, "side") == "front")
        return model_steps::solid_of(in, reference(in.step, "original"), reference(in.step, "after"));
    return in.body;
}

/** The half of the body on one side of the plane, its face along the plane `split-1/cut`. */
kernel::Result<Solid> half_of(const Solid &base, const kernel::Plane &plane, bool front, const std::string &id) {
    const auto box = kernel::volume_and_box(base.shape);
    if (!box)
        return box.failure();
    const Vec3 centre{(box->low.x + box->high.x) / 2, (box->low.y + box->high.y) / 2, (box->low.z + box->high.z) / 2};
    const Vec3 size{box->high.x - box->low.x, box->high.y - box->low.y, box->high.z - box->low.z};
    const double big = 2 * std::sqrt(size.x * size.x + size.y * size.y + size.z * size.z) + 10;
    const auto c = split_layout::flat(plane, centre);
    const kernel::Point2 a{c.u - big, c.v - big}, b{c.u + big, c.v - big}, d{c.u + big, c.v + big}, e{c.u - big, c.v + big};
    const kernel::Profile square{{kernel::Line{a, b}, kernel::Line{b, d}, kernel::Line{d, e}, kernel::Line{e, a}}, {}, plane};
    const Vec3 way = front ? plane.normal : Vec3{-plane.normal.x, -plane.normal.y, -plane.normal.z};
    const auto tool = named(kernel::extrude_traced(square, way, big), id, {},
                            [](const From &from) { return from.what == From::What::start ? std::string("cut") : std::string("outside"); });
    auto made = combined(base, kernel::Boolean::intersect, tool);
    if (!made && made.failure().error == Error::empty_result)
        return Failure{Error::bad_input, std::string("Nothing of the body lies ") + (front ? "in front of" : "behind") + " the plane."};
    return made;
}

/** A column that carries a pin or boss in a hollow body, from the plane to the middle of the wall. */
kernel::Result<Solid> with_column(const Solid &half, const kernel::Plane &plane, const Spot &spot, bool front, const std::string &id,
                                  const std::string &parts) {
    if (!spot.hollow)
        return half;
    const double from = front ? 0 : spot.back, to = front ? spot.front : 0;
    return combined(half, kernel::Boolean::join, named(rod(plane, spot, spot.radius, from, to), id, parts, [](const From &one) {
                        return extruded(one, "column-start", "column-end", "column");
                    }));
}

/** The pin on the back half: straight, then a chamfer of 0.5 mm to its tip (C3). */
kernel::Result<Solid> with_pin(const Solid &half, const kernel::Plane &plane, const Spot &spot, double diameter, double length,
                               const std::string &id, const std::string &parts) {
    constexpr double chamfer = 0.5;
    const auto made = combined(half, kernel::Boolean::join, named(rod(plane, spot, diameter / 2, -1, length - chamfer), id, parts, [](const From &one) {
                                   return extruded(one, "base", "neck", "side");
                               }));
    if (!made)
        return made;
    return combined(*made, kernel::Boolean::join, named(rod(plane, spot, diameter / 2, length - chamfer, length, 45), id, parts, [](const From &one) {
                        return extruded(one, "neck", "tip", "chamfer");
                    }));
}

/** Where a dovetail runs: a plane at one end of the cut face, its normal along the run and its y along the normal of the split. */
struct Dovetail {
    kernel::Plane plane;
    double run = 0;
};

/** The tongue of a dovetail, or its groove, wider by the clearance at right angles to each side (C4). */
kernel::Outline dovetail_outline(double clearance, bool groove) {
    constexpr double narrow = 4, high = 4;
    const double slope = std::tan(15 * std::numbers::pi / 180), extra = clearance / std::cos(15 * std::numbers::pi / 180);
    const double low = groove ? -1 : -0.5, top = groove ? high + clearance : high;
    const auto half = [&](double t) { return narrow / 2 + t * slope + (groove ? extra : 0); };
    const kernel::Point2 a{-half(low), low}, b{half(low), low}, c{half(top), top}, d{-half(top), top};
    return {kernel::Line{a, b}, kernel::Line{b, c}, kernel::Line{c, d}, kernel::Line{d, a}};
}

/** Where the dovetails go: along the longer side of the cut face, spread evenly across it. */
std::vector<Dovetail> dovetails_of(const kernel::Plane &plane, const split_layout::Box &box, int count) {
    const Vec3 &x = plane.x_axis, &n = plane.normal;
    const Vec3 y{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z, n.x * x.y - n.y * x.x};
    const bool along_x = box.high.u - box.low.u >= box.high.v - box.low.v;
    std::vector<Dovetail> all;
    for (int k = 0; k < count; ++k) {
        const double across = (k + 0.5) / count;
        const double u = along_x ? box.low.u - 5 : box.low.u + across * (box.high.u - box.low.u);
        const double v = along_x ? box.low.v + across * (box.high.v - box.low.v) : box.low.v - 5;
        all.push_back({{at(plane, {u, v}, 0), along_x ? y : Vec3{-x.x, -x.y, -x.z}, along_x ? x : y},
                       (along_x ? box.high.u - box.low.u : box.high.v - box.low.v) + 10});
    }
    return all;
}

/** The tongue joined to the back half where the body is, or the groove cut from the front half. */
kernel::Result<Solid> with_dovetail(const Solid &half, const Solid &base, const Dovetail &where, double clearance, bool front,
                                    const std::string &id, const std::string &parts) {
    const kernel::Profile profile{dovetail_outline(clearance, front), {}, where.plane};
    const std::string word = front ? "groove" : "tongue";
    const auto tool = named(kernel::extrude_traced(profile, where.plane.normal, where.run), id, parts, [&](const From &from) {
        return from.what == From::What::piece ? word + std::to_string(from.number) : word + "-end";
    });
    if (front)
        return combined(half, kernel::Boolean::cut, tool);
    if (!tool)
        return tool.failure();
    const auto piece = combined(*tool, kernel::Boolean::intersect, base);
    if (!piece)
        return Failure{Error::bad_input, "The " + parts + " finds no material across the cut."};
    return combined(half, kernel::Boolean::join, piece);
}

/** The screw of the bosses, or its insert (C5). */
const features::HoleSize *screw_of(const Step &step) {
    const auto screw = reference(step, "screw").empty() ? std::string("M2") : reference(step, "screw");
    if (reference(step, "insert") == "yes")
        return features::hole_size("insert-" + screw);
    return features::hole_size(screw);
}

/** The outer size of a boss: the head of the screw, or the insert with a wall round it. */
double boss_size(const features::HoleSize &size) { return size.insert ? size.clearance + 2 : size.head; }

/** A boss: on the back half a tap drill hole or one for an insert, on the front half a clearance hole and a seat for the head (C5). */
kernel::Result<Solid> with_boss(const Solid &half, const kernel::Plane &plane, const Spot &spot, const features::HoleSize &size,
                                bool front, const std::string &id, const std::string &parts) {
    if (!front) {
        const double diameter = size.insert ? size.clearance : size.tap_drill;
        const double depth = size.insert ? size.head + 1 : 3 * size.nominal;
        return combined(half, kernel::Boolean::cut, named(rod(plane, spot, diameter / 2, -depth, 1), id, parts, [](const From &one) {
                            return extruded(one, "tap-end", "tap-start", "tap");
                        }));
    }
    const double through = size.insert ? size.nominal + 0.4 : size.clearance;
    const double head_depth = size.insert ? 2 : size.head_depth;
    const auto made = combined(half, kernel::Boolean::cut, named(rod(plane, spot, through / 2, -1, spot.outside + 1), id, parts, [](const From &one) {
                                   return extruded(one, "clearance-start", "clearance-end", "clearance");
                               }));
    if (!made)
        return made;
    const double head = size.insert ? size.nominal * 1.9 : size.head;
    return combined(*made, kernel::Boolean::cut,
                    named(rod(plane, spot, head / 2, spot.outside - head_depth, spot.outside + 1), id, parts,
                          [](const From &one) { return extruded(one, "seat-floor", "seat-end", "seat"); }));
}

/** A list of places, each two numbers from 0 to 1 or null. */
std::vector<std::optional<split_layout::Flat>> places_of(const std::string &text) {
    std::vector<std::optional<split_layout::Flat>> places;
    const auto read = json::parse(text);
    const auto *list = read ? read->as<json::Array>() : nullptr;
    for (const auto &entry : list ? *list : json::Array{}) {
        const auto numbers = model_steps::numbers_of(&entry, 2);
        places.push_back(numbers.size() == 2 ? std::optional<split_layout::Flat>(split_layout::Flat{numbers[0], numbers[1]}) : std::nullopt);
    }
    return places;
}

/** A count from 0 to the most, or nothing. */
std::optional<int> count_of(const Step &step, const char *name, int most) {
    const double number = value(step, name);
    if (!(number >= 0 && number <= most) || number != std::floor(number))
        return std::nullopt;
    return static_cast<int>(number);
}

/** The plane of the split: an origin plane or a flat face, moved by the offset. */
kernel::Result<kernel::Plane> split_plane(const Inputs &in, const Solid &base) {
    const auto &step = in.step;
    if (const auto face = reference(step, "face"); !face.empty()) {
        const auto on = reference(step, "faceBody");
        const auto *solid = on == reference(step, "original") || on == reference(step, "body") ? &base : model_steps::solid_of(in, on);
        if (!solid)
            return Failure{Error::lost_reference, "The body of the face that it splits along is not there."};
        const auto numbers = model_steps::face_of(*solid, face, naming::Takes::plane);
        if (!numbers)
            return numbers.failure();
        const auto flat = kernel::flat_face(solid->shape, *numbers);
        if (!flat)
            return Failure{Error::bad_input, "A split needs a flat face."};
        return moved_by(flat->plane, value(step, "offset"));
    }
    return core::attach::origin_plane(reference(step, "plane"), value(step, "offset"));
}

} // namespace

kernel::Result<Solid> split(const Inputs &in) {
    const auto &step = in.step;
    const auto *base = base_of(in);
    if (!base)
        return Failure{Error::bad_input, "There is no body before it."};
    const bool front = reference(step, "side") == "front";
    const auto plane = split_plane(in, *base);
    if (!plane)
        return plane.failure();
    const auto loops = kernel::section(base->shape, *plane);
    if (!loops)
        return loops.failure();
    if (loops->empty())
        return Failure{Error::bad_input, "The plane does not cross this body."};
    const auto pins = count_of(step, "pins", MOST), bosses = count_of(step, "bosses", MOST), dovetails = count_of(step, "dovetails", MOST);
    if (!pins || !bosses || !dovetails)
        return Failure{Error::bad_count, "A split has from 0 to " + std::to_string(MOST) + " pins, bosses and dovetails."};
    const double clearance = value(step, "clearance", 0.2), diameter = value(step, "pinDiameter", 4), length = value(step, "pinLength", 5);
    const auto *size = screw_of(step);
    if (*bosses > 0 && !size)
        return Failure{Error::bad_input, "There is no screw " + reference(step, "screw") + " for the bosses."};
    const split_layout::Wanted wanted{.pins = *pins,
                                      .pin_radius = diameter / 2 + clearance + split_layout::AROUND,
                                      .pin_places = places_of(reference(step, "places")),
                                      .bosses = *bosses,
                                      .boss_radius = size ? boss_size(*size) / 2 + split_layout::AROUND : 0,
                                      .boss_places = places_of(reference(step, "bossPlaces")),
                                      .depth = length + clearance};
    const auto layout = split_layout::layout(*loops, *plane, base->shape, wanted);
    if (!layout)
        return layout.failure();
    auto made = half_of(*base, *plane, front, step.id);
    const auto each = [&](const auto &add) {
        for (std::size_t i = 0; i < layout->pins.size() && made; ++i)
            made = add(*made, layout->pins[i], "pin" + std::to_string(i + 1), true);
        for (std::size_t i = 0; i < layout->bosses.size() && made; ++i)
            made = add(*made, layout->bosses[i], "boss" + std::to_string(i + 1), false);
    };
    each([&](const Solid &half, const Spot &spot, const std::string &parts, bool) {
        return with_column(half, *plane, spot, front, step.id, parts);
    });
    each([&](const Solid &half, const Spot &spot, const std::string &parts, bool pin) -> kernel::Result<Solid> {
        if (!pin)
            return with_boss(half, *plane, spot, *size, front, step.id, parts);
        if (!front)
            return with_pin(half, *plane, spot, diameter, length, step.id, parts);
        return combined(half, kernel::Boolean::cut, named(rod(*plane, spot, diameter / 2 + clearance, -1, length + clearance), step.id, parts,
                                                          [](const From &one) { return extruded(one, "hole-start", "hole-end", "hole"); }));
    });
    const auto ways = dovetails_of(*plane, split_layout::box_of(*loops), *dovetails);
    for (std::size_t i = 0; i < ways.size() && made; ++i)
        made = with_dovetail(*made, *base, ways[i], front ? clearance : 0, front, step.id, "dovetail" + std::to_string(i + 1));
    return made;
}

void read_split(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto *named = text_of(params, "body");
    const auto body = named ? *named : model_steps::last_body(plan, part);
    step.references["body"] = body;
    step.references["side"] = "back";
    if (!body_in(plan, body))
        return refuse(step, Error::lost_reference, "The body " + body + " that it splits is not before it.");
    if (const auto face = params.find("face"); face != params.end()) {
        const auto name = core::attach::part_name_from(&face->second);
        if (!name)
            return refuse(step, Error::bad_input, "The face to split along is not named.");
        step.references["face"] = name->path;
        step.references["faceBody"] = name->feature;
        model_steps::use(step, plan, name->feature);
    } else {
        const auto *plane = text_of(params, "plane");
        step.references["plane"] = plane ? *plane : "right";
    }
    if (!step.values.contains("clearance")) { // R-FEAT-021 C6: the printer's slip fit
        step.values["clearance"] = 0.2;
        if (model.printer)
            if (const auto slip = model.printer->values.find("slip"); slip != model.printer->values.end())
                step.values["clearance"] = slip->second;
    }
    for (const char *name : {"screw", "front", "back", "group"})
        if (const auto *text = text_of(params, name))
            step.references[name] = *text;
    if (const auto found = params.find("insert"); found != params.end() && found->second.as<bool>() && *found->second.as<bool>())
        step.references["insert"] = "yes";
    for (const char *name : {"places", "bossPlaces"})
        if (const auto found = params.find(name); found != params.end())
            step.references[name] = json::write(found->second);
}

std::string after_id(const Plan &plan, const std::string &id, const std::string &body) {
    int bodies = 0;
    for (const auto &one : plan.bodies)
        bodies += std::any_of(one.steps.begin(), one.steps.end(), [&](const Step &step) { return step.id == id; }) ? 1 : 0;
    return bodies > 1 ? id + "@" + body : id;
}

void place_split(Plan &plan, Step step, std::string_view part) {
    const auto body = reference(step, "body");
    auto found = std::find_if(plan.bodies.begin(), plan.bodies.end(), [&](const Body &one) { return one.id == body && one.part == part; });
    if (found == plan.bodies.end() || found->steps.empty())
        return onto_body(plan, std::move(step), part);
    std::string before = found->steps.front().id;
    for (const auto &one : found->steps)
        if (!one.suppressed)
            before = one.id;
    Step front = step;
    front.references.erase("body");
    front.references["side"] = "front";
    front.references["original"] = body;
    front.references["after"] = after_id(plan, before, body);
    front.after = {front.references["after"]};
    model_steps::use(front, plan, body);
    if (const auto name = reference(step, "back"); !name.empty())
        found->name = name;
    const auto front_name = reference(step, "front");
    onto_body(plan, std::move(step), part);
    own_body(plan, std::move(front), part);
    plan.bodies.back().name = front_name;
}

} // namespace eval::model_splits
