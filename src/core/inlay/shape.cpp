#include "core/inlay/shape.h"

#include "core/cam/bit_library.h"
#include "core/inlay/rings.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace inlay {
namespace {

/** A slot exactly as wide as the bit can be cut with it: the bit counts as thinner by this on each side, in mm. */
constexpr double SLACK = 0.0005;
/** A tip may lose this much, in mm, before it counts as not reached: 3/8 in. */
constexpr double LOST = 9.525;
/** A step in an edge that is not deeper than this counts as a corner, in mm. */
constexpr double SHALLOW = 0.25;

struct Sample {
    std::size_t piece = 0;
    double along = 0;
    Point2 at;
    double beyond = 0; ///< How far it is from what the bit reaches.
};

/** The edge of one ring as the bit leaves it. */
class Edge {
  public:
    Edge(const Ring &ring, const Rings &centres, double radius) : ring_(ring), centres_(centres), radius_(radius) {
        for (std::size_t i = 0; i < ring.size(); ++i) {
            const int count = std::clamp(static_cast<int>(std::ceil(ring[i].length() / (radius / 2))), 2, 400);
            for (int k = 0; k < count; ++k)
                samples_.push_back(sample(i, static_cast<double>(k) / count));
        }
    }

    void look(Reached &found) const {
        const auto count = samples_.size();
        const auto lost = [&](std::size_t i) { return samples_[i % count].beyond > HAIR; };
        std::size_t first = 0;
        while (first < count && lost(first))
            ++first;
        if (first == count) {
            std::vector<Point2> all;
            for (const auto &one : samples_)
                all.push_back(one.at);
            if (!all.empty())
                all.push_back(all.front());
            found.missed.push_back(std::move(all));
            return;
        }
        for (std::size_t i = first; i < first + count; ++i) {
            if (!lost(i + 1) || lost(i))
                continue;
            std::size_t end = i + 1;
            while (lost(end))
                ++end;
            run(i, end, found);
            i = end - 1;
        }
    }

  private:
    static constexpr double HAIR = 1e-4;
    const Ring &ring_;
    const Rings &centres_;
    double radius_;
    std::vector<Sample> samples_;

    [[nodiscard]] Sample sample(std::size_t piece, double along) const {
        const auto at = ring_[piece].at(along);
        return {piece, along, at, nearest(centres_, at).away - radius_};
    }

    /** The last place that is still reached between a sample that is and its neighbour that is not. */
    [[nodiscard]] Sample last_reached(const Sample &good, const Sample &bad, bool ahead) const {
        // On the piece they share; a corner between two pieces belongs to both.
        const auto piece = ahead ? good.piece : bad.piece;
        double in = piece == good.piece ? good.along : 1, out = piece == bad.piece ? bad.along : 1;
        for (int i = 0; i < 40; ++i) {
            const double middle = (in + out) / 2;
            (sample(piece, middle).beyond > HAIR ? out : in) = middle;
        }
        return sample(piece, in);
    }

    void run(std::size_t before, std::size_t after, Reached &found) const {
        const auto count = samples_.size();
        const auto &a = samples_[before % count], &b = samples_[after % count];
        const auto from = last_reached(a, samples_[(before + 1) % count], true), to = last_reached(b, samples_[(after - 1) % count], false);
        std::vector<Point2> line{from.at};
        double deepest = 0;
        Point2 tip = from.at;
        for (std::size_t i = before + 1; i < after; ++i) {
            const auto &one = samples_[i % count];
            line.push_back(one.at);
            if (one.beyond > deepest) {
                deepest = one.beyond;
                tip = one.at;
            }
        }
        line.push_back(to.at);
        const auto foot = nearest(centres_, from.at).at, other = nearest(centres_, to.at).at;
        const auto leaves = ring_[from.piece].direction(from.along), arrives = ring_[to.piece].direction(to.along);
        const double angle = std::numbers::pi - std::acos(std::clamp(leaves.x * arrives.x + leaves.y * arrives.y, -1.0, 1.0));
        const double tip_loses = radius_ / std::max(std::sin(angle / 2), 1e-9) - radius_;
        const bool corner = std::hypot(foot.x - other.x, foot.y - other.y) < 0.1 && (deepest < SHALLOW || (tip_loses < LOST && deepest < LOST));
        if (corner)
            found.corners.push_back(tip);
        else
            found.missed.push_back(std::move(line));
    }
};

std::size_t pieces_of(const Rings &rings) {
    std::size_t count = 0;
    for (const auto &ring : rings)
        count += ring.size();
    return count;
}

} // namespace

// trace: R-WOOD-015.C5
std::optional<Reached> reached(const kernel::Profile &shape, double bit) {
    const double radius = bit / 2 - SLACK;
    const auto rings = rings_of(shape);
    if (rings.empty() || pieces_of(rings) > MOST_PIECES || !(radius > 0))
        return std::nullopt;
    Reached found;
    for (const auto &side : {rings, inside_out(rings)}) {
        const auto centres = shrunk(side, radius);
        if (!centres)
            return std::nullopt;
        for (const auto &ring : side)
            Edge(ring, *centres, radius).look(found);
    }
    return found;
}

// trace: R-WOOD-015.C4
std::optional<double> best_bit(const kernel::Profile &shape) {
    for (const double bit : core::cam::flat_widths()) {
        const auto found = reached(shape, bit);
        if (!found)
            return std::nullopt;
        if (found->missed.empty())
            return bit;
    }
    return core::cam::flat_widths().back();
}

// trace: R-WOOD-015.C2, C3
std::optional<Pair> pair_of(const kernel::Profile &shape, double bit, double gap) {
    const double radius = bit / 2 - SLACK;
    const auto rings = rings_of(shape);
    if (rings.empty() || pieces_of(rings) > MOST_PIECES || !(radius > 0))
        return std::nullopt;
    // Where the bit fits in the shape, then where it fits beside what is left.
    auto pocket = shrunk(rings, radius);
    if (pocket)
        pocket = grown(*pocket, 2 * radius);
    if (pocket)
        pocket = shrunk(*pocket, radius);
    const auto insert = pocket ? shrunk(*pocket, gap) : std::nullopt;
    if (!insert)
        return std::nullopt;
    return Pair{shapes_of(*pocket), shapes_of(*insert)};
}

} // namespace inlay
