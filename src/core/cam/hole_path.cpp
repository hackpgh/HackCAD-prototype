#include "core/cam/hole_path.h"

#include "core/cam/pen.h"
#include "core/cam/space.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <iterator>
#include <numbers>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

Path stopped_path() {
    Path path;
    path.stopped = true;
    return path;
}

/** One path over all places. `cut` cuts at a place and says in how many layers; `least` is what counts at least. */
template <typename Place, typename Cut> Path at_each(const std::vector<Place> &places, double top, int least, const std::function<bool()> &stop, const Cut &cut) {
    Path path;
    path.layers = least;
    Pen pen(path.moves, top);
    for (const auto &one : places) {
        if (stop())
            return stopped_path();
        path.layers = std::max(path.layers, cut(pen, one));
    }
    pen.lift();
    return path;
}

} // namespace

std::vector<Down> in_turn(std::vector<Down> places) {
    if (places.empty())
        return places;
    // Two places as far away count as the same distance when they differ only by rounding: then the one further left comes first.
    const auto rounded = [](double value) { return std::round(value * 1e4) / 1e4; };
    const auto place = [&](const Down &one) { return std::pair(rounded(one.at.x), rounded(one.at.y)); };
    std::ranges::stable_sort(places, {}, place);
    for (std::size_t i = 1; i < places.size(); ++i) {
        const auto rest = places.begin() + static_cast<std::ptrdiff_t>(i);
        const auto next = std::ranges::min_element(rest, places.end(), {}, [&](const Down &one) { return rounded(apart(one.at, places[i - 1].at)); });
        std::rotate(rest, next, std::next(next));
    }
    return places;
}

// trace: R-CAM-013.C3
Path drill(const std::vector<Down> &places, double top, double peck, const std::function<bool()> &stop) {
    return at_each(places, top, 0, stop, [&](Pen &pen, const Down &one) {
        pen.over(one.at);
        pen.height(Motion::rapid, top + OVER);
        const auto pecks = top - one.tip > peck + 1e-6 ? layers(top, one.tip, peck) : std::vector<double>{one.tip};
        for (std::size_t i = 0; i < pecks.size(); ++i) {
            if (i > 0) {
                pen.height(Motion::rapid, top + WITHDRAW);
                pen.height(Motion::rapid, pecks[i - 1] + OVER);
            }
            pen.height(Motion::plunge, pecks[i]);
        }
        return static_cast<int>(pecks.size());
    });
}

// trace: R-CAM-013.C5
Path tap(const std::vector<Down> &places, double top, const std::function<bool()> &stop) {
    return at_each(places, top, 1, stop, [&](Pen &pen, const Down &one) {
        pen.over(one.at);
        pen.height(Motion::rapid, top + WITHDRAW);
        pen.height(Motion::plunge, one.tip);
        pen.height(Motion::plunge, top + WITHDRAW);
        return 1;
    });
}

// trace: R-CAM-013.C4, R-CAM-013.C9
Path bore(const std::vector<Down> &places, double radius, const Cutter &cutter, double top, double per_pass, double stepover, const std::function<bool()> &stop) {
    Path path;
    const double off = radius - cutter.radius;
    if (off <= SPRING) {
        path.problem = "The bit does not fit.";
        return path;
    }
    Pen pen(path.moves, top);
    for (const auto &one : places) {
        const Space rough({{cutting::arc(one.at, radius - SPRING, 0, 2 * std::numbers::pi)}});
        auto cleared = clear(rough, cutter, {.top = top, .floor = one.tip, .per_pass = per_pass}, stepover, stop);
        if (cleared.stopped)
            return stopped_path();
        if (!cleared.problem.empty())
            return cleared;
        path.layers = std::max(path.layers, cleared.layers + 1);
        pen.lift();
        path.moves.insert(path.moves.end(), cleared.moves.begin(), cleared.moves.end());
        // From the middle in a bend to the wall, once round, and in a bend back: so the bit leaves no mark where it starts.
        pen.over(one.at);
        pen.height(Motion::rapid, top + OVER);
        pen.height(Motion::plunge, one.tip);
        const double pi = std::numbers::pi;
        pen.along({cutting::arc(one.at + Point{off / 2, 0}, off / 2, pi, pi)});
        pen.along({cutting::arc(one.at, off, 0, 2 * pi)});
        pen.along({cutting::arc(one.at + Point{off / 2, 0}, off / 2, 0, pi)});
    }
    pen.lift();
    return path;
}

// trace: R-CAM-014.C1
Path sink(const std::vector<Sink> &places, const Cone &cone, double top, const std::function<bool()> &stop) {
    return at_each(places, top, 1, stop, [&](Pen &pen, const Sink &one) {
        cut_cone(pen, one.at, one.radius, cone, {.top = top, .surface = one.surface, .deepest = one.tip, .per_pass = top - one.tip}, one.tip);
        return 1;
    });
}

} // namespace core::cam
