/**
 * @file
 * What the board view shows of the case (R-ELEC-029 C1, C3): its outline around the board, the openings that a part can take its place
 * from, the parts that are tied to one, and the lines of a sketch that is shown as a reference.
 */
#include "core/attach/attachment.h"
#include "core/attach/body.h"
#include "core/drawing/lines.h"
#include "core/artwork/outlines.h"
#include "core/electronics/board_shape.h"
#include "core/electronics/boards.h"
#include "core/electronics/case_commands.h"
#include "core/electronics/case_links.h"
#include "core/electronics/cutouts.h"
#include "core/electronics/enclosure.h"
#include "core/electronics/flat.h"
#include "core/electronics/mounting_plate.h"
#include "core/electronics/previews.h"
#include "core/electronics/typed_board.h"
#include "core/eval/plan.h"
#include "core/json_fields.h"
#include "core/kernel/grown.h"
#include "core/kernel/hidden_lines.h"
#include "core/kernel/measure.h"
#include "core/library/outline.h"
#include "core/sketch/args.h"
#include "core/sketch/sketch.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::text_of;
using kernel::Point2;
using Line = std::vector<Point2>;

constexpr double STAND_IN = 10;     ///< How far the outline runs outside a board without a case (C1).
constexpr double LEAST_OVER = 1.0 / 3; ///< Of the board that a drawn part must cover to count as its case: a half or a third of a divided one does, a cap does not.
constexpr double SAME_PLACE = 0.05; ///< Openings above each other with their middles this near are one.
constexpr int PER_CURVE = 24;       ///< Points for each curve of the outline without a case.

/** A body of the case. */
struct CaseBody {
    std::string id, name;
    std::shared_ptr<const attach::Body> body;
    FlatBox box = {};
};

/** The types that a body of a case never starts with. */
bool is_no_case(const std::string &type) {
    return type == "board" || type == "board_component" || type == "library_part" || type == REFERENCE_BOARD || type == MOUNTING_PLATE;
}

/** Whether a body is part of the case of a board by what was made for it: yes, no because it is for another one, or nothing. */
std::optional<bool> made_for(const Model &model, const eval::Body &body, const std::string &board) {
    std::optional<bool> found;
    for (const auto &step : body.steps) {
        auto feature = attach::feature_of(model, step.id);
        if (!feature)
            continue;
        if (feature->type == BOARD_ENCLOSURE_LID)
            feature = attach::feature_of(model, text_of({feature->params}, "of"));
        if (!feature || (feature->type != BOARD_ENCLOSURE && feature->type != BOARD_CUTOUTS))
            continue;
        if (text_of({feature->params}, "board") == board)
            return true;
        if (feature->type == BOARD_ENCLOSURE)
            found = false;
    }
    return found;
}

std::vector<CaseBody> case_of(const Model &model, const attach::Bodies &bodies, const std::string &board, const FlatBox &around, const std::function<bool()> &stop) {
    std::vector<CaseBody> all;
    for (const auto &one : eval::plan_of(model).bodies) {
        if (stop && stop())
            break;
        const auto first = attach::feature_of(model, one.id);
        if (!one.merged_into.empty() || !first || is_no_case(first->type))
            continue;
        const auto made = made_for(model, one, board);
        if (made == false)
            continue;
        const auto body = bodies(one.id);
        const auto box = body ? kernel::bounding_box(body->shape()) : kernel::Result<kernel::Measures>{kernel::Failure{}};
        if (!box)
            continue;
        const FlatBox flat{{box->low.x, box->low.y}, {box->high.x, box->high.y}};
        const double wide = std::min(flat.high.x, around.high.x) - std::max(flat.low.x, around.low.x), deep = std::min(flat.high.y, around.high.y) - std::max(flat.low.y, around.low.y);
        if (!made && (wide <= 0 || deep <= 0 || wide * deep < LEAST_OVER * (around.high.x - around.low.x) * (around.high.y - around.low.y)))
            continue;
        all.push_back({one.id, one.name.empty() ? body->part : one.name, body, flat});
    }
    return all;
}

void add(Line &line, const sketch::Curve &curve) {
    for (const auto &at : curve.corners(curve.from, curve.to))
        line.push_back({at.x, at.y});
}

/** What can be seen from above of the outside of bodies; the box around each when they have no clean outline. */
std::vector<Line> outline_of(const std::vector<CaseBody> &bodies) {
    std::vector<kernel::Shape> shapes;
    for (const auto &one : bodies)
        shapes.push_back(one.body->shape());
    std::vector<Line> lines;
    const auto edges = kernel::hidden_lines(shapes, *drawing::look_of("top"), true);
    if (const auto strokes = edges ? library::strokes_of(edges->edges) : std::nullopt)
        for (const auto &stroke : strokes->outer) {
            sketch::Sketch alone;
            const auto id = library::add_stroke(alone, stroke);
            Line line = {};
            for (const auto &curve : sketch::curves_of(alone, *alone.find(id)))
                add(line, curve);
            lines.push_back(std::move(line));
        }
    if (lines.empty())
        for (const auto &[id, name, body, box] : bodies)
            lines.push_back({box.low, {box.high.x, box.low.y}, box.high, {box.low.x, box.high.y}, box.low});
    return lines;
}

json::Value lines_json(const std::vector<Line> &lines) {
    json::Array all;
    for (const auto &line : lines)
        all.push_back(points_json(line));
    return {std::move(all)};
}

struct Window {
    attach::PartName name;
    std::string step = {}, called = {};
    bool round = false;
    Point2 at = {};
    double top = 0;
    Line line = {};
    FlatBox box = {};
};

/** The openings that lie along the board on one side of it, the smallest of those above each other. */
std::vector<Window> windows_of(const Model &model, const std::vector<CaseBody> &bodies, const FlatBox &board, std::optional<bool> above, double thickness, const std::function<bool()> &stop) {
    std::vector<Window> all;
    const auto size = [](const FlatBox &box) { return (box.high.x - box.low.x) * (box.high.y - box.low.y); };
    for (const auto &one : bodies) {
        const auto found = kernel::flat_openings(one.body->shape(), {0, 0, 1}, stop);
        if (!found)
            continue;
        for (const auto &opening : *found) {
            const auto &centre = opening.at.centre;
            if (above && (*above ? centre.z <= thickness : centre.z >= 0))
                continue;
            Window window{.name = {}, .round = opening.round, .at = {centre.x, centre.y}, .top = centre.z};
            for (const auto &corner : opening.corners)
                window.line.push_back({corner.x, corner.y});
            window.box = box_of(Flat{.core = window.line});
            if (window.box.high.x - window.box.low.x > board.high.x - board.low.x && window.box.high.y - window.box.low.y > board.high.y - board.low.y)
                continue; // the inside of a shell
            const auto edge = std::ranges::find_if(opening.edges, [&](std::uint32_t number) { return one.body->name_of(kernel::Part::edge, number, one.id).has_value(); });
            if (edge == opening.edges.end())
                continue;
            window.name = *one.body->name_of(kernel::Part::edge, *edge, one.id);
            const auto cutter = cutter_of(model, window.name.path);
            if (!cutter || cutter->type == BOARD_ENCLOSURE || cutter->type == BOARD_ENCLOSURE_LID)
                continue; // its holes for screws and air are where the board wants them
            window.step = cutter->id;
            window.called = cutter->name;
            const auto same = std::ranges::find_if(all, [&](const Window &other) { return std::hypot(other.at.x - window.at.x, other.at.y - window.at.y) < SAME_PLACE; });
            if (same == all.end())
                all.push_back(std::move(window));
            else if (const double now = size(window.box), was = size(same->box); now < was - 1e-6 || (now < was + 1e-6 && window.top > same->top))
                *same = std::move(window);
        }
    }
    return all;
}

/** The lines of a sketch as seen from above, where the board is. */
std::vector<Line> reference_of(const Model &model, std::string_view id) {
    std::vector<Line> lines;
    const auto feature = attach::feature_of(model, id);
    if (!feature || feature->type != "sketch")
        return lines;
    const auto read = sketch::from_json(feature->params);
    const auto *drawing = std::get_if<sketch::Sketch>(&read);
    if (!drawing)
        return lines;
    const auto plane = attach::place_of(model, *feature).face.plane;
    const auto &x = plane.x_axis, &n = plane.normal;
    const Point2 up{n.y * x.z - n.z * x.y, n.z * x.x - n.x * x.z};
    for (const auto &entity : drawing->entities) {
        if (entity.construction || entity.kind == sketch::Kind::point)
            continue;
        Line line = {};
        for (const auto &curve : sketch::curves_of(*drawing, entity))
            add(line, curve);
        for (auto &at : line)
            at = {plane.origin.x + at.x * x.x + at.y * up.x, plane.origin.y + at.x * x.y + at.y * up.y};
        lines.push_back(std::move(line));
    }
    return lines;
}

json::Value links_json(const Model &model, const Layout &layout) {
    json::Array all;
    for (const auto &placement : layout.placements)
        for (const auto &link : placement.case_links) {
            const auto cutter = cutter_of(model, link.opening.path);
            const auto part = placed_part(model, placement);
            const auto at = part ? middle_of(*part, link.round) : placement.spot->at;
            all.push_back({json::Object{{"part", {placement.part}},
                                        {"opening", attach::to_json(link.opening)},
                                        {"name", {cutter ? cutter->name : ""}},
                                        {"drive", {link.drives ? "case" : "part"}},
                                        {"state", {link.state}},
                                        {"x", {at.x}},
                                        {"y", {at.y}}}});
        }
    return {std::move(all)};
}

json::Value board_case(const Model &model, const json::Value &args, const std::function<bool()> &stop) {
    const auto *layout = layout_named(model, text_of(args, "layout"));
    if (!layout || is_proto_board(layout->type))
        return problem("This is not a milled board.");
    const auto shape = shape_of(model, *layout);
    if (const auto *refusal = std::get_if<Refusal>(&shape))
        return problem(refusal->reason);
    const auto &rim = std::get<BoardShape>(shape).outer;
    const auto around = box_of(Flat{.core = rim.corners});
    std::string board;
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            if (feature->type == "board" && text_of({feature->params}, "layout") == layout->id)
                board = feature->id;

    const auto all = attach::bodies_of(model);
    const auto bodies = case_of(model, all, board, around, stop);
    std::vector<Line> outline;
    if (!bodies.empty()) {
        outline = outline_of(bodies);
    } else if (const auto grown = kernel::grown(rim.line, STAND_IN)) {
        outline.push_back(artwork::points_of(grown->line, PER_CURVE));
        outline.back().push_back(outline.back().front());
    }
    std::optional<bool> above;
    const auto placement = std::ranges::find(layout->placements, text_of(args, "part"), &Placement::part);
    if (placement != layout->placements.end() && placement->spot)
        above = placement->spot->top;
    json::Array names, openings;
    for (const auto &one : bodies)
        names.push_back({one.name});
    for (const auto &one : windows_of(model, bodies, around, above, layout->board.thickness, stop))
        openings.push_back({json::Object{{"opening", attach::to_json(one.name)},
                                         {"step", {one.step}},
                                         {"name", {one.called}},
                                         {"round", {one.round}},
                                         {"x", {one.at.x}},
                                         {"y", {one.at.y}},
                                         {"width", {one.box.high.x - one.box.low.x}},
                                         {"height", {one.box.high.y - one.box.low.y}},
                                         {"points", points_json(one.line)}}});
    return {json::Object{{"from", {bodies.empty() ? "stand_in" : "case"}},
                         {"names", {std::move(names)}},
                         {"outline", lines_json(outline)},
                         {"openings", {std::move(openings)}},
                         {"links", links_json(model, *layout)},
                         {"reference", lines_json(reference_of(model, text_of(args, "sketch")))}}};
}

json::Value upkeep(const Model &model, const json::Value & /*args*/, const std::function<bool()> & /*stop*/) {
    return {json::Object{{"behind", {links_read_again(model).behind}}}};
}

} // namespace

std::vector<NamedView> case_views() { return {{"board_case", &beside<&board_case>, true}, {"case_upkeep", &beside<&upkeep>, true}}; }

std::vector<ApartView> case_apart_views() { return {{"board_case", &board_case}, {"case_upkeep", &upkeep}}; }

} // namespace core::electronics
