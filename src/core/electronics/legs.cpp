#include "core/electronics/legs.h"

#include "core/electronics/netlist.h"
#include "core/electronics/wiring.h"
#include "core/json.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace core::electronics {
namespace {

using kernel::Point2;
using library::Electronic;
using library::Pad;

constexpr double BEND = 0.3;  ///< A stiff leg gives way this far to reach its hole, in mm; our own judgement, as nobody publishes it.
constexpr double REACH = 4;   ///< A leg under the pointer finds a hole within this, so that also the middle gap leads to one.
constexpr double CLOSE = 1e-6;

Point2 plus(Point2 a, Point2 b) { return {a.x + b.x, a.y + b.y}; }
Point2 minus(Point2 a, Point2 b) { return {a.x - b.x, a.y - b.y}; }
double length(Point2 a) { return std::hypot(a.x, a.y); }

Point2 turned(Point2 point, double degrees) { return on_board(Spot{}, degrees, point); }

double full_turn(double degrees) { return std::fmod(std::fmod(degrees, 360) + 360, 360); }

double angle_of(Point2 way) { return std::atan2(way.y, way.x) * 180 / std::numbers::pi; }

std::string counted(std::size_t count, const std::string &part) {
    return count == 1 ? "One leg of " + part : std::to_string(count) + " legs of " + part;
}

std::string holes_text(double holes) { return json::write({std::round(holes * 10) / 10}) + (holes == 1 ? " hole" : " holes"); }

/** Where on the board a group of holes is, as in "both leads are in column 18". */
std::string place_text(const Run &run) {
    if (run.board > 1) {
        auto there = run;
        there.board = 1;
        there.rail = on_its_board(run.rail);
        return place_text(there) + " of board " + std::to_string(run.board);
    }
    if (run.kind == "column")
        return "in column " + std::to_string(run.column);
    if (run.kind == "rail")
        return std::string("in the ") + (run.rail.starts_with("bottom") ? "bottom " : "top ") + (run.rail.ends_with('+') ? "+" : "−") + " rail";
    return run.kind == "strip" ? "on the strip " + run.row : "on the pad " + run.row + std::to_string(run.column);
}

class Fitting {
public:
    Fitting(const Model &model, const Layout &layout, const Holes &holes, std::string part, const Electronic &electronic, const Aim &aim)
        : m_model(model), m_layout(layout), m_holes(holes), m_part(std::move(part)), m_electronic(electronic), m_aim(aim), m_used(taken_holes(layout, m_part)) {
        const auto now = std::ranges::find(layout.placements, m_part, &Placement::part);
        m_now = now == layout.placements.end() ? nullptr : &*now;
    }

    [[nodiscard]] Fit best() const {
        if (m_aim.rotation || m_now || has_bent_leads(m_electronic))
            return at(m_aim.rotation.value_or(m_now ? m_now->rotation : 0));
        auto straight = at(0);
        if (straight.reason.empty())
            return straight;
        auto turned_once = at(90);
        const auto good = [](const Fit &one) { return std::ranges::count(one.legs, std::string(), &Leg::reason); };
        return turned_once.reason.empty() || good(turned_once) > good(straight) ? turned_once : straight;
    }

private:
    /** From the first leg to each one, at a turn. */
    [[nodiscard]] std::vector<Point2> ways(double rotation) const {
        std::vector<Point2> result;
        for (const auto &pad : m_electronic.pads)
            result.push_back(turned(minus(pad.at, m_electronic.pads.front().at), rotation));
        if (m_now && has_bent_leads(m_electronic)) // moved: the leads stay as far apart as they are
            if (const auto *a = m_holes.named(m_now->holes.front().second), *b = m_holes.named(m_now->holes.back().second); a && b && a != b)
                result.back() = turned({length(minus(b->at, a->at)), 0}, rotation);
        return result;
    }

    /** The hole a leg goes into by name or place, noted with it. */
    static Leg reached(const Pad &pad, const Hole *hole, Point2 place) {
        return {.pin = pad.pin, .hole = hole ? hole->name : std::string(), .at = hole ? hole->at : place, .reason = hole ? "" : "off_board"};
    }

    [[nodiscard]] Fit at(double rotation) const {
        Fit result;
        const auto &pads = m_electronic.pads;
        const auto way = ways(rotation);
        const bool lead = has_bent_leads(m_electronic);
        const auto first_place = m_aim.middle ? plus(*m_aim.middle, lead ? Point2{-way.back().x / 2, -way.back().y / 2} : turned(pads.front().at, rotation)) : Point2{};
        const auto *anchor = m_aim.middle ? m_holes.nearest(first_place, REACH) : m_holes.named(m_aim.hole);
        const auto start = anchor ? anchor->at : first_place;
        for (std::size_t i = 0; i < pads.size(); ++i) {
            const auto place = plus(start, way[i]);
            const Hole *hole = nullptr;
            if (i == 0)
                hole = anchor;
            else if (lead && !m_aim.to_hole.empty())
                hole = m_holes.named(m_aim.to_hole);
            else if (anchor)
                hole = m_holes.nearest(place, lead ? PITCH : BEND + CLOSE);
            result.legs.push_back(reached(pads[i], hole, place));
        }
        result.placement = {.part = m_part, .holes = {}, .rotation = full_turn(rotation), .unknown = m_now ? m_now->unknown : json::Object{}, .spot = {}};
        for (const auto &one : result.legs)
            result.placement.holes.emplace_back(one.pin, one.hole);
        judge(result, lead);
        Point2 sum;
        for (std::size_t i = 0; i < pads.size(); ++i)
            sum = plus(sum, lead ? result.legs[i].at : minus(result.legs[i].at, turned(pads[i].at, rotation)));
        result.placement.spot = Spot{.at = {sum.x / double(pads.size()), sum.y / double(pads.size())}, .height = {}};
        return result;
    }

    void judge(Fit &fit, bool lead) const {
        if (!lead && !stands_on_grid(m_electronic)) {
            for (auto &leg : fit.legs)
                leg.reason = "off_grid";
            say(fit, "off_grid", "The legs of " + m_part + " do not match holes that are 2.54 mm apart, so it does not fit this board. Use an adapter board.");
            return;
        }
        if (const auto off = std::ranges::count(fit.legs, std::string("off_board"), &Leg::reason); off > 0)
            say(fit, "off_board", counted(std::size_t(off), m_part) + (off == 1 ? " has" : " have") + " no hole there.");
        if (lead && fit.legs.front().reason.empty() && fit.legs.back().reason.empty()) {
            const auto apart = minus(fit.legs.back().at, fit.legs.front().at);
            fit.span = length(apart) / PITCH;
            if (length(apart) > CLOSE)
                fit.placement.rotation = full_turn(std::round(angle_of(apart) * 1000) / 1000);
        }
        if (m_layout.boards > 1 && std::ranges::any_of(fit.legs, [&](const Leg &leg) { return !leg.hole.empty() && board_of(leg.hole) != board_of(fit.legs.front().hole); })) {
            fit.legs.back().reason = "off_board";
            say(fit, "off_board", m_part + " would stand on two boards, which are only drawn close together. Put it on one of them.");
        }
        used(fit);
        joined(fit, lead);
        if (!fit.span || !fit.reason.empty())
            return;
        const double shortest = m_electronic.leads->shortest / PITCH, longest = m_electronic.leads->longest / PITCH;
        if (*fit.span >= shortest - 0.05 && *fit.span <= longest + 0.05)
            return;
        fit.legs.back().reason = "lead_span";
        say(fit, "lead_span", "The leads of " + m_part + " reach over " + holes_text(shortest).substr(0, holes_text(shortest).find(' ')) + " to " + holes_text(longest) +
                                  ", and these are " + holes_text(*fit.span) + " apart.");
    }

    void used(Fit &fit) const {
        std::size_t count = 0;
        std::string first;
        for (auto &leg : fit.legs)
            if (const auto found = m_used.find(leg.hole); leg.reason.empty() && found != m_used.end()) {
                leg.reason = "hole_used";
                if (++count == 1)
                    first = "the hole " + leg.hole + " has " + found->second + " in it";
            }
        if (count == 0)
            return;
        first.front() = 'T';
        say(fit, "hole_used", count == 1 ? first + " already." : std::to_string(count) + " of the holes are taken already. " + first + ".");
    }

    /** Finds legs that the board would join with one another. */
    void joined(Fit &fit, bool lead) const {
        std::map<std::size_t, std::vector<Leg *>> by_group;
        for (auto &leg : fit.legs)
            if (const auto *hole = m_holes.named(leg.hole))
                by_group[hole->group].push_back(&leg);
        const bool chip = has_gap(m_layout.type) && two_rows(m_electronic);
        for (const auto &[group, legs] : by_group) {
            if (legs.size() < 2 || (!lead && same(legs)))
                continue;
            const auto &run = m_holes.joined[group].runs.front();
            const bool halves = chip && run.kind == "column";
            const std::string reason = halves ? "not_straddling" : "shorted";
            for (auto *leg : legs)
                if (leg->reason.empty())
                    leg->reason = reason;
            if (halves)
                say(fit, reason, "Both rows of legs of " + m_part + " are on the same side of the middle gap, so the board joins them in pairs. Put it across the gap.");
            else if (m_electronic.pads.size() == 2)
                say(fit, reason, "Both leads of " + m_part + " are " + place_text(run) + ", so it does nothing.");
            else
                say(fit, reason, "The legs " + legs[0]->pin + " and " + legs[1]->pin + " of " + m_part + " are both " + place_text(run) + ", so the board joins them.");
        }
    }

    /** Whether legs may be joined, as they are one pin or on one net. */
    [[nodiscard]] bool same(const std::vector<Leg *> &legs) const {
        std::set<std::string> pins, nets;
        for (const auto *leg : legs) {
            pins.insert(leg->pin);
            const auto *net = net_of(*m_model.netlist, m_part + "." + leg->pin);
            nets.insert(net ? net->id : std::string());
        }
        return pins.size() == 1 || (nets.size() == 1 && !nets.begin()->empty());
    }

    /** The first thing that is wrong is what the member reads. */
    static void say(Fit &fit, const std::string &reason, std::string text) {
        if (!fit.reason.empty())
            return;
        fit.reason = reason;
        fit.text = std::move(text);
    }

    const Model &m_model;
    const Layout &m_layout;
    const Holes &m_holes;
    std::string m_part;
    const Electronic &m_electronic;
    const Aim &m_aim;
    const Placement *m_now = nullptr; ///< Where it is already.
    std::map<std::string, std::string, std::less<>> m_used; ///< What is in the holes already.
};

/** The library part of a part of the circuit. */
std::shared_ptr<const library::Part> library_of(const Model &model, const std::string &designator) {
    const auto *listed = model.netlist ? part_named(*model.netlist, designator) : nullptr;
    return listed ? electronic_part(model, listed->library) : nullptr;
}

/** The two holes of a part whose leads bend; nothing for other parts. */
std::optional<std::pair<Point2, Point2>> lead_holes(const Model &model, const Holes &holes, const Placement &placement) {
    const auto part = library_of(model, placement.part);
    if (!part || !has_bent_leads(*part->electronic) || placement.holes.size() != 2)
        return std::nullopt;
    const auto *a = holes.named(placement.holes.front().second), *b = holes.named(placement.holes.back().second);
    return a && b ? std::optional(std::pair{a->at, b->at}) : std::nullopt;
}

} // namespace

bool has_bent_leads(const Electronic &part) { return part.leads.has_value() && part.pads.size() == 2; }

bool stands_on_grid(const Electronic &part) {
    const auto off = [](double way) { return std::abs(way - (std::round(way / PITCH) * PITCH)); };
    return std::ranges::all_of(part.pads, [&](const Pad &pad) {
        const auto from_first = minus(pad.at, part.pads.front().at);
        return pad.hole_width > 0 && std::hypot(off(from_first.x), off(from_first.y)) <= BEND;
    });
}

bool two_rows(const Electronic &part) {
    const auto spread = [&](double Point2::*axis) {
        const auto [least, most] = std::ranges::minmax(part.pads, {}, [&](const Pad &pad) { return pad.at.*axis; });
        return most.at.*axis - least.at.*axis > PITCH / 2;
    };
    return part.pads.size() > 2 && spread(&Point2::x) && spread(&Point2::y);
}

std::optional<Fit> fit(const Model &model, const Layout &layout, const std::string &designator, const Aim &aim) {
    const auto part = library_of(model, designator);
    if (!part || part->electronic->pads.empty())
        return std::nullopt;
    const auto holes = holes_of(layout);
    return Fitting(model, layout, holes, designator, *part->electronic, aim).best();
}

std::optional<double> span_of(const Model &model, const Holes &holes, const Placement &placement) {
    const auto two = lead_holes(model, holes, placement);
    return two ? std::optional(length(minus(two->second, two->first)) / PITCH) : std::nullopt;
}

std::vector<std::optional<Point2>> pad_holes(const Electronic &part, const Holes &holes, const Placement &placement) {
    std::vector<std::optional<Point2>> result(part.pads.size());
    for (const auto &[pin, name] : placement.holes) {
        const auto *hole = holes.named(name);
        for (std::size_t i = 0; hole && i < result.size(); ++i)
            if (!result[i] && part.pads[i].pin == pin) { // two pads of one pin take its holes in turn
                result[i] = hole->at;
                break;
            }
    }
    return result;
}

Placement with_spot(const Model &model, const Holes &holes, Placement placement) {
    if (const auto two = lead_holes(model, holes, placement)) {
        placement.rotation = full_turn(angle_of(minus(two->second, two->first)));
        placement.spot = Spot{.at = {(two->first.x + two->second.x) / 2, (two->first.y + two->second.y) / 2}, .height = {}};
        return placement;
    }
    placement.spot = Spot{};
    const auto part = library_of(model, placement.part);
    if (!part)
        return placement;
    const auto at = pad_holes(*part->electronic, holes, placement);
    Point2 sum;
    int count = 0;
    for (std::size_t i = 0; i < at.size(); ++i)
        if (at[i]) {
            sum = plus(sum, minus(*at[i], turned(part->electronic->pads[i].at, placement.rotation)));
            ++count;
        }
    if (count > 0)
        placement.spot->at = {sum.x / count, sum.y / count};
    return placement;
}

} // namespace core::electronics
