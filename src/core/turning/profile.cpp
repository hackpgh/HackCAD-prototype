#include "core/turning/profile.h"

#include "core/sketch/measure.h"
#include "core/sketch/regions.h"
#include "core/sketch/spline.h"
#include "core/stock/library.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace turning {
namespace {

using sketch::Curve;
using sketch::Kind;
using sketch::Sketch;
using sketch::Vec;

constexpr double SAME = 1e-3; // mm: far below what a lathe can do

/** An entity of the outline with its curves; a spline has several. */
struct Drawn {
    const sketch::Entity *entity;
    std::vector<Curve> curves;
    double least = 0, most = 0; ///< Its x.
};

std::vector<Drawn> drawn(const Sketch &sketch) {
    std::vector<Drawn> all;
    for (const auto *entity : outline(sketch)) {
        Drawn one{entity, sketch::curves_of(sketch, *entity)};
        for (const auto &curve : one.curves) {
            const auto [least, most] = reach(curve);
            const bool first = &curve == &one.curves.front();
            one.least = first ? least : std::min(one.least, least);
            one.most = first ? most : std::max(one.most, most);
        }
        all.push_back(std::move(one));
    }
    return all;
}

/** The entities around the regions that hang together with the centre line: what is turned. */
std::set<std::string> turned(const sketch::Regions &regions) {
    std::set<std::string> reached{CENTRE_LINE};
    for (bool more = true; more;) {
        more = false;
        for (const auto &region : regions.list) {
            const auto known = [&](const std::string &id) { return reached.contains(id); };
            if (std::ranges::any_of(region.entities, known) && !std::ranges::all_of(region.entities, known)) {
                reached.insert(region.entities.begin(), region.entities.end());
                more = true;
            }
        }
    }
    return reached;
}

/** The ends of the curves that touch nothing else. */
std::vector<Vec> loose_ends(const std::vector<Drawn> &all, const Curve &axis) {
    std::vector<Vec> loose;
    const auto touches = [](const Curve &curve, Vec at) { return sketch::length(curve.at(curve.nearest(at)) - at) < SAME; };
    for (const auto &one : all)
        for (std::size_t i = 0; i < one.curves.size(); ++i) {
            const auto &curve = one.curves[i];
            if (curve.closed())
                continue;
            for (const auto at : {curve.at(curve.from), curve.at(curve.to)}) {
                bool held = touches(axis, at);
                for (const auto &other : all)
                    for (std::size_t k = 0; k < other.curves.size(); ++k)
                        held = held || ((&other != &one || k != i) && touches(other.curves[k], at));
                if (!held)
                    loose.push_back(at);
            }
        }
    return loose;
}

} // namespace

sketch::Entity centre_line(double length) {
    return {.id = CENTRE_LINE, .kind = Kind::line, .numbers = {0, 0, 0, -length}, .reference = true};
}

bool has_centre_line(const Sketch &sketch) {
    const auto *line = sketch.find(CENTRE_LINE);
    return line && line->kind == Kind::line && line->reference && !line->construction;
}

std::vector<const sketch::Entity *> outline(const Sketch &sketch) {
    std::vector<const sketch::Entity *> all;
    for (const auto &entity : sketch.entities)
        if (entity.kind != Kind::point && !entity.construction && entity.id != CENTRE_LINE)
            all.push_back(&entity);
    return all;
}

std::pair<double, double> reach(const Curve &curve) {
    std::vector<double> places{curve.at(curve.from).x, curve.at(curve.to).x};
    if (curve.cubic)
        for (const auto &corner : curve.corners(curve.from, curve.to))
            places.push_back(corner.x);
    if (curve.round()) {
        const double turn = std::atan2(curve.across.x, curve.along.x);
        for (const double angle : {turn, turn + std::numbers::pi})
            if (const double t = curve.within(angle); t >= curve.from && t <= curve.to)
                places.push_back(curve.at(t).x);
    }
    const auto [least, most] = std::ranges::minmax(places);
    return {least, most};
}

// trace: R-WOOD-013.C5, C6
std::vector<Fault> faults(const Sketch &sketch, const Room &room, std::optional<double> square) {
    std::vector<Fault> found;
    const auto all = drawn(sketch);
    const auto text = [&](double size) { return ::stock::length_text(size, room.units); };

    Fault thick{.kind = "thick", .says = "The blank is " + text(room.side)};
    for (const auto &one : all)
        if (std::max(-one.least, one.most) > room.side / 2 + SAME)
            thick.entities.push_back(one.entity->id);
    for (const auto &rule : sketch.constraints)
        if (rule.type == "turning_diameter" && rule.value && *rule.value > room.side + 2 * SAME)
            thick.rules.push_back(rule.id);
    if (!thick.entities.empty() || !thick.rules.empty())
        found.push_back(std::move(thick));

    double left = 0, right = 0;
    for (const auto &one : all) {
        left = std::max(left, -one.least);
        right = std::max(right, one.most);
    }
    if (left > SAME && right > SAME) {
        Fault crossing{.kind = "crossing", .says = "Stay on one side of the centre line"};
        for (const auto &one : all)
            if ((left < right ? -one.least : one.most) > SAME)
                crossing.entities.push_back(one.entity->id);
        found.push_back(std::move(crossing));
    }

    Fault curve{.kind = "curve", .says = "Draw the outline with lines and arcs: an ellipse or a spline can't be turned yet"};
    for (const auto &one : all)
        if (one.entity->kind == Kind::ellipse || one.entity->kind == Kind::spline)
            curve.entities.push_back(one.entity->id);
    if (!curve.entities.empty())
        found.push_back(std::move(curve));

    const auto *axis = sketch.find(CENTRE_LINE);
    const auto closed = turned(sketch::regions(sketch));
    Fault open{.kind = "open", .says = "Close the outline at the centre line"};
    for (const auto &one : all)
        if (!closed.contains(one.entity->id))
            open.entities.push_back(one.entity->id);
    if (all.empty() || !open.entities.empty() || !axis) {
        if (axis)
            open.at = loose_ends(all, sketch::curve_of(*axis));
        found.push_back(std::move(open));
    }

    if (square && *square > room.length - SAME)
        found.push_back({.kind = "square", .says = "Keep square above must be less than the length of the blank, " + text(room.length)});
    if (square && !all.empty()) {
        double top = -room.length;
        for (const auto &one : all)
            for (const auto &part : one.curves)
                for (const auto &corner : part.corners(part.from, part.to))
                    top = std::max(top, corner.y);
        if (-top > *square + SAME) // the turned part would not hang on the square one
            found.push_back({.kind = "gap", .says = "The outline starts " + text(-top) + " from the top. Draw it up to " + text(*square) +
                                                    ", or keep the blank square down to " + text(-top)});
    }
    return found;
}

// trace: R-WOOD-014.C1, C4
std::vector<Station> stations(const Sketch &sketch) {
    std::vector<Station> all;
    for (const auto &rule : sketch.constraints) {
        if (rule.type != "turning_diameter")
            continue;
        if (const auto ends = sketch::span(sketch, rule))
            all.push_back({-ends->second.y, sketch::length(ends->second - ends->first)});
    }
    if (all.empty())
        for (const auto *entity : outline(sketch))
            for (const auto &curve : sketch::curves_of(sketch, *entity))
                if (!curve.closed())
                    for (const auto at : {curve.at(curve.from), curve.at(curve.to)})
                        if (std::abs(at.x) > SAME)
                            all.push_back({-at.y, 2 * std::abs(at.x)});
    std::ranges::sort(all, [](const Station &a, const Station &b) {
        return std::abs(a.from_top - b.from_top) > SAME ? a.from_top < b.from_top : a.diameter > b.diameter;
    });
    const auto same = [](const Station &a, const Station &b) {
        return std::abs(a.from_top - b.from_top) <= SAME && std::abs(a.diameter - b.diameter) <= SAME;
    };
    all.erase(std::unique(all.begin(), all.end(), same), all.end());
    return all;
}

} // namespace turning
