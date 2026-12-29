#include "core/electronics/placed.h"

#include "core/electronics/netlist.h"

#include <algorithm>
#include <cmath>
#include <list>
#include <memory>
#include <mutex>
#include <numbers>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;

/** A connector dropped nearer than this to the outline sits on it (R-ELEC-008 C6). */
constexpr double AT_EDGE = 3;

double radians(double degrees) { return degrees * std::numbers::pi / 180; }

/** Turned as the footprint is, without a shift. */
Point2 turned(bool top, double rotation, Point2 way) {
    const double x = top ? way.x : -way.x;
    if (rotation == 0)
        return {x, way.y};
    const double c = std::cos(radians(rotation)), s = std::sin(radians(rotation));
    return {x * c - way.y * s, x * s + way.y * c};
}

/** The middle line, or the corners, of a flat shape of a pad about its middle; `radius` is what is round of it. */
Flat flat_of(const std::string &shape, double width, double height) {
    const double x = width / 2, y = height / 2;
    if (shape == "rect")
        return {{{-x, -y}, {x, -y}, {x, y}, {-x, y}}, 0};
    const double radius = std::min(x, y);
    if (std::abs(x - y) < 1e-9)
        return {{{0, 0}}, radius};
    return {{{-(x - radius), -(y - radius)}, {x - radius, y - radius}}, radius};
}

Flat placed_flat(const Spot &spot, double rotation, Flat flat, Point2 at) {
    for (auto &point : flat.core)
        point = on_board(spot, rotation, {point.x + at.x, point.y + at.y});
    return flat;
}

std::vector<Point2> placed_points(const Spot &spot, double rotation, std::vector<Point2> points) {
    for (auto &point : points)
        point = on_board(spot, rotation, point);
    return points;
}

/** A kept file that was read, for as long as a project has it. */
struct Read {
    std::weak_ptr<const std::string> text;
    std::shared_ptr<const library::Part> part;
};

/** Reads the copy of a project once: a board asks for its parts again after every change. */
std::shared_ptr<const library::Part> read_once(const std::shared_ptr<const std::string> &text) {
    static std::mutex lock;
    static std::list<Read> all;
    const std::scoped_lock hold(lock);
    std::erase_if(all, [](const Read &one) { return one.text.expired(); });
    for (const auto &one : all)
        if (one.text.lock() == text)
            return one.part;
    auto read = library::read_part(*text, library::Origin::project);
    auto part = std::holds_alternative<library::Part>(read) ? std::make_shared<const library::Part>(std::get<library::Part>(std::move(read))) : nullptr;
    all.push_back({text, part});
    return part;
}

} // namespace

Point2 on_board(const Spot &spot, double rotation, Point2 point) {
    const auto way = turned(spot.top, rotation, point);
    return {spot.at.x + way.x, spot.at.y + way.y};
}

std::shared_ptr<const library::Part> electronic_part(const Model &model, const std::string &id) {
    if (const auto kept = model.library.find(id); kept != model.library.end() && kept->second)
        if (auto part = read_once(kept->second); part && part->electronic)
            return part;
    const auto *built_in = library::find_part(library::builtin_library(), id);
    return built_in && built_in->electronic ? std::shared_ptr<const library::Part>(std::shared_ptr<void>(), built_in) : nullptr;
}

std::optional<PlacedPart> placed_part(const Model &model, const Placement &placement) {
    const auto *listed = model.netlist ? part_named(*model.netlist, placement.part) : nullptr;
    if (!listed || !placement.spot)
        return std::nullopt;
    PlacedPart result;
    result.library = electronic_part(model, listed->library);
    if (!result.library)
        return std::nullopt;
    result.part = placement.part;
    result.spot = *placement.spot;
    result.rotation = placement.rotation;
    const auto &from = *result.library->electronic;
    const auto &spot = result.spot;
    const double rotation = result.rotation;
    for (const auto &pad : from.pads) {
        const auto *net = net_of(*model.netlist, placement.part + "." + pad.pin);
        PlacedPad made{.pin = pad.pin,
                       .net = net ? net->id : std::string(),
                       .copper = placed_flat(spot, rotation, flat_of(pad.shape, pad.width, pad.height), pad.at),
                       .hole = std::nullopt,
                       .top = spot.top};
        if (pad.hole_width > 0)
            made.hole = placed_flat(spot, rotation, flat_of("oval", pad.hole_width, pad.hole_height), pad.at);
        result.pads.push_back(std::move(made));
    }
    for (const auto &hole : from.holes)
        result.holes.push_back({{on_board(spot, rotation, hole.at)}, hole.size / 2});
    result.outline = placed_points(spot, rotation, from.outline);
    for (const auto &mark : from.marks)
        result.marks.push_back(placed_points(spot, rotation, mark));
    for (const auto &port : from.ports)
        result.ports.push_back({port.name, on_board(spot, rotation, port.at), turned(spot.top, rotation, port.direction), port.width, port.height});
    return result;
}

std::vector<PlacedPart> placed_parts(const Model &model, const Layout &layout) {
    std::vector<PlacedPart> parts;
    for (const auto &placement : layout.placements)
        if (auto part = placed_part(model, placement))
            parts.push_back(std::move(*part));
    return parts;
}

bool snap_to_edge(const library::Electronic &part, const std::vector<Point2> &outline, Spot &spot, double &rotation) {
    if (!part.at_edge || part.ports.empty())
        return false;
    const auto edge = nearest_edge(outline, spot.at);
    if (!edge || edge->distance > AT_EDGE)
        return false;
    const auto &port = part.ports.front();
    const auto way = turned(spot.top, 0, port.direction);
    const double by = (std::atan2(edge->out.y, edge->out.x) - std::atan2(way.y, way.x)) * 180 / std::numbers::pi;
    rotation = std::fmod(std::round(by * 1e6) / 1e6 + 720, 360);
    const auto opening = turned(spot.top, rotation, port.at);
    // The opening goes to the outline along the way out; along the outline the part stays where it was dropped.
    const double short_of = (edge->at.x - spot.at.x - opening.x) * edge->out.x + (edge->at.y - spot.at.y - opening.y) * edge->out.y;
    spot.at = {spot.at.x + edge->out.x * short_of, spot.at.y + edge->out.y * short_of};
    return true;
}

} // namespace core::electronics
