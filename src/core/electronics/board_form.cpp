#include "core/electronics/board_form.h"

#include "core/electronics/jumper.h"
#include "core/electronics/linked.h"
#include "core/artwork/outlines.h"
#include "core/eval/model_steps.h"
#include "core/json_fields.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using kernel::Point2;

/** Holes nearer than this to another or to the outline are cut on their own: a profile may not touch itself. */
constexpr double APART = 0.001;

/**
 * How high the middle of a port is above the face that its part sits on: as the library says it; else half its height where the
 * port is as high as the whole part, such as the shell of a USB-C socket; else nothing.
 */
std::optional<double> port_height(const library::Electronic &part, std::size_t port) {
    const auto &one = part.ports[port];
    if (one.up)
        return one.up;
    return part.height && std::abs(*part.height - one.height) < 0.01 ? std::optional(one.height / 2) : std::nullopt;
}

/** The outline of a round hole or a slot, counter-clockwise, and the names of its pieces. */
Rim rim_of(const FormHole &hole) {
    const auto &core = hole.shape.core;
    const double r = hole.shape.radius;
    if (core.size() < 2)
        return {{kernel::Circle{core.front(), r}}, {hole.name}};
    const auto &a = core.front(), &b = core.back();
    const double length = std::hypot(b.x - a.x, b.y - a.y), ux = (b.x - a.x) / length * r, uy = (b.y - a.y) / length * r;
    const Point2 a_right{a.x + uy, a.y - ux}, b_right{b.x + uy, b.y - ux}, b_left{b.x - uy, b.y + ux}, a_left{a.x - uy, a.y + ux};
    return {{kernel::Line{a_right, b_right}, kernel::Arc{b_right, {b.x + ux, b.y + uy}, b_left}, kernel::Line{b_left, a_left},
             kernel::Arc{a_left, {a.x - ux, a.y - uy}, a_right}},
            {hole.name + "-1", hole.name + "-2", hole.name + "-3", hole.name + "-4"}};
}

} // namespace

/** What stands on the board where `part` lies; its outline and ports move over. */
FormBody body_of(PlacedPart &part, bool warm) {
    return {.part = part.part,
            .name = part.library->name,
            .outline = std::move(part.outline),
            .at = part.spot.at,
            .rotation = part.rotation,
            .top = part.spot.top,
            .height = part.height(),
            .ports = std::move(part.ports),
            .warm = warm};
}

/** The form of a linked board: its holes have the IDs that stay when the file is read again. */
BoardForm form_of(const Linked &link) {
    BoardForm form;
    form.shape = shape_of(link);
    form.thickness = link.thickness;
    for (const auto &hole : link.holes) {
        const bool slot = std::hypot(hole.to.x - hole.at.x, hole.to.y - hole.at.y) > 1e-6;
        form.holes.push_back({hole.id, {slot ? std::vector{hole.at, hole.to} : std::vector{hole.at}, hole.diameter / 2}});
    }
    const bool pads = cuts_pads(link);
    auto placed = placed_parts(link);
    for (std::size_t i = 0; i < placed.size(); ++i) {
        auto &part = placed[i];
        const auto &from = link.parts[i];
        for (std::size_t n = 0; pads && n < part.pads.size(); ++n)
            if (part.pads[n].hole)
                form.holes.push_back({from.pads[n].id, *part.pads[n].hole});
        for (std::size_t n = 0; n < part.holes.size(); ++n)
            form.holes.push_back({from.holes[n].id, part.holes[n]});
        form.bodies.push_back(body_of(part, false));
    }
    return form;
}

features::Region region_of(std::string name, const Rim &outer, const std::vector<Rim> &holes, double z) {
    features::Region region;
    region.name = std::move(name);
    region.profile.outer = outer.line;
    region.profile.plane = {.origin = {0, 0, z}, .x_axis = {1, 0, 0}, .normal = {0, 0, 1}};
    region.pieces.push_back(outer.names);
    for (const auto &hole : holes) {
        region.profile.holes.push_back(hole.line);
        region.pieces.push_back(hole.names);
    }
    return region;
}

std::variant<BoardForm, Refusal> form_of(const Model &model, const Layout &layout) {
    if (layout.board.link)
        return form_of(*layout.board.link);
    auto shape = shape_of(model, layout);
    if (auto *refused = std::get_if<Refusal>(&shape))
        return std::move(*refused);
    BoardForm form;
    form.shape = std::get<BoardShape>(std::move(shape));
    form.thickness = layout.board.thickness;
    for (const auto &hole : layout.board.holes)
        form.holes.push_back({hole.id, {{hole.at}, hole.diameter / 2}});
    for (const auto &ring : rings_of(layout.board))
        form.holes.push_back({ring.id, {{ring.at}, ring.drill / 2}});
    for (auto &part : placed_parts(model, layout)) {
        for (std::size_t i = 0; i < part.ports.size(); ++i) // from the face that the part sits on to the lower face of the board
            if (const auto up = port_height(*part.library->electronic, i))
                part.ports[i].up = part.spot.top ? form.thickness + *up : -*up;
        for (std::size_t i = 0; i < part.pads.size(); ++i)
            if (part.pads[i].hole)
                form.holes.push_back({part.part + "-pad-" + std::to_string(i + 1), *part.pads[i].hole});
        for (std::size_t i = 0; i < part.holes.size(); ++i)
            form.holes.push_back({part.part + "-hole-" + std::to_string(i + 1), part.holes[i]});
        form.bodies.push_back(body_of(part, part.library->electronic->warm));
    }
    return form;
}

std::variant<BoardForm, Refusal> typed_form(double width, double height, double corner, double thickness, const std::vector<BoardHole> &holes) {
    auto shape = rectangle(width, height, corner);
    if (auto *refused = std::get_if<Refusal>(&shape))
        return std::move(*refused);
    BoardForm form;
    form.shape = std::get<BoardShape>(std::move(shape));
    form.thickness = thickness;
    for (const auto &hole : holes)
        form.holes.push_back({hole.id, {{hole.at}, hole.diameter / 2}});
    return form;
}

std::string solid_text(const BoardForm &form) {
    json::Array cut_outs, holes;
    for (const auto &cut : form.shape.cut_outs)
        cut_outs.push_back(rim_json(cut));
    for (const auto &hole : form.holes)
        holes.push_back({json::Object{{"name", {hole.name}}, {"points", points_json(hole.shape.core)}, {"radius", {hole.shape.radius}}}});
    return json::write({json::Object{{"outer", rim_json(form.shape.outer)},
                                     {"cut_outs", {std::move(cut_outs)}},
                                     {"holes", {std::move(holes)}},
                                     {"thickness", {form.thickness}}}});
}

std::optional<BoardForm> form_from(const std::string &text) {
    const auto read = json::parse(text);
    const auto *outer = read ? read->member("outer") : nullptr;
    auto rim = outer ? rim_from(*outer) : std::nullopt;
    if (!rim)
        return std::nullopt;
    BoardForm form;
    form.shape.outer = std::move(*rim);
    form.thickness = number_of(*read, "thickness", BOARD_THICKNESS);
    if (const auto *cut_outs = read->member("cut_outs"); cut_outs && cut_outs->as<json::Array>())
        for (const auto &one : *cut_outs->as<json::Array>()) {
            auto cut = rim_from(one);
            if (!cut)
                return std::nullopt;
            form.shape.cut_outs.push_back(std::move(*cut));
        }
    if (const auto *holes = read->member("holes"); holes && holes->as<json::Array>())
        for (const auto &one : *holes->as<json::Array>()) {
            FormHole hole{text_of(one, "name"), {points_of(one.member("points")), number_of(one, "radius", 0)}};
            if (hole.shape.core.empty() || !(hole.shape.radius > 0))
                return std::nullopt;
            form.holes.push_back(std::move(hole));
        }
    return form;
}

kernel::Result<features::Named> solid_of(const BoardForm &form, std::string_view step) {
    std::vector<Rim> in_profile = form.shape.cut_outs;
    std::vector<const FormHole *> cut_later;
    const auto &outer = form.shape.outer.corners;
    for (std::size_t i = 0; i < form.holes.size(); ++i) {
        const auto &hole = form.holes[i];
        const Flat wider{hole.shape.core, hole.shape.radius + APART};
        const auto touches = [&](const FormHole &other) { return &other != &hole && distance(wider, other.shape) <= 0; };
        const bool free = within(outer, wider) && std::none_of(form.shape.cut_outs.begin(), form.shape.cut_outs.end(), [&](const Rim &cut) {
                              return distance({cut.corners, 0}, wider) <= 0;
                          }) && std::none_of(form.holes.begin(), form.holes.end(), touches);
        if (free)
            in_profile.push_back(rim_of(hole));
        else
            cut_later.push_back(&hole);
    }
    auto board = features::extrude({region_of("board", form.shape.outer, in_profile, 0)}, {.distance = form.thickness}, step);
    if (!board || cut_later.empty())
        return board;
    eval::Solid solid{board->shape, board->faces};
    for (const auto *hole : cut_later) { // one that overlaps another, or stands over the edge
        const auto tool = features::extrude({region_of(hole->name, rim_of(*hole), {}, -1)}, {.distance = form.thickness + 2}, step);
        if (!tool)
            return tool.failure();
        auto cut = eval::model_steps::cut_by(solid, *tool);
        if (cut)
            solid = std::move(*cut);
        else if (within(outer, hole->shape)) // one that lies beside the board has nothing to cut
            return cut.failure();
    }
    return features::Named{solid.shape, solid.faces};
}

kernel::Result<features::Named> block_of(const std::vector<Point2> &outline, double height, std::string_view step) {
    Rim rim;
    for (std::size_t i = 0; i < outline.size(); ++i) {
        rim.line.emplace_back(kernel::Line{outline[i], outline[(i + 1) % outline.size()]});
        rim.names.push_back("side-" + std::to_string(i + 1));
    }
    return features::extrude({region_of("body", rim, {}, 0)}, {.distance = height}, step);
}

} // namespace core::electronics
