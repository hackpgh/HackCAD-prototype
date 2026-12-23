#include "core/print/pack.h"

#include <algorithm>
#include <cstddef>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace core::print {
namespace {

/** A rectangle of a plate, in the space within the edge, widened by the gap so that pieces in it keep the gap. */
struct Free {
    double x = 0, y = 0, width = 0, depth = 0;
};

constexpr double SLACK = 1e-9;

bool inside(const Free &a, const Free &b) {
    return a.x >= b.x - SLACK && a.y >= b.y - SLACK && a.x + a.width <= b.x + b.width + SLACK && a.y + a.depth <= b.y + b.depth + SLACK;
}

/** A plate being filled. */
struct Filling {
    Plate plate;
    std::vector<Free> free;
};

/** A place for a piece of a size on a plate, and how well it fits there: the shorter leftover side, then the longer one. */
struct Spot {
    double x = 0, y = 0;
    bool turned = false;
    double short_side = 0, long_side = 0;
};

std::optional<Spot> best_spot(const std::vector<Free> &free, double width, double depth) {
    std::optional<Spot> best;
    for (const bool turned : {false, true}) {
        const double w = turned ? depth : width, d = turned ? width : depth;
        for (const auto &rect : free) {
            if (w > rect.width + SLACK || d > rect.depth + SLACK)
                continue;
            const double a = rect.width - w, b = rect.depth - d;
            const Spot spot{.x = rect.x, .y = rect.y, .turned = turned, .short_side = std::min(a, b), .long_side = std::max(a, b)};
            if (!best || std::tie(spot.short_side, spot.long_side) < std::tie(best->short_side, best->long_side))
                best = spot;
        }
    }
    return best;
}

/** Takes a used rectangle out of the free ones (MaxRects split), and drops those inside others. */
void take(std::vector<Free> &free, const Free &used) {
    std::vector<Free> next;
    for (const auto &rect : free) {
        if (used.x >= rect.x + rect.width - SLACK || used.x + used.width <= rect.x + SLACK || used.y >= rect.y + rect.depth - SLACK ||
            used.y + used.depth <= rect.y + SLACK) {
            next.push_back(rect);
            continue;
        }
        if (used.x > rect.x + SLACK)
            next.push_back({rect.x, rect.y, used.x - rect.x, rect.depth});
        if (used.x + used.width < rect.x + rect.width - SLACK)
            next.push_back({used.x + used.width, rect.y, rect.x + rect.width - used.x - used.width, rect.depth});
        if (used.y > rect.y + SLACK)
            next.push_back({rect.x, rect.y, rect.width, used.y - rect.y});
        if (used.y + used.depth < rect.y + rect.depth - SLACK)
            next.push_back({rect.x, used.y + used.depth, rect.width, rect.y + rect.depth - used.y - used.depth});
    }
    free.clear();
    for (std::size_t i = 0; i < next.size(); ++i) {
        bool contained = false;
        for (std::size_t j = 0; j < next.size() && !contained; ++j)
            contained = i != j && inside(next[i], next[j]) && (!inside(next[j], next[i]) || j < i);
        if (!contained)
            free.push_back(next[i]);
    }
}

/** Places a piece on a plate at a spot: within the edge, as the free space has it. */
void place(Filling &filling, const Piece &piece, const Spot &spot) {
    const double width = spot.turned ? piece.size.y : piece.size.x, depth = spot.turned ? piece.size.x : piece.size.y;
    take(filling.free, {spot.x, spot.y, width + PLATE_GAP, depth + PLATE_GAP});
    filling.plate.placed.push_back({.body = piece.body,
                                    .copy = piece.copy,
                                    .x = filling.plate.edge + spot.x,
                                    .y = filling.plate.edge + spot.y,
                                    .turned = spot.turned,
                                    .width = width,
                                    .depth = depth});
}

Filling empty_plate(const std::string &group, const Size &bed) {
    return {.plate = {.group = group, .edge = PLATE_GAP, .placed = {}},
            .free = {{0, 0, bed.x - 2 * PLATE_GAP + PLATE_GAP, bed.y - 2 * PLATE_GAP + PLATE_GAP}}};
}

/** A plate of its own for a piece that fits the bed only without the whole edge (C2), in the middle. */
Plate own_plate(const Piece &piece, const BedFit &fit, const Size &bed) {
    const double width = fit.turned ? piece.size.y : piece.size.x, depth = fit.turned ? piece.size.x : piece.size.y;
    const double x = std::max(0.0, (bed.x - width) / 2), y = std::max(0.0, (bed.y - depth) / 2);
    return {.group = piece.group,
            .edge = std::min(x, y),
            .placed = {{.body = piece.body, .copy = piece.copy, .x = x, .y = y, .turned = fit.turned, .width = width, .depth = depth}}};
}

} // namespace

Packing pack(std::vector<Piece> pieces, const Size &bed) {
    std::ranges::stable_sort(pieces, [](const Piece &a, const Piece &b) {
        const auto key = [](const Piece &p) {
            return std::make_tuple(-p.size.x * p.size.y, -std::max(p.size.x, p.size.y), p.body, p.copy);
        };
        return key(a) < key(b);
    });
    Packing result;
    std::map<std::string, std::vector<Filling>> groups;
    std::map<std::string, std::vector<Plate>> alone;
    std::vector<std::string> listed;
    const Size within{.x = bed.x - 2 * PLATE_GAP, .y = bed.y - 2 * PLATE_GAP, .z = bed.z};
    for (const auto &piece : pieces) {
        const auto fit = check_bed(piece.size, bed);
        if (!fit.fits) {
            if (std::ranges::find(listed, piece.body) == listed.end()) {
                listed.push_back(piece.body);
                result.left_off.push_back({.body = piece.body, .fit = fit});
            }
            continue;
        }
        if (!check_bed(piece.size, within).fits) {
            alone[piece.group].push_back(own_plate(piece, fit, bed));
            continue;
        }
        auto &plates = groups[piece.group];
        bool placed = false;
        for (auto &filling : plates)
            if (const auto spot = best_spot(filling.free, piece.size.x + PLATE_GAP, piece.size.y + PLATE_GAP)) {
                place(filling, piece, *spot);
                placed = true;
                break;
            }
        if (!placed) {
            plates.push_back(empty_plate(piece.group, bed));
            if (const auto spot = best_spot(plates.back().free, piece.size.x + PLATE_GAP, piece.size.y + PLATE_GAP))
                place(plates.back(), piece, *spot);
        }
    }
    for (auto &[group, plates] : groups) {
        for (auto &filling : plates)
            result.plates.push_back(std::move(filling.plate));
        if (const auto found = alone.find(group); found != alone.end()) {
            for (auto &plate : found->second)
                result.plates.push_back(std::move(plate));
            alone.erase(found);
        }
    }
    for (auto &[group, plates] : alone)
        for (auto &plate : plates)
            result.plates.push_back(std::move(plate));
    return result;
}

} // namespace core::print
