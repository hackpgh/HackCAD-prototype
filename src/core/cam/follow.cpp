/**
 * Cutting along a contour: down along the cut itself, all the way round in every layer, and below the top of the tabs only between them.
 */
#include "core/cam/path.h"
#include "core/cam/pen.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

namespace core::cam {
namespace {

/** One contour, and where along it the bit is. */
class Following {
  public:
    Following(const Ring &ring, Pen &pen, double start) : ring_(ring), pen_(pen), round_(length_of(ring)), place_(start) {}

    void start(double top) {
        pen_.over(point_at(ring_, place_));
        pen_.height(Motion::rapid, top + OVER);
    }
    void plunge(double z) {
        pen_.height(Motion::plunge, z);
        go(place_ + round_);
    }
    /** Down along the contour, then once round at that depth. */
    void lap(double z) {
        const double end = place_ + ramp_length(pen_.z() - z);
        pen_.down_along(stretch(ring_, place_, end), z);
        place_ = end;
        go(place_ + round_);
    }
    /** On to a place, forwards, over what is cut already. */
    void on_to(double place) {
        const double way = place - place_;
        go(place_ + way - std::floor(way / round_) * round_);
    }
    /** To and fro in a stretch until it is at its depth from one end to the other. */
    void between(double from, double to, double z) {
        const double start = pen_.z(), length = ramp_length(start - z);
        for (double done = 0; done < length - 1e-9;) {
            const bool forwards = std::abs(place_ - from) < std::abs(place_ - to);
            const double step = std::min(to - from, length - done);
            done += step;
            const double end = forwards ? from + step : to - step;
            pen_.down_along(way(end), done >= length - 1e-9 ? z : start + (z - start) * done / length);
            place_ = end;
            if (done >= length - 1e-9) {
                go(forwards ? to : from);
                go(forwards ? from : to);
            }
        }
    }
    void go(double place) {
        if (std::abs(place - place_) > 1e-9)
            pen_.along(way(place));
        place_ = place;
    }
    // trace: R-CAM-011.C7
    /** Up along the cut, so that the bit does not stand still at the wall; no farther than `most`, back when that is below 0. */
    void leave(double most) {
        const double length = std::min(std::abs(most), ramp_length(OVER));
        pen_.down_along(way(place_ + std::copysign(length, most)), pen_.z() + OVER * length / ramp_length(OVER));
        pen_.lift();
    }

  private:
    Ring way(double to) const { return to >= place_ ? stretch(ring_, place_, to) : backwards(stretch(ring_, to, place_)); }

    const Ring &ring_;
    Pen &pen_;
    double round_, place_;
};

} // namespace

// trace: R-CAM-011.C1, R-CAM-011.C3, R-CAM-011.C7
Path follow(const std::vector<Ring> &contours, const std::vector<Tabs> &tabs, const Cutter &cutter, const Depths &depths) {
    Path path;
    Pen pen(path.moves, depths.top);
    for (std::size_t i = 0; i < contours.size(); ++i) {
        const auto &ring = contours[i];
        const auto &held = tabs[i];
        const bool ramp = extent(ring) >= needed_across(cutter);
        if (!ramp && !cutter.centre_cutting) {
            path.no_way_down.push_back(ring.front().from);
            continue;
        }
        const double round = length_of(ring), start = held.all.empty() ? 0 : held.all.front().to;
        Following along(ring, pen, start);
        along.start(depths.top);
        const auto above = layers(depths.top, held.all.empty() ? depths.floor : held.top, depths.per_pass);
        path.layers = static_cast<int>(above.size());
        if (!ramp) {
            // Too narrow for a ramp, and so for a tab.
            for (const double z : above)
                along.plunge(z);
            pen.lift();
            continue;
        }
        for (const double z : above)
            along.lap(z);
        if (held.all.empty()) {
            along.leave(round);
            continue;
        }
        const auto below = layers(held.top, depths.floor, depths.per_pass);
        path.layers += static_cast<int>(below.size());
        along.on_to(start);
        // Of the last lap the place is some laps on; the stretches are counted from the start again.
        Following part(ring, pen, start);
        for (std::size_t tab = 0; tab < held.all.size(); ++tab) {
            const bool last = tab + 1 == held.all.size();
            const double from = held.all[tab].to, to = last ? held.all.front().from + round : held.all[tab + 1].from;
            part.go(from);
            for (const double z : below)
                part.between(from, to, z);
            part.go(to);
            if (last)
                part.leave(from - to);
            else
                pen.height(Motion::rapid, held.top);
        }
    }
    if (path.moves.empty())
        path.problem = "The bit cannot get down here.";
    return path;
}

} // namespace core::cam
