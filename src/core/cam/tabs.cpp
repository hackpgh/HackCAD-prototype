#include "core/cam/tabs.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** The way turns by more than this at a corner, in radians: 10 degrees. */
constexpr double CORNER = 0.1745;
/** The way is looked at no finer than this, in mm: before there is a bit it has no width. */
constexpr double FINEST = 0.1;

/** The strip across the cut that must stay: along the way by its width, across from the part to the blank. */
struct Strip {
    Point middle, along;
    double half = 0, radius = 0;

    double distance(Point p) const {
        const Point off = p - middle;
        return std::hypot(std::max(std::abs(dot(off, along)) - half, 0.0), std::max(std::abs(cross(along, off)) - radius, 0.0));
    }
};

/** How far from `place` in one direction the bit is clear of the strip again; nothing when it is not within half a lap. */
std::optional<double> clear_after(const Ring &contour, double place, double way, const Strip &strip, double radius, double most) {
    const double step = std::max(radius / 8, most / 1e5);
    double inside = 0;
    for (double off = step; off < most; off += step) {
        if (strip.distance(point_at(contour, place + way * off)) < radius) {
            inside = off;
            continue;
        }
        double out = off;
        while (out - inside > 1e-6) {
            const double middle = (inside + out) / 2;
            (strip.distance(point_at(contour, place + way * middle)) < radius ? inside : out) = middle;
        }
        return out;
    }
    return {};
}

/** The stretches of a contour that are its corners. */
std::vector<Tab> corners_of(const Ring &contour, double radius) {
    std::vector<Tab> result;
    double before = 0;
    for (std::size_t i = 0; i < contour.size(); ++i) {
        const auto &piece = contour[i], &next = contour[(i + 1) % contour.size()];
        const double after = before + length_of(piece);
        // Around an outside corner the way is an arc as wide as the bit.
        if (piece.form == cutting::Form::arc && std::abs(piece.sweep) > CORNER && piece.radius < radius * 1.01)
            result.push_back({.at = (before + after) / 2, .from = before, .to = after});
        const Point in = unit(heading(piece, 1)), out = unit(heading(next, 0));
        if (std::abs(std::atan2(cross(in, out), dot(in, out))) > CORNER)
            result.push_back({.at = after, .from = after, .to = after});
        before = after;
    }
    return result;
}

/** How far a tab keeps from the nearest corner, along the way; 0 when it touches one, and no more than `enough`. */
double room_of(const Tab &tab, const std::vector<Tab> &corners, double round, double enough) {
    double room = enough;
    for (const auto &corner : corners)
        for (const double lap : {-round, 0.0, round}) {
            const double from = corner.from + lap, to = corner.to + lap;
            room = std::min(room, to < tab.from ? tab.from - to : from > tab.to ? from - tab.to : 0.0);
        }
    return room;
}

bool apart_enough(const std::vector<Tab> &tabs, double round, double least) {
    for (std::size_t i = 0; i < tabs.size(); ++i) {
        const bool last = i + 1 == tabs.size();
        const double next = last ? tabs.front().from + round : tabs[i + 1].from;
        if (next - tabs[i].to < least)
            return false;
    }
    return true;
}

} // namespace

std::optional<Tab> tab_at(const Ring &contour, double place, double width, double radius) {
    const double round = length_of(contour);
    const Point middle = point_at(contour, place);
    const Point along = unit(point_at(contour, place + 1e-4) - point_at(contour, place - 1e-4));
    const Strip strip{.middle = middle, .along = along, .half = width / 2, .radius = radius};
    const auto before = clear_after(contour, place, -1, strip, radius, round / 2), after = clear_after(contour, place, 1, strip, radius, round / 2);
    if (!before || !after)
        return {};
    // Farther on, the way may come back beside the tab and would cut it from there.
    const double step = std::max(radius / 4, FINEST);
    for (double at = place + *after + 1e-3; at < place + round - *before - 1e-3; at += step)
        if (strip.distance(point_at(contour, at)) < radius - 1e-3)
            return {};
    return Tab{.at = place, .from = place - *before, .to = place + *after};
}

// trace: R-CAM-011.C2, R-CAM-011.C3
std::vector<Tab> lay_tabs(const Ring &contour, int count, double width, double radius) {
    const double round = length_of(contour);
    if (count <= 0 || count * width >= round)
        return {};
    const auto corners = corners_of(contour, radius);
    const double pitch = round / count, enough = 2 * radius;
    std::vector<Tab> best;
    double most = -1;
    constexpr int SHIFTS = 24;
    for (int shift = 0; shift < SHIFTS && most < enough; ++shift) {
        std::vector<Tab> tabs;
        double least = enough;
        for (int i = 0; i < count; ++i) {
            const double even = pitch * (i + (shift + 0.5) / SHIFTS);
            std::optional<Tab> tab;
            double room = -1;
            // A tab whose even place is in a corner moves along, by a third of the way to the next one at most.
            for (int nudge = 0; nudge <= 8 && room <= 0; ++nudge)
                for (const double way : {1.0, -1.0})
                    if (const auto one = tab_at(contour, even + way * nudge * pitch / 24, width, radius); one && room_of(*one, corners, round, enough) > room) {
                        tab = one;
                        room = room_of(*one, corners, round, enough) - (nudge > 0 ? 1e-3 : 0);
                    }
            if (!tab)
                break;
            // An even place counts more than a little room.
            least = std::min(least, std::max(room, 0.0) * (std::abs(tab->at - even) > 1e-9 ? 0.1 : 1));
            tabs.push_back(*tab);
        }
        if (tabs.size() == static_cast<std::size_t>(count) && apart_enough(tabs, round, radius) && least > most) {
            most = least;
            best = std::move(tabs);
        }
    }
    return best;
}

} // namespace core::cam
