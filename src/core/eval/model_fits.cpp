/**
 * @file
 * The steps of sockets and test pieces (R-FEAT-024, R-FEAT-025), and the fit of a hole for a part (R-FEAT-023).
 *
 * The pocket of a socket names its sides `socket-1/wall`, the sides of a core it keeps `socket-1/core`, its floor
 * `socket-1/floor` and the round corners a milled pocket has `socket-1/corner`. A test piece names its opening
 * `fit_piece-1/bore` (round) or `fit_piece-1/opening`, its outside `/outside`, its tab `/tab` and the engraved gap `/label`.
 */
#include "core/eval/model_fits.h"

#include "core/attach/attachment.h"
#include "core/eval/model_steps.h"
#include "core/eval/split_layout.h"
#include "core/features/extrude.h"
#include "core/features/fits.h"
#include "core/kernel/face.h"
#include "core/kernel/history.h"
#include "core/kernel/splits.h"
#include "core/naming/names.h"
#include "core/naming/reference.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace eval::model_fits {
namespace {

using kernel::Error;
using kernel::Failure;
using kernel::From;
using kernel::Point2;
using model_steps::reference;
using model_steps::refuse;
using model_steps::text_of;
using model_steps::value;

/** The thinnest wall round a socket (R-FEAT-024 C5). */
constexpr double THINNEST = 0.4;
/** How far a test piece goes up, and its wall when round and when not (R-FEAT-025 C2). */
constexpr double PIECE_HEIGHT = 5, RING_WALL = 3, FRAME_WALL = 5;
/** How deep the gap is engraved into a test piece (C3). */
constexpr double ENGRAVED = 0.4;

/** The fit of a step; slip when it names none. */
features::Fit fit_of(const Step &step) { return features::fit_named(reference(step, "fit")).value_or(features::Fit::slip); }

/** How far the outline of a part is grown for its fit: the gap, or for Press half the gap inwards. */
double growth(const Step &step) {
    const auto gap = value(step, "gap");
    return fit_of(step) == features::Fit::press ? -gap / 2 : gap;
}

/** The plane moved along its normal. */
kernel::Plane moved_by(const kernel::Plane &plane, double by) {
    auto moved = plane;
    moved.origin = split_layout::at(plane, {0, 0}, by);
    return moved;
}

/** A tool extruded from a profile, its faces named by what they were made from; an empty role leaves a face unnamed. */
kernel::Result<features::Named> tool_of(const kernel::Profile &profile, const kernel::Vec3 &way, double distance, const std::string &id,
                                        std::string_view start, std::string_view end, std::string_view outside, std::string_view inside) {
    const auto made = kernel::extrude_traced(profile, way, distance);
    if (!made)
        return made.failure();
    naming::FaceNames names(made->faces.size());
    for (std::size_t i = 0; i < made->faces.size(); ++i)
        for (const auto &from : made->faces[i]) {
            std::string_view role;
            if (from.what == From::What::start)
                role = start;
            else if (from.what == From::What::end)
                role = end;
            else if (from.what == From::What::piece)
                role = from.operand == 0 ? outside : inside;
            if (!role.empty())
                names[i].push_back(id + "/" + std::string(role));
        }
    return features::Named{made->shape, std::move(names)};
}

/** The corners of a loop of lines, in order; empty when it has a piece that is not a line. */
std::vector<Point2> corners_of(const kernel::Outline &outline) {
    std::vector<std::pair<Point2, Point2>> lines;
    for (const auto &piece : outline) {
        const auto *line = std::get_if<kernel::Line>(&piece);
        if (!line)
            return {};
        lines.emplace_back(line->from, line->to);
    }
    const auto same = [](const Point2 &a, const Point2 &b) { return std::hypot(a.x - b.x, a.y - b.y) < 1e-6; };
    std::vector<Point2> corners;
    if (lines.size() < 3)
        return corners;
    // The first line runs towards the end it shares with the second; each next one from where the last one ended.
    Point2 end = same(lines[0].second, lines[1].first) || same(lines[0].second, lines[1].second) ? lines[0].second : lines[0].first;
    corners.push_back(same(end, lines[0].second) ? lines[0].first : lines[0].second);
    for (std::size_t i = 1; i < lines.size(); ++i) {
        corners.push_back(end);
        end = same(lines[i].first, end) ? lines[i].second : lines[i].first;
    }
    return corners;
}

/**
 * The round corners a tool of this radius leaves in the outer corners of a pocket, so that a square part goes in (C4): the
 * tool moved along the middle of the corner until its edge is 0.01 mm past the corner, which cuts a little into both sides. Each is
 * drawn as two arcs that meet inside the pocket, so that what is left of it is one face.
 */
std::vector<kernel::Outline> reliefs(const kernel::Outline &outline, double radius) {
    const auto corners = corners_of(outline);
    std::vector<kernel::Outline> found;
    double area = 0;
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto &a = corners[i], &b = corners[(i + 1) % corners.size()];
        area += a.x * b.y - b.x * a.y;
    }
    for (std::size_t i = 0; i < corners.size(); ++i) {
        const auto &a = corners[(i + corners.size() - 1) % corners.size()], &b = corners[i], &c = corners[(i + 1) % corners.size()];
        const double turn = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        if (turn * area <= 0) // a corner that points inwards needs no relief
            continue;
        const double la = std::hypot(a.x - b.x, a.y - b.y), lc = std::hypot(c.x - b.x, c.y - b.y);
        if (la < 1e-9 || lc < 1e-9)
            continue;
        Point2 in{(a.x - b.x) / la + (c.x - b.x) / lc, (a.y - b.y) / la + (c.y - b.y) / lc};
        const double length = std::hypot(in.x, in.y);
        if (length < 1e-9)
            continue;
        const double ux = in.x / length, uy = in.y / length, reach = radius - 0.01, cx = b.x + reach * ux, cy = b.y + reach * uy;
        const auto turned = [&](double degrees) {
            const double a = degrees * std::acos(-1.0) / 180;
            return Point2{cx + radius * (ux * std::cos(a) - uy * std::sin(a)), cy + radius * (ux * std::sin(a) + uy * std::cos(a))};
        };
        found.push_back({kernel::Arc{turned(45), turned(180), turned(-45)}, kernel::Arc{turned(-45), turned(0), turned(45)}});
    }
    return found;
}

/** The distance from a point to a closed line of points, with the nearest point on it. */
double distance_to(const Point2 &p, const std::vector<Point2> &points, Point2 &nearest) {
    double best = std::numeric_limits<double>::infinity();
    for (std::size_t i = 0; i < points.size(); ++i) {
        const auto &a = points[i], &b = points[(i + 1) % points.size()];
        const double dx = b.x - a.x, dy = b.y - a.y, length = dx * dx + dy * dy;
        const double t = length < 1e-18 ? 0 : std::clamp(((p.x - a.x) * dx + (p.y - a.y) * dy) / length, 0.0, 1.0);
        const Point2 on{a.x + t * dx, a.y + t * dy};
        if (const double d = std::hypot(p.x - on.x, p.y - on.y); d < best) {
            best = d;
            nearest = on;
        }
    }
    return best;
}

/** Whether a point lies in the material of a section: inside an odd number of its loops. */
bool in_material(const Point2 &p, const std::vector<kernel::Loop> &loops) {
    bool inside = false;
    for (const auto &loop : loops)
        for (std::size_t i = 0, j = loop.points.size() - 1; i < loop.points.size(); j = i++) {
            const auto &a = loop.points[i], &b = loop.points[j];
            if ((a.y > p.y) != (b.y > p.y) && p.x < (b.x - a.x) * (p.y - a.y) / (b.y - a.y) + a.x)
                inside = !inside;
        }
    return inside;
}

/** Where the wall round the pocket is thinnest, when it is thinner than 0.4 mm (C5): `The wall at (x, y, z) is 0.2 mm; …`. */
std::optional<std::string> thin_wall(const std::vector<kernel::Loop> &part, const std::vector<kernel::Loop> &body, const kernel::Plane &plane,
                                     double grow) {
    double thinnest = std::numeric_limits<double>::infinity();
    Point2 where;
    for (const auto &loop : part) {
        if (!loop.outer)
            continue;
        for (const auto &p : loop.points) {
            double wall = std::numeric_limits<double>::infinity();
            Point2 at = p, nearest;
            for (const auto &edge : body) {
                Point2 on;
                if (const double d = distance_to(p, edge.points, on); d < wall) {
                    wall = d;
                    nearest = on;
                }
            }
            const double length = std::hypot(nearest.x - p.x, nearest.y - p.y);
            if (length > 1e-9)
                at = {p.x + (nearest.x - p.x) * grow / length, p.y + (nearest.y - p.y) * grow / length};
            wall = in_material(p, body) ? wall - grow : 0;
            if (wall < thinnest) {
                thinnest = wall;
                where = at;
            }
        }
    }
    if (thinnest >= THINNEST - 1e-9)
        return std::nullopt;
    const auto place = split_layout::at(plane, {where.x, where.y}, 0);
    using features::number_text;
    return "The wall at (" + number_text(place.x) + ", " + number_text(place.y) + ", " + number_text(place.z) + ") is " +
           number_text(std::max(thinnest, 0.0)) + " mm; it needs at least " + number_text(THINNEST) + " mm.";
}

/** A rectangle as an outline. */
kernel::Outline rectangle(double x0, double y0, double x1, double y1) {
    const Point2 a{x0, y0}, b{x1, y0}, c{x1, y1}, d{x0, y1};
    return {kernel::Line{a, b}, kernel::Line{b, c}, kernel::Line{c, d}, kernel::Line{d, a}};
}

/** The bars of a figure of seven segments in a cell 2.4 wide and 4.4 high, from its lower left corner; `.` and `-` too. */
std::vector<kernel::Outline> figure(char letter, double x, double y) {
    struct Bar {
        double x0, y0, x1, y1;
    };
    static const Bar SEGMENTS[7] = {{0.7, 3.8, 1.7, 4.4}, {1.8, 2.5, 2.4, 3.7}, {1.8, 0.7, 2.4, 1.9}, {0.7, 0, 1.7, 0.6},
                                    {0, 0.7, 0.6, 1.9},   {0, 2.5, 0.6, 3.7},   {0.7, 1.9, 1.7, 2.5}};
    static const char *const DIGITS[10] = {"abcdef", "bc", "abdeg", "abcdg", "bcfg", "acdfg", "acdefg", "abc", "abcdefg", "abcdfg"};
    std::vector<kernel::Outline> bars;
    if (letter == '.') {
        bars.push_back(rectangle(x + 0.2, y, x + 0.8, y + 0.6));
        return bars;
    }
    const char *on = letter == '-' ? "g" : letter >= '0' && letter <= '9' ? DIGITS[letter - '0'] : "";
    for (; *on; ++on) {
        const auto &bar = SEGMENTS[*on - 'a'];
        bars.push_back(rectangle(x + bar.x0, y + bar.y0, x + bar.x1, y + bar.y1));
    }
    return bars;
}

/** How wide a text of figures is. */
double width_of(const std::string &text) {
    double width = 0;
    for (const char letter : text)
        width += letter == '.' ? 1.2 : 3.0;
    return width;
}

/** The figures of a text engraved into the top of a piece, the cell of the first at `x`, `y`. */
kernel::Result<Solid> engraved(const Solid &piece, const std::string &text, double x, double y, const std::string &id) {
    std::vector<features::Region> regions;
    const kernel::Plane plane{{0, 0, PIECE_HEIGHT - ENGRAVED}, {1, 0, 0}, {0, 0, 1}};
    for (const char letter : text) {
        for (auto &bar : figure(letter, x, y))
            regions.push_back({kernel::Profile{std::move(bar), {}, plane}, "bar", {{"a", "b", "c", "d"}}});
        x += letter == '.' ? 1.2 : 3.0;
    }
    if (regions.empty())
        return piece;
    const auto made = features::extrude(regions, {.distance = 2 * ENGRAVED, .taper = 0, .direction = features::Direction::one_side, .distance2 = 0, .offset = 0, .reverse = false}, id);
    if (!made)
        return made.failure();
    features::Named tool = *made;
    for (auto &names : tool.faces)
        names = {id + "/label"};
    return model_steps::cut_by(piece, tool);
}

/** A solid of a tool joined to a piece, the names of both followed. */
kernel::Result<Solid> joined(const Solid &piece, const kernel::Result<features::Named> &tool) {
    if (!tool)
        return tool.failure();
    double tolerance = 0;
    const auto made = kernel::combine_traced(kernel::Boolean::join, piece.shape, tool->shape, &tolerance);
    if (!made)
        return made.failure();
    return Solid{made->shape, naming::follow(made->faces, {&piece.faces, &tool->faces}), std::max(tolerance, piece.tolerance)};
}

} // namespace

kernel::Result<double> fitted_diameter(const Inputs &inputs) {
    const auto *held = model_steps::solid_of(inputs, reference(inputs.step, "holds"));
    if (!held)
        return Failure{Error::lost_reference, "The part it fits, " + reference(inputs.step, "holds") + ", is not there."};
    const auto size = features::round_size(held->shape);
    if (!size)
        return Failure{Error::bad_input, "A hole fits a round part, such as a pin, a shaft or a bearing."};
    return features::fitted(*size, fit_of(inputs.step), value(inputs.step, "gap"));
}

kernel::Result<Solid> socket(const Inputs &inputs) {
    const auto &step = inputs.step;
    if (!inputs.body)
        return Failure{Error::bad_input, "There is no body before it."};
    if (inputs.picks.empty())
        return Failure{Error::bad_input, "It names no face to cut the pocket into."};
    const auto flat = kernel::flat_face(inputs.body->shape, inputs.picks.front().numbers);
    if (!flat)
        return Failure{Error::bad_input, "A socket starts on a flat face."};
    const auto *held = model_steps::solid_of(inputs, reference(step, "holds"));
    if (!held)
        return Failure{Error::lost_reference, "The part it holds, " + reference(step, "holds") + ", is not there."};
    const auto inside = moved_by(flat->plane, -0.01);
    const auto part = kernel::section(held->shape, inside);
    if (!part)
        return part.failure();
    if (part->empty())
        return Failure{Error::touches_nothing, "The part does not reach this face."};
    const auto body = kernel::section(inputs.body->shape, inside);
    if (!body)
        return body.failure();
    const double grow = growth(step);
    if (auto thin = thin_wall(*part, *body, flat->plane, grow))
        return Failure{Error::bad_input, std::move(*thin)};
    const double depth = value(step, "depth");
    if (depth <= 0)
        return Failure{Error::bad_input, "A socket goes into the face: its depth is above 0."};
    const bool keep = reference(step, "keepHoles") == "yes";
    const double tool = value(step, "tool");
    const auto top = moved_by(flat->plane, 0.01);
    const kernel::Vec3 down{-flat->plane.normal.x, -flat->plane.normal.y, -flat->plane.normal.z};
    std::vector<kernel::Profile> pockets;
    std::vector<kernel::Outline> corners;
    for (const auto &loop : *part) {
        if (!loop.outer && (!keep || pockets.empty()))
            continue;
        const auto grown = kernel::grown(loop.outline, inside, loop.outer ? grow : -grow);
        if (!grown)
            return grown.failure();
        if (!loop.outer) {
            pockets.back().holes.push_back(*grown);
            continue;
        }
        pockets.push_back({*grown, {}, top});
        if (tool > 0) // R-FEAT-024 C4: milled, the corners round as the tool
            for (const auto &corner : reliefs(*grown, tool / 2))
                corners.push_back(corner);
    }
    Solid made = *inputs.body;
    for (const auto &pocket : pockets) {
        const auto cutter = tool_of(pocket, down, depth + 0.01, step.id, "", "floor", "wall", "core");
        if (!cutter)
            return cutter.failure();
        auto cut = model_steps::cut_by(made, *cutter);
        if (!cut)
            return cut.failure();
        made = std::move(*cut);
    }
    for (const auto &corner : corners) {
        const auto cutter = tool_of({corner, {}, top}, down, depth + 0.01, step.id, "", "floor", "corner", "");
        if (!cutter)
            return cutter.failure();
        auto cut = model_steps::cut_by(made, *cutter);
        if (!cut)
            return cut.failure();
        made = std::move(*cut);
    }
    return made;
}

kernel::Result<Solid> fit_piece(const Inputs &inputs) {
    const auto &step = inputs.step;
    const auto *held = model_steps::solid_of(inputs, reference(step, "holds"));
    if (!held)
        return Failure{Error::lost_reference, "The part it is a test for, " + reference(step, "holds") + ", is not there."};
    const auto box = kernel::volume_and_box(held->shape);
    if (!box)
        return box.failure();
    const auto fit = fit_of(step);
    const double gap = value(step, "gap"), index = value(step, "index");
    const kernel::Vec3 up{0, 0, 1};
    kernel::Result<features::Named> shape = Failure{Error::bad_input, "No piece."};
    double left = 0, right = 0, bottom = 0; // of the piece, where its tab goes
    if (const auto size = features::round_size(held->shape)) {
        const double inner = features::fitted(*size, fit, gap) / 2, outer = inner + RING_WALL;
        const Point2 centre{box->low.x + outer + index * (2 * outer + 8), box->low.y - outer - 14};
        shape = tool_of({{kernel::Circle{centre, outer}}, {{kernel::Circle{centre, inner}}}, {}}, up, PIECE_HEIGHT, step.id, "bottom", "top",
                        "outside", "bore");
        left = centre.x - outer;
        right = centre.x + outer;
        bottom = centre.y - outer;
    } else {
        const kernel::Plane middle{{0, 0, (box->low.z + box->high.z) / 2}, {1, 0, 0}, {0, 0, 1}};
        const auto loops = kernel::section(held->shape, middle);
        if (!loops)
            return loops.failure();
        if (loops->empty())
            return Failure{Error::bad_input, "The part has no outline to make a test piece for."};
        const double grow = fit == features::Fit::press ? -gap / 2 : gap;
        const double reach = std::max(grow, 0.0) + FRAME_WALL, width = box->high.x - box->low.x;
        const kernel::Plane place{{index * (width + 2 * reach + 8), box->low.y - box->high.y - 2 * reach - 14, 0}, {1, 0, 0}, {0, 0, 1}};
        const auto opening = kernel::grown(loops->front().outline, middle, grow);
        const auto outside = kernel::grown(loops->front().outline, middle, grow + FRAME_WALL);
        if (!opening || !outside)
            return (opening ? outside : opening).failure();
        shape = tool_of({*outside, {*opening}, place}, up, PIECE_HEIGHT, step.id, "bottom", "top", "outside", "opening");
        left = box->low.x - reach + place.origin.x;
        right = box->high.x + reach + place.origin.x;
        bottom = box->low.y - reach + place.origin.y;
    }
    if (!shape)
        return shape.failure();
    // R-FEAT-025 C3: a tab below the piece with its gap engraved.
    const auto text = features::number_text(gap);
    const double tab = std::max(width_of(text) + 2, 8.0), middle_x = (left + right) / 2;
    Solid piece{shape->shape, shape->faces};
    auto with_tab = joined(piece, tool_of({rectangle(middle_x - tab / 2, bottom - 7, middle_x + tab / 2, bottom + 1), {}, {}}, up, PIECE_HEIGHT,
                                          step.id, "tab", "tab", "tab", ""));
    if (!with_tab)
        return with_tab.failure();
    return engraved(*with_tab, text, middle_x - width_of(text) / 2, bottom - 5.8, step.id);
}

void take_fit(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto *fit_name = text_of(feature.params, "fit");
    if (!fit_name)
        return;
    const auto fit = features::fit_named(*fit_name);
    if (!fit)
        return refuse(step, Error::bad_input, "There is no fit " + *fit_name + ".");
    step.references["fit"] = std::string(features::name(*fit));
    const auto *holds = text_of(feature.params, "holds");
    if (!holds)
        return refuse(step, Error::bad_input, "It names no part that goes in.");
    step.references["holds"] = *holds;
    const core::Part *in = nullptr;
    for (const auto &one : model.parts)
        if (one->id == part)
            in = one.get();
    if (!step.values.contains("gap"))
        step.values["gap"] = features::gap_of(model, in, *fit).value;
    if (features::on_machine(model))
        if (const auto tool = model.machine->values.find("tool"); tool != model.machine->values.end())
            step.values["tool"] = tool->second;
    model_steps::use(step, plan, *holds);
}

void read_socket(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    const auto &params = feature.params;
    const auto face_entry = params.find("face");
    const auto face = core::attach::part_name_from(face_entry == params.end() ? nullptr : &face_entry->second);
    if (!face)
        return refuse(step, Error::bad_input, "It names no face to cut the pocket into.");
    step.references["body"] = face->feature;
    step.picks.push_back({kernel::Part::face, face->path,
                          face->seen ? std::optional<naming::Fingerprint>(*face->seen) : std::nullopt, naming::Takes::plane});
    if (const auto keep = params.find("keepHoles"); keep != params.end())
        if (const auto *on = keep->second.as<bool>(); on && *on)
            step.references["keepHoles"] = "yes";
    if (!text_of(params, "fit"))
        return refuse(step, Error::bad_input, "A socket takes a fit.");
    take_fit(step, feature, model, plan, part);
}

void read_fit_piece(Step &step, const core::Feature &feature, const core::Model &model, const Plan &plan, std::string_view part) {
    if (!text_of(feature.params, "fit"))
        return refuse(step, Error::bad_input, "A test piece takes a fit.");
    take_fit(step, feature, model, plan, part);
}

} // namespace eval::model_fits
