#include "core/electronics/enclosure.h"

#include "core/artwork/outlines.h"
#include "core/electronics/settings.h"
#include "core/eval/model_steps.h"
#include "core/features/fits.h"
#include "core/features/hole_sizes.h"
#include "core/kernel/grown.h"
#include "core/stock/library.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using features::joint::Piece;
using kernel::Point2;
using kernel::Vec3;

constexpr double NEARLY = 1e-6;
constexpr double FLOOR = 1;             ///< What stays under a hole that goes on into the floor.
constexpr double RIDGE = 10;            ///< How long a ridge of a lid that snaps on is.
constexpr double REACH = 0.4, LEAST_REACH = 0.15; ///< How far a ridge goes into the wall.
constexpr double LID_SCREW = 10;        ///< How deep the hole for a screw of the lid is.
constexpr double LID_WALL = 1.5;        ///< The least around such a hole.
constexpr double LONGEST_SLOT = 30;     ///< A longer slot gets a bar across it.

/** Pieces that stand upright. */
Piece round_piece(std::string part, const Point2 &at, double from, double to, double size) {
    return {.part = std::move(part), .from = {at.x, at.y, from}, .to = {at.x, at.y, to}, .u = {1, 0, 0}, .v = {0, 1, 0}, .wide = size, .high = size, .round = true};
}
Piece block(std::string part, const Point2 &at, double from, double to, double wide, double high) {
    return {.part = std::move(part), .from = {at.x, at.y, from}, .to = {at.x, at.y, to}, .u = {1, 0, 0}, .v = {0, 1, 0}, .wide = wide, .high = high};
}

/** The points of the outline that reach furthest to each corner, and the ways there. */
struct Corner {
    Point2 at, way;
};
std::array<Corner, 4> corners_of(const Carrier &carrier) {
    std::array<Corner, 4> all{{{{}, {-1, -1}}, {{}, {1, -1}}, {{}, {1, 1}}, {{}, {-1, 1}}}};
    for (auto &[at, way] : all)
        at = *std::ranges::max_element(carrier.shape.outer.corners, {}, [&](const Point2 &one) { return one.x * way.x + one.y * way.y; });
    return all;
}

/** The standoffs or corner supports (C5). */
std::optional<Refusal> stand(Enclosure &all) {
    const auto &[carrier, settings] = std::tie(all.carrier, all.settings);
    const auto chosen = settings.size.empty() ? std::nullopt : fixing_named(settings.size);
    if (!settings.size.empty() && !chosen)
        return Refusal{"There is no screw " + settings.size + "."};
    for (std::size_t i = 0; i < carrier.holes.size(); ++i) {
        const auto &hole = carrier.holes[i];
        const double size = 2 * hole.radius;
        if (chosen && !passes(*chosen, size))
            return Refusal{"An " + chosen->size + " screw does not go through a hole of " + carrier.name + ". Choose a smaller one."};
        const auto fixing = chosen ? chosen : fixing_for(size);
        const auto number = std::to_string(i + 1);
        all.base.add.push_back(round_piece("stand-" + number, hole.core.front(), all.floor() - settings.wall, 0, fixing ? fixing->outside : size + 2));
        if (!fixing)
            continue;
        const double deep = settings.inserts ? std::max(all.standoff, std::min(fixing->insert_length, all.standoff + settings.wall - FLOOR)) : all.standoff;
        all.base.cut.push_back(round_piece("bore-" + number, hole.core.front(), -deep, 0, settings.inserts ? fixing->insert : fixing->pilot));
        if (!has(all.screws, fixing->size))
            all.screws.push_back(fixing->size);
    }
    if (all.corners()) {
        const double over = std::min(all.clearance, settings.wall), middle = (SUPPORT - over) / 2 - over; // from the corner inward
        int number = 0;
        for (const auto &[at, way] : corners_of(carrier))
            all.base.add.push_back(block("stand-" + std::to_string(++number), {at.x - way.x * middle, at.y - way.y * middle}, all.floor() - settings.wall, 0, SUPPORT + over, SUPPORT + over));
    }
    return std::nullopt;
}

/** The openings for ports, with their notches (R-ELEC-027 C1, C3, C4, C6). */
void open_ports(Enclosure &all) {
    const auto &settings = all.settings;
    for (const auto &port : all.carrier.ports) {
        CasePort made;
        const auto facing = facing_of(all.carrier, port, all.clearance);
        made.on = !has(settings.off, port.id);
        made.notch = has(settings.notches, port.id);
        if (facing) {
            made.facing = *facing;
            made.state = state_of(port, facing->gap);
        }
        all.ports.push_back(made);
        if (made.state != CasePort::State::opening || !made.on)
            continue;
        const auto &[gap, lean] = made.facing;
        const double high = port.height + 2 * PORT_ROOM, up = *port.up;
        const auto reach = [&](double inside, double width) { // a wall that runs across at an angle is met earlier on one side
            const double slant = width / 2 * std::sqrt(std::max(0.0, 1 - lean * lean)) / lean;
            return std::pair{gap - inside - slant, gap + settings.wall / lean + 1 + slant};
        };
        const double lid_from = all.top() - (settings.snap ? LIP_DEEP : 0) + NEARLY, in_base = 0.5, in_lid = settings.snap ? LIP_THICK + all.slip + 0.5 : 0.5;
        const auto cut = [&](CasePieces &half, double inside) {
            const auto [from, to] = reach(inside, port.width + 2 * PORT_ROOM);
            half.cut.push_back(port_piece(port, from, to));
        };
        cut(all.base, in_base);
        if (up + high / 2 > lid_from)
            cut(all.lid, in_lid);
        if (!made.notch)
            continue;
        const auto scoop = [&](CasePieces &half, double inside) {
            const auto [from, to] = reach(inside, 2 * NOTCH);
            half.notches.push_back(notch_piece(port, from, to));
        };
        scoop(all.base, in_base);
        if (up >= 0 && up + NOTCH > lid_from)
            scoop(all.lid, in_lid);
    }
}

/** A straight side of the outline. */
struct Side {
    Point2 from, along, out;
    double length = 0;
};
std::vector<Side> sides_of(const Carrier &carrier) {
    std::vector<Side> sides;
    const double turn = artwork::area_of(carrier.shape.outer.line) < 0 ? -1 : 1;
    for (const auto &curve : carrier.shape.outer.line)
        if (const auto *line = std::get_if<kernel::Line>(&curve)) {
            const double x = line->to.x - line->from.x, y = line->to.y - line->from.y, length = std::hypot(x, y);
            if (length > RIDGE + 2)
                sides.push_back({line->from, {x / length, y / length}, {turn * y / length, -turn * x / length}, length});
        }
    std::ranges::stable_sort(sides, [](const Side &a, const Side &b) { return a.length > b.length + NEARLY; });
    return sides;
}

/** Where along a side a ridge goes: its middle, or beside it where an opening is as high as the ridge. */
double free_place(const Enclosure &all, const Side &side) {
    const auto lost = [&](double along) {
        for (std::size_t i = 0; i < all.ports.size(); ++i) {
            const auto &port = all.carrier.ports[i];
            const double away = (port.at.x - side.from.x) * side.along.x + (port.at.y - side.from.y) * side.along.y - along;
            if (all.ports[i].state == CasePort::State::opening && all.ports[i].on && port.out.x * side.out.x + port.out.y * side.out.y > 0.5 &&
                *port.up + std::max(port.height / 2 + PORT_ROOM, all.ports[i].notch ? NOTCH : 0.0) > all.top() - LIP_DEEP &&
                std::abs(away) < (std::max(port.width + 2 * PORT_ROOM, all.ports[i].notch ? 2 * NOTCH : 0.0) + RIDGE) / 2 + 1)
                return true;
        }
        return false;
    };
    for (const double part : {0.5, 0.25, 0.75})
        if (const double along = side.length * part; along > RIDGE / 2 + 1 && side.length - along > RIDGE / 2 + 1 && !lost(along))
            return along;
    return side.length / 2;
}

/** Ridges on the lip of the lid and the grooves for them in the walls (C6). */
std::optional<Refusal> snap_on(Enclosure &all) {
    const double reach = std::min({REACH, all.settings.wall / 4, LIP_DEEP / 2 - 0.05 - all.slip});
    const auto sides = sides_of(all.carrier);
    if (sides.size() < 2 || reach < LEAST_REACH)
        return Refusal{sides.size() < 2 ? "A lid that snaps on needs two straight sides of at least 12 mm. Choose Screws for the lid."
                                        : "The gap of this printer is too wide for a lid that snaps on. Choose Screws for the lid."};
    const double z = all.top() - LIP_DEEP / 2, apart = all.clearance - all.slip;
    for (std::size_t i = 0; i < std::min<std::size_t>(sides.size(), 4); ++i) {
        const auto &side = sides[i];
        const double along = free_place(all, side), half = std::sqrt(0.5);
        const Vec3 middle{side.from.x + side.along.x * along + side.out.x * apart, side.from.y + side.along.y * along + side.out.y * apart, z};
        const auto bar = [&](std::string part, double size, double length) {
            const double by = length / 2;
            return Piece{.part = std::move(part),
                         .from = {middle.x - side.along.x * by, middle.y - side.along.y * by, z},
                         .to = {middle.x + side.along.x * by, middle.y + side.along.y * by, z},
                         .u = {side.out.x * half, side.out.y * half, half},
                         .v = {-side.out.x * half, -side.out.y * half, half},
                         .wide = size / half,
                         .high = size / half};
        };
        const auto number = std::to_string(i + 1);
        all.lid.add.push_back(bar("ridge-" + number, all.slip + reach, RIDGE));
        all.base.cut.push_back(bar("groove-" + number, all.slip + reach + 0.1, RIDGE + 0.4));
    }
    return std::nullopt;
}

/** Four screws through the lid into posts outside the corners of the board (C6). */
std::optional<Refusal> screw_on(Enclosure &all) {
    const auto fixing = fixing_named(all.settings.size.empty() ? "M3" : all.settings.size);
    const auto *through = fixing ? features::matching_size(fixing->size, false) : nullptr;
    if (!through)
        return Refusal{"There is no screw " + all.settings.size + "."};
    const double hole = all.settings.inserts ? fixing->insert : fixing->pilot, radius = hole / 2 + std::max(all.settings.wall, LID_WALL);
    const double top = all.top(), bottom = all.floor() - all.settings.wall, deep = std::min(LID_SCREW, top - bottom - FLOOR);
    int number = 0;
    for (const auto &[at, way] : corners_of(all.carrier)) {
        const double by = (all.clearance + radius) * std::sqrt(0.5);
        const Point2 middle{at.x + way.x * by, at.y + way.y * by};
        const auto called = std::to_string(++number);
        all.base.add.push_back(round_piece("post-" + called, middle, bottom, top, 2 * radius));
        all.base.cut.push_back(round_piece("lid-bore-" + called, middle, top - deep, top, hole));
        all.lid.add.push_back(round_piece("post-" + called, middle, top, top + all.settings.wall, 2 * radius));
        all.lid.cut.push_back(round_piece("lid-hole-" + called, middle, top - 1, top + all.settings.wall + 1, through->clearance));
    }
    return std::nullopt;
}

Point2 middle_of(const Carrier &carrier) { return artwork::box_of(carrier.shape.outer.line).middle(); }

/** A corner to corner square or rectangle around a point. */
Flat rectangle_at(const Point2 &at, double wide, double high) {
    return {{{at.x - wide / 2, at.y - high / 2}, {at.x + wide / 2, at.y - high / 2}, {at.x + wide / 2, at.y + high / 2}, {at.x - wide / 2, at.y + high / 2}}, 0};
}

/** A slot through the lid. */
Piece slot(const Enclosure &all, std::string part, const Point2 &at, double wide, double high) {
    return block(std::move(part), at, all.top() - LIP_DEEP - 0.5, all.top() + all.settings.wall + 1, wide, high);
}

/** A round grille and four holes for the screws of a fan (C7). */
std::optional<Refusal> blow(Enclosure &all) {
    const int size = all.settings.fan;
    if (size == 0)
        return std::nullopt;
    if (size != 30 && size != 40)
        return Refusal{"A fan is 30 or 40 mm wide."};
    const auto at = middle_of(all.carrier);
    if (!within(all.carrier.shape.outer.corners, rectangle_at(at, size, size)))
        return Refusal{"The lid is too small for a " + std::to_string(size) + " mm fan."};
    const double round = size / 2.0 - 1, apart = (size == 30 ? 24 : 32) / 2.0;
    int number = 0;
    for (double y = -std::floor((round - VENT / 2) / (2 * VENT)) * 2 * VENT; y < round - VENT / 2; y += 2 * VENT) {
        const double half = std::sqrt(round * round - std::pow(std::abs(y) + VENT / 2, 2));
        if (half > VENT / 2)
            all.lid.cut.push_back(slot(all, "grille-" + std::to_string(++number), {at.x, at.y + y}, 2 * half, VENT));
    }
    const double hole = features::matching_size("M3", false)->clearance;
    number = 0;
    for (const auto &[x, y] : {std::pair{-1, -1}, {1, -1}, {1, 1}, {-1, 1}})
        all.lid.cut.push_back(round_piece("fan-hole-" + std::to_string(++number), {at.x + x * apart, at.y + y * apart}, all.top() - LIP_DEEP - 0.5, all.top() + all.settings.wall + 1, hole));
    return std::nullopt;
}

/** Slots over the parts that get warm, beside a fan (R-ELEC-027 C7). */
void vent(Enclosure &all) {
    if (!all.settings.vents)
        return;
    const auto fan = rectangle_at(middle_of(all.carrier), all.settings.fan, all.settings.fan);
    for (const auto &body : all.carrier.bodies) {
        if (!body.warm || !body.top || body.outline.empty())
            continue;
        artwork::Box box;
        for (const auto &point : body.outline)
            box.add(point);
        const double wide = box.width() - 2, high = box.height() - 2;
        const bool across = wide >= high; // the slots run the shorter way
        const double row = across ? wide : high, long_way = across ? high : wide;
        const int slots = static_cast<int>(std::floor((row + VENT + NEARLY) / (2 * VENT)));
        const int parts = static_cast<int>(std::ceil((long_way - NEARLY) / LONGEST_SLOT));
        for (int i = 0; i < slots; ++i)
            for (int k = 0; k < parts; ++k) {
                const double length = (long_way - (parts - 1) * VENT) / parts;
                const double a = (i - (slots - 1) / 2.0) * 2 * VENT, b = (k - (parts - 1) / 2.0) * (length + VENT);
                const Point2 at{box.middle().x + (across ? a : b), box.middle().y + (across ? b : a)};
                const auto hole = rectangle_at(at, across ? VENT : length, across ? length : VENT);
                if (length < VENT || !within(all.carrier.shape.outer.corners, hole) || (all.settings.fan && distance(fan, hole) < 1))
                    continue;
                all.lid.cut.push_back(slot(all, "vent-" + body.id + "-" + std::to_string(i + 1) + (parts > 1 ? "-" + std::to_string(k + 1) : ""), at, across ? VENT : length, across ? length : VENT));
                ++all.vent_slots;
            }
    }
}

} // namespace

bool Enclosure::warm() const {
    return std::ranges::any_of(carrier.bodies, [](const CarrierBody &one) { return one.warm && one.top; });
}

CaseSettings case_settings(const json::Object &params) {
    CaseSettings settings;
    const auto text = [&](const char *name) {
        const auto *found = eval::model_steps::text_of(params, name);
        return found ? *found : std::string();
    };
    settings.board = text("board");
    settings.wall = number(params, "wall", CASE_WALL);
    settings.standoff = number(params, "standoff", STANDOFF);
    if (params.contains("clearance"))
        settings.clearance = number(params, "clearance", CASE_CLEARANCE);
    settings.size = text("size");
    settings.inserts = text("fixing") != "screw";
    settings.snap = text("lid") != "screws";
    settings.fan = static_cast<int>(number(params, "fan", 0));
    settings.off = names(params, "off");
    settings.notches = names(params, "notches");
    if (const auto found = params.find("vents"); found != params.end() && found->second.as<bool>())
        settings.vents = *found->second.as<bool>();
    return settings;
}

std::variant<Enclosure, Refusal> enclosure_of(const Model &model, const Feature &feature) {
    Enclosure all;
    all.feature = feature.id;
    all.name = feature.name;
    all.settings = case_settings(feature.params);
    auto carrier = carrier_of(model, all.settings.board);
    if (auto *refused = std::get_if<Refusal>(&carrier))
        return std::move(*refused);
    all.carrier = std::get<Carrier>(std::move(carrier));
    all.clearance = all.settings.clearance.value_or(all.carrier.plate ? 0 : CASE_CLEARANCE);
    all.standoff = std::max(all.settings.standoff, all.carrier.below);
    all.slip = features::gap_of(model, nullptr, features::Fit::slip).value;
    all.least_wall = 2 * features::printer_value(model, "nozzle", 0.4);
    if (all.settings.wall < all.least_wall - NEARLY)
        return Refusal{WALL_TOO_THIN + stock::length_text(all.least_wall, model.units) + "."};
    if (all.clearance < 0 || all.settings.standoff < 1)
        return Refusal{"The clearance of an enclosure is 0 or more, and its standoffs are at least 1 mm high."};
    if (auto refused = stand(all))
        return *refused;
    open_ports(all);
    if (auto refused = all.settings.snap ? snap_on(all) : screw_on(all))
        return *refused;
    if (auto refused = blow(all))
        return *refused;
    vent(all);
    return all;
}

kernel::Result<Rim> grown_rim(const Rim &rim, double distance, const std::string &before) {
    auto made = kernel::grown(rim.line, distance);
    if (!made)
        return made.failure();
    Rim result{std::move(made->line), {}};
    std::set<std::string> taken;
    for (const auto &[piece, corner] : made->from) {
        const auto base = before + (piece < rim.names.size() ? rim.names[piece] : "side") + (corner ? "-corner" : "");
        auto name = base;
        for (int number = 2; !taken.insert(name).second; ++number)
            name = base + "-" + std::to_string(number);
        result.names.push_back(std::move(name));
    }
    result.corners = artwork::points_of(result.line);
    return result;
}

} // namespace core::electronics
