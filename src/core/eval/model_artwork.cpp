#include "core/eval/model_artwork.h"

#include "core/artwork/drawing.h"
#include "core/artwork/stroke.h"
#include "core/attach/attachment.h"
#include "core/eval/key.h"
#include "core/eval/model_steps.h"
#include "core/features/hole.h"
#include "core/kernel/anatomy.h"
#include "core/kernel/face.h"
#include "core/kernel/measure.h"
#include "core/kernel/relief.h"
#include "core/naming/names.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace eval::model_artwork {
namespace {

namespace art = core::artwork;
using art::Shapes;
using kernel::Error;
using kernel::Failure;
using kernel::Plane;
using kernel::Point2;
using kernel::Vec3;
using model_steps::dot;
using model_steps::minus;
using model_steps::plus;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::times;
using model_steps::value;

/** The two rules of a fence are no further apart than this unless told so, in mm: about the length of a fence. */
constexpr double WIDEST_SPAN = 24 * 25.4;
/** What is left free beside a rule at the edge of the table, in mm. */
constexpr double BESIDE = 5;

bool is(const Step &step, const char *name) { return reference(step, name) == "yes"; }

Vec3 across(const Vec3 &a, const Vec3 &b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
Vec3 unit(const Vec3 &v) { return times(v, 1 / std::sqrt(dot(v, v))); }

/**
 * The plane as a reader sees it (R-FEAT-029 C5): on a level face from the front, so that the tops of letters point to the back, and
 * on any other with the top of the project up.
 */
Plane read_plane(const Vec3 &origin, const Vec3 &normal) {
    if (std::abs(normal.z) > 0.999)
        return {origin, unit(across({0, 1, 0}, normal)), normal};
    const auto up = minus({0, 0, 1}, times(normal, normal.z));
    return {origin, unit(across(up, normal)), normal};
}

Point2 on(const Plane &plane, const Vec3 &point) {
    const auto from = minus(point, plane.origin);
    return {dot(from, plane.x_axis), dot(from, across(plane.normal, plane.x_axis))};
}

/** The regions of a sketch, where they are drawn; on a round face about the middle of the drawing. */
kernel::Result<Laid> of_sketch(const Inputs &inputs, const std::optional<kernel::FlatFace> &flat) {
    const auto drawn = model_steps::plane_of(inputs);
    if (!drawn)
        return drawn.failure();
    Shapes shapes;
    for (auto &region : model_steps::regions_from(reference(inputs.step, "regions"), *drawn))
        shapes.push_back(std::move(region.profile));
    if (shapes.empty())
        return Failure{Error::bad_input, "The sketch has no closed shape for this."};
    const auto middle = art::box_of(shapes).middle();
    const auto y_axis = across(drawn->normal, drawn->x_axis);
    const auto there = plus(drawn->origin, plus(times(drawn->x_axis, middle.x), times(y_axis, middle.y)));
    Vec3 origin = there, normal;
    if (flat) {
        normal = flat->plane.normal;
        origin = minus(there, times(normal, dot(minus(there, flat->plane.origin), normal)));
        if (std::abs(dot(normal, drawn->normal)) < 0.99999)
            return Failure{Error::bad_input, "The sketch does not lie along this face."};
    } else {
        const auto touching = kernel::tangent_plane(inputs.body->shape, inputs.picks.front().numbers.front(), there);
        if (!touching)
            return touching.failure();
        origin = touching->origin;
        normal = touching->normal;
        if (std::abs(dot(normal, drawn->normal)) < 0.5)
            return Failure{Error::bad_input, "The sketch does not lie along this face."};
    }
    const Plane plane{origin, unit(minus(drawn->x_axis, times(normal, dot(drawn->x_axis, normal)))), normal};
    const double side = dot(across(normal, plane.x_axis), y_axis) < 0 ? -1 : 1; // drawn from behind
    return Laid{plane, art::moved(shapes, {1, 0, 0, side, -middle.x, -side * middle.y}), flat.has_value(), {}};
}

/** Where artwork goes on the face: the middle, and how much of the face there is around it. */
struct Room {
    Plane plane;
    std::optional<kernel::Extent> extent; ///< Of a flat face, from the plane's origin.
};

kernel::Result<Room> room_of(const Inputs &inputs, const std::optional<kernel::FlatFace> &flat) {
    const auto &faces = inputs.picks.front().numbers;
    if (!flat) {
        const auto place = json::parse(reference(inputs.step, "at"));
        const auto at = place ? core::attach::vector_from(&*place) : std::nullopt;
        if (!at)
            return Failure{Error::bad_input, "On a face that is not flat, say where: click the place on it."};
        const auto touching = kernel::tangent_plane(inputs.body->shape, faces.front(), *at);
        if (!touching)
            return touching.failure();
        return Room{read_plane(touching->origin, touching->normal), std::nullopt};
    }
    auto plane = read_plane(flat->plane.origin, flat->plane.normal);
    const auto whole = kernel::extent_of(inputs.body->shape, faces, plane);
    if (!whole)
        return whole.failure();
    const Point2 middle{(whole->low.x + whole->high.x) / 2, (whole->low.y + whole->high.y) / 2};
    plane.origin = features::on_frame(plane, middle.x, middle.y);
    return Room{plane, kernel::Extent{{whole->low.x - middle.x, whole->low.y - middle.y}, {whole->high.x - middle.x, whole->high.y - middle.y}}};
}

/** The rules of a scale on the face, before they are turned and moved; zero is at 0,0. */
kernel::Result<Shapes> rules_of(const Inputs &inputs, const Room &room, const std::optional<Point2> &opening, double hole) {
    const auto &step = inputs.step;
    const auto rule = rule_of(step);
    if (const auto why = art::problem_of(rule); !why.empty())
        return Failure{Error::bad_input, why};
    if (reference(step, "preset") != "fence") {
        const auto &called = reference(step, "direction");
        const auto way = called == "left" ? art::Way::left : called == "up" ? art::Way::up : called == "down" ? art::Way::down : art::Way::right;
        auto shapes = art::rule_shapes(rule, way, {});
        if (opening)
            return shapes;
        // Without a zero point the rule, from its first to its last tick, is in the middle of the face.
        const auto box = art::box_of(shapes).middle();
        const double half = art::marks_of(rule).ticks.back().at / 2;
        const bool level = way == art::Way::right || way == art::Way::left;
        const double along = way == art::Way::left || way == art::Way::down ? half : -half;
        return art::moved(shapes, level ? art::Move{1, 0, 0, 1, along, -box.y} : art::Move{1, 0, 0, 1, -box.x, along});
    }
    if (!opening)
        return Failure{Error::bad_input, "Pick the round opening of the bit to set zero."};
    const auto one = art::rule_shapes(rule, art::Way::up, {}, 1);
    double span = value(step, "span");
    if (!(span > 0)) {
        if (!room.extent)
            return Failure{Error::bad_input, "A fence scale goes on a flat face."};
        const double beside = std::min(room.extent->high.x - opening->x, opening->x - room.extent->low.x);
        span = std::min(WIDEST_SPAN, 2 * (beside - art::box_of(one).high.x - BESIDE));
    }
    if (span / 2 <= std::max(hole, 1.0))
        return Failure{Error::bad_input, "There is no room for the two rules beside the opening."};
    auto shapes = art::moved(one, {1, 0, 0, 1, span / 2, 0});
    for (auto &shape : art::rule_shapes(rule, art::Way::up, {-span / 2, 0}, -1))
        shapes.push_back(std::move(shape));
    if (is(step, "leftRight")) // R-FEAT-029 C6: from the edge of the opening to both sides
        for (const auto way : {art::Way::right, art::Way::left})
            for (auto &shape : art::rule_shapes(rule, way, {})) {
                const auto box = art::box_of(shape.outer);
                if (std::min(std::abs(box.low.x), std::abs(box.high.x)) > hole && box.low.x * box.high.x > 0 &&
                    std::max(std::abs(box.low.x), std::abs(box.high.x)) < span / 2 - 1)
                    shapes.push_back(std::move(shape));
            }
    return shapes;
}

/** The kept outlines of a text or a drawing in mm, their middle at 0,0, and the ends of open ones. */
kernel::Result<Laid> kept_shapes(const Step &step) {
    if (!step.data)
        return Failure{Error::bad_input, "The outlines are missing in the project file. Add the text or the drawing again."};
    const Failure damaged{Error::bad_input, "The outlines are damaged in the project file. Add the text or the drawing again."};
    if (text_of(sha256(*step.data)) != reference(step, "data"))
        return damaged;
    Shapes shapes;
    std::vector<std::pair<Point2, Point2>> open;
    Point2 middle;
    double scale = value(step, "height");
    if (reference(step, "source") == "text") {
        const auto read = json::parse(*step.data);
        auto kept = read ? art::shapes_from(*read) : std::nullopt;
        if (!kept)
            return damaged;
        shapes = std::move(*kept);
        middle = art::box_of(shapes).middle();
    } else {
        const auto drawing = art::drawing_from(*step.data);
        if (!drawing)
            return damaged;
        shapes = art::shapes_of(*drawing, is(step, "closeGaps"));
        if (shapes.empty())
            return Failure{Error::bad_input, NOTHING_CLOSED};
        open = art::counted(*drawing, is(step, "closeGaps")).open;
        const auto whole = art::box_of(*drawing); // with its open lines, so that closing a gap moves nothing
        const double width = whole.width();
        middle = whole.middle();
        scale = value(step, "width") > 0 && width > 0 ? value(step, "width") / width : 1;
    }
    if (!(scale > 0))
        return Failure{Error::bad_input, "The height of the text must be more than 0."};
    const art::Move sized{scale, 0, 0, scale, -scale * middle.x, -scale * middle.y};
    for (auto &[from, to] : open)
        from = sized.of(from), to = sized.of(to);
    return Laid{{}, art::moved(shapes, sized), true, std::move(open)};
}

/** Where it lies, for the panel: what of it can be dragged, and the ends of open outlines (SCR-MODEL-14 E5, E9). */
std::string about(const Step &step, const Laid &there) {
    const auto place = [&](const Point2 &at) {
        const auto on = features::on_frame(there.plane, at.x, at.y);
        return model_steps::numbers({on.x, on.y, on.z});
    };
    const auto vector = [](const Vec3 &v) { return model_steps::numbers({v.x, v.y, v.z}); };
    json::Array open;
    for (const auto &[from, to] : there.open)
        open.push_back({json::Array{place(from), place(to)}});
    json::Object marks{{"open", {std::move(open)}}};
    if (there.flat && reference(step, "source") != "sketch") { // a sketch lies where it is drawn
        const auto box = art::box_of(there.shapes);
        marks.emplace("origin", vector(there.plane.origin));
        marks.emplace("xAxis", vector(there.plane.x_axis));
        marks.emplace("yAxis", vector(across(there.plane.normal, there.plane.x_axis)));
        marks.emplace("low", model_steps::numbers({box.low.x, box.low.y}));
        marks.emplace("high", model_steps::numbers({box.high.x, box.high.y}));
    }
    return json::write(json::Value{json::Object{{"artwork", {std::move(marks)}}}});
}

/** What to look at before this is made: lines too thin for the tool, and artwork beside the face (R-FEAT-028 C6). */
std::string warning(const Step &step, const Shapes &shapes, bool over_edge) {
    std::string says;
    const double nozzle = value(step, "nozzle"), bit = value(step, "bit"), tool = bit > 0 ? bit : nozzle;
    if (tool > 0 && (bit > 0 || reference(step, "source") != "scale")) {
        const double least = art::thinnest(shapes);
        const auto units = bit > 0 && reference(step, "units") == "in" ? core::Units::inch_decimals : core::Units::mm;
        if (least > 0 && least < tool - 0.001)
            says = "The thinnest line is " + stock::length_text(least, units) + ": lines thinner than " +
                   stock::length_text(tool, units) + (bit > 0 ? " are too thin for this bit." : " may not print.");
    }
    if (over_edge)
        says += std::string(says.empty() ? "" : " ") + "Runs over the edge of the face.";
    return says;
}

double number_in(const json::Object &params, std::string_view name) {
    const auto found = params.find(name);
    const auto *number = found == params.end() ? nullptr : found->second.as<double>();
    return number ? *number : 0;
}

/** Adds a part of a body to the picks. */
void pick(Step &step, kernel::Part part, const core::attach::PartName &name, naming::Takes takes) {
    step.picks.push_back({part, name.path, name.seen ? std::optional<naming::Fingerprint>(*name.seen) : std::nullopt, takes});
}

} // namespace

art::Rule rule_of(const Step &step) {
    return {.length = value(step, "length"),
            .tick = value(step, "tick"),
            .number = value(step, "numberEvery"),
            .unit = reference(step, "unit") == "in" ? 25.4 : 1.0};
}

kernel::Result<Laid> laid(const Inputs &inputs) {
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    if (inputs.picks.empty() || inputs.picks.front().numbers.empty())
        return Failure{Error::bad_input, "It names no face to go on."};
    const auto face = kernel::flat_face(inputs.body->shape, inputs.picks.front().numbers);
    const auto flat = face ? std::optional(*face) : std::nullopt;
    const auto &step = inputs.step;
    if (reference(step, "source") == "sketch")
        return of_sketch(inputs, flat);
    const auto room = room_of(inputs, flat);
    if (!room)
        return room.failure();
    std::optional<Point2> opening;
    double hole = 0;
    if (inputs.picks.size() > 1) {
        const auto round = kernel::size_of(inputs.body->shape, kernel::Part::edge, inputs.picks[1].numbers.front());
        if (!round)
            return round.failure();
        if (!round->centre)
            return Failure{Error::bad_input, "The opening that sets zero is not round."};
        opening = on(room->plane, *round->centre);
        hole = round->radius.value_or(0);
    }
    Laid made;
    if (reference(step, "source") == "scale") {
        auto shapes = rules_of(inputs, *room, opening, hole);
        if (!shapes)
            return shapes.failure();
        made.shapes = std::move(*shapes);
    } else {
        auto kept = kept_shapes(step);
        if (!kept)
            return kept.failure();
        made = std::move(*kept);
    }
    const auto from = opening.value_or(Point2{});
    const auto move = art::turned(value(step, "angle"), {from.x + value(step, "x"), from.y + value(step, "y")});
    made.plane = room->plane;
    made.shapes = art::moved(made.shapes, move);
    made.flat = flat.has_value();
    for (auto &[start, end] : made.open)
        start = move.of(start), end = move.of(end);
    return made;
}

// trace: R-FEAT-027.C3, R-FEAT-028.C1, C2, C3, C5, C6, C7, R-FEAT-029.C4, C5, C6
kernel::Result<Solid> artwork(const Inputs &inputs) {
    const auto there = laid(inputs);
    if (!there)
        return there.failure();
    const auto &step = inputs.step;
    const bool raise = is(step, "raise");
    const auto made = kernel::relief(inputs.body->shape, there->shapes,
                                     {.face = inputs.picks.front().numbers.front(),
                                      .plane = there->plane,
                                      .depth = value(step, "depth"),
                                      .raise = raise,
                                      .through = is(step, "through")});
    if (!made)
        return made.failure();
    // R-FEAT-028 C5: every face that was raised or sunk has the same role, so that one colour takes them all.
    const auto names = naming::follow(made->made.faces, {&inputs.body->faces}, [&](const kernel::From &from) -> std::string {
        if (from.what == kernel::From::What::end)
            return step.id + (raise ? "/top" : "/floor");
        if (from.what == kernel::From::What::start) // of a raised shape, where it hangs over an edge
            return step.id + "/underside";
        if (from.what == kernel::From::What::piece)
            return step.id + "/outline-" + std::to_string(from.operand + 1) + "/piece-" + std::to_string(from.number + 1) + "/side";
        return {};
    });
    Solid solid{made->made.shape, names, std::max(made->tolerance, inputs.body->tolerance)};
    solid.check = warning(step, there->shapes, made->over_edge);
    solid.about = about(step, *there);
    return solid;
}

void read_artwork(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view /*part*/) {
    const auto &params = feature.params;
    for (const char *name : {"source", "data", "direction", "preset", "unit"})
        if (const auto *text = text_of(params, name))
            step.references[name] = *text;
    for (const char *name : {"raise", "through", "closeGaps", "leftRight"})
        if (const auto found = params.find(name); found != params.end())
            if (const auto *on = found->second.as<bool>(); on && *on)
                step.references[name] = "yes";
    for (const char *name : {"x", "y", "angle"})
        step.values[name] = number_in(params, name);
    if (const auto at = params.find("at"); at != params.end())
        step.references["at"] = json::write(at->second);
    if (model.printer)
        if (const auto nozzle = model.printer->values.find("nozzle"); nozzle != model.printer->values.end())
            step.values["nozzle"] = nozzle->second;
    if (step.values.contains("bit") && model.units != core::Units::mm)
        step.references["units"] = "in";
    const auto given = params.find("face");
    const auto face = core::attach::part_name_from(given == params.end() ? nullptr : &given->second);
    if (!face)
        return refuse(step, Error::bad_input, "It names no face to go on.");
    step.references["body"] = face->feature;
    pick(step, kernel::Part::face, *face, naming::Takes::plane);
    const auto &source = reference(step, "source");
    if (source == "scale") {
        if (const auto opening = params.find("opening"); opening != params.end()) {
            const auto edge = core::attach::part_name_from(&opening->second);
            if (!edge || edge->feature != face->feature)
                return refuse(step, Error::bad_input, "The opening that sets zero is not of the same body as the face.");
            pick(step, kernel::Part::edge, *edge, naming::Takes::one);
        }
    } else if (source == "sketch") {
        model_steps::take_drawing_regions(step, feature, model, plan);
    } else if (const auto kept = model.geometry.find(reference(step, "data")); kept != model.geometry.end()) {
        step.data = kept->second;
    }
}

} // namespace eval::model_artwork
