// Flat areas of every kind that look random but are the same for the same number: stars and combs with straight and round edges,
// and round and square islands in them.
#pragma once

#include "core/cam/space.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace random_shapes {

using core::cam::Ring;
using core::cutting::Piece;
using core::cutting::Point;
using core::cutting::TURN;

class Source {
  public:
    explicit Source(unsigned seed) : random_(seed) {}
    double from(double low, double high) { return low + (high - low) * static_cast<double>(random_() % 100000) / 100000; }
    int below(int count) { return static_cast<int>(random_() % static_cast<unsigned>(count)); }

  private:
    std::mt19937 random_; // gives the same numbers on every system, unlike the distributions of the library
};

inline Ring polygon(const std::vector<Point> &corners) {
    Ring ring;
    for (std::size_t i = 0; i < corners.size(); ++i)
        ring.push_back(core::cutting::line(corners[i], corners[(i + 1) % corners.size()], "side-" + std::to_string(i + 1)));
    return ring;
}

inline Ring rectangle(Point low, Point high) { return polygon({low, {high.x, low.y}, high, {low.x, high.y}}); }
inline Ring circle(Point centre, double radius) { return {core::cutting::arc(centre, radius, 0, TURN, "circle")}; }

/** The same contour the other way round: around an island. */
inline Ring island(const Ring &ring) { return core::cam::backwards(ring); }

/** Corners rounded with a radius wherever there is room for it. */
inline Ring rounded(const std::vector<Point> &corners, double radius) {
    const std::size_t n = corners.size();
    struct Corner {
        Point in, out;
        Piece arc;
        bool round = false;
    };
    std::vector<Corner> all;
    for (std::size_t i = 0; i < n; ++i) {
        const auto before = corners[(i + n - 1) % n], here = corners[i], after = corners[(i + 1) % n];
        const auto u = unit(here - before), v = unit(after - here);
        const double turn = std::atan2(cross(u, v), dot(u, v)), back = radius * std::tan(std::abs(turn) / 2);
        if (std::abs(turn) < 0.05 || back > 0.45 * std::min(apart(before, here), apart(here, after))) {
            all.push_back({here, here, {}, false});
            continue;
        }
        const Point in = here - u * back, out = here + v * back;
        const Point side = turn > 0 ? Point{-u.y, u.x} : Point{u.y, -u.x};
        const Point centre = in + side * radius, start = in - centre;
        all.push_back({in, out, core::cutting::arc(centre, radius, std::atan2(start.y, start.x), turn), true});
    }
    Ring ring;
    for (std::size_t i = 0; i < n; ++i) {
        if (all[i].round)
            ring.push_back(all[i].arc);
        const auto from = all[i].out, to = all[(i + 1) % n].in;
        if (apart(from, to) > 1e-9)
            ring.push_back(core::cutting::line(from, to));
    }
    return ring;
}

/** An area between about 30 and 90 mm wide, with up to three islands. */
inline std::vector<Ring> area(unsigned seed) {
    Source random(seed);
    std::vector<Point> corners;
    double inner = 1e300;
    if (random.below(3) == 0) {
        // A comb: slots of different widths beside each other.
        const double height = random.from(15, 40), base = random.from(4, 15);
        double x = 0;
        corners.push_back({0, 0});
        std::vector<Point> top;
        for (int i = 0; i < 4; ++i) {
            const double wide = random.from(3, 14), gap = random.from(1, 8);
            top.push_back({x, base + height});
            top.push_back({x + wide, base + height});
            x += wide;
            if (i < 3) {
                top.push_back({x, base});
                top.push_back({x + gap, base});
                x += gap;
            }
        }
        corners.push_back({x, 0});
        corners.insert(corners.end(), top.rbegin(), top.rend());
        corners.erase(corners.end() - 1);
        corners.push_back(top.front());
        inner = 0;
    } else {
        const int count = 3 + random.below(12);
        for (int i = 0; i < count; ++i) {
            const double angle = TURN * (i + random.from(-0.3, 0.3)) / count, radius = random.from(15, 45);
            corners.push_back({radius * std::cos(angle), radius * std::sin(angle)});
        }
        for (std::size_t i = 0; i < corners.size(); ++i)
            inner = std::min(inner, core::cam::nearest_on(core::cutting::line(corners[i], corners[(i + 1) % corners.size()]), {0, 0}).distance);
        if (!core::cutting::inside(corners, {0, 0}))
            inner = 0;
    }
    std::vector<Ring> rings{random.below(2) ? rounded(corners, random.from(0.5, 8)) : polygon(corners)};
    if (inner > 6) {
        const int islands = random.below(4);
        for (int i = 0; i < islands; ++i) {
            const double angle = TURN * i / islands, off = islands == 1 ? 0 : inner / 2, size = random.from(0.5, inner * 0.3);
            const Point centre{off * std::cos(angle), off * std::sin(angle)};
            rings.push_back(island(random.below(2) ? circle(centre, size) : rectangle(centre - Point{size, size} * 0.7, centre + Point{size, size} * 0.7)));
        }
    }
    return rings;
}

} // namespace random_shapes
