#include "core/cam/blank_left.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace core::cam {
namespace {

using cutting::Point;

/** Heights that differ by less are the same, in mm. */
constexpr double SAME = 1e-6;
/** How exactly the edge of a cut is known, in mm. */
constexpr double EDGE = GRAZE;
/** Smaller places are not looked at more closely. In mm. */
constexpr double SMALLEST = 0.05;
/** Material counts as something to lie on where a square of about this size is untouched; narrower rests break off. In mm. */
constexpr double STEADY = 2;
/** So many places are looked at before the answer is that it is not known. */
constexpr int MOST_PLACES = 400000;

/** How much higher than its tip a bit cuts with its full width; nothing for one that is too pointed to say. */
std::optional<double> rise_of(const Bit &bit) {
    if (bit.type == "flat" || bit.type == "surfacing")
        return 0;
    if (bit.type == "bull_nose" || bit.type == "ball")
        return bit.width() / 2;
    if (bit.type == "drill")
        return bit.width() / 2 / std::tan(bit.angle.value_or(118) * cutting::TURN / 720);
    return {};
}

double distance(const cutting::Piece &way, Point p) {
    if (way.form != cutting::Form::line)
        return nearest_on(way, p).distance;
    const Point along = way.to - way.from;
    const double square = dot(along, along);
    return apart(way.from + along * (square > 0 ? std::clamp(dot(p - way.from, along) / square, 0.0, 1.0) : 0), p);
}

/** Whether material was found all round a middle, so that the blank lies flat on it. */
class Support {
  public:
    Support(Point middle, double around) : middle_(middle), around_(around) { reach_.fill(-1e300); }

    void add(Point low, Point high) {
        for (std::size_t i = 0; i < reach_.size(); ++i) {
            const double angle = cutting::TURN * static_cast<double>(i) / static_cast<double>(reach_.size());
            const Point way{std::cos(angle), std::sin(angle)};
            const Point farthest{way.x > 0 ? high.x : low.x, way.y > 0 ? high.y : low.y};
            reach_[i] = std::max(reach_[i], dot(farthest - middle_, way));
        }
    }
    bool holds() const { return std::ranges::all_of(reach_, [&](double one) { return one >= around_; }); }

  private:
    Point middle_;
    double around_;
    std::array<double, 16> reach_{};
};

} // namespace

bool Level::certain() const { return std::abs(outer - inner) < SAME; }

bool CutBlank::Patch::gone() const { return height <= back + SAME; }
bool CutBlank::Patch::may_be_gone() const { return least <= most + SAME; }

CutBlank::CutBlank(const Box &whole) : whole_(whole) {}

cutting::Box CutBlank::plan() const {
    cutting::Box box;
    box.add(Point{whole_.low.x, whole_.low.y});
    box.add(Point{whole_.high.x, whole_.high.y});
    return box;
}

std::size_t CutBlank::cut(const std::vector<std::shared_ptr<const Path>> &paths, const Bit &bit, const Frame &frame, double shallow) {
    const auto rise = rise_of(bit);
    const Face side = frame.z.z > 0 ? Face::top : Face::underside;
    const bool mirrored = frame.x.x * frame.y.y - frame.x.y * frame.y.x < 0;
    const auto plan = [&](Point p) {
        const auto point = frame.in_model({p.x, p.y, 0});
        return Point{point.x, point.y};
    };
    const auto height = [&](double z) { return frame.in_model({0, 0, z}).z; };
    const double surface = std::max(frame.in_machine(whole_.low).z, frame.in_machine(whole_.high).z);
    for (const auto &path : paths)
        for (std::size_t i = 1; i < path->moves.size(); ++i) {
            const auto &from = path->moves[i - 1], &to = path->moves[i];
            const double deepest = std::min(from.z, to.z);
            if (to.motion == Motion::rapid || deepest > surface - SAME)
                continue;
            // A way that goes down along itself is only as deep everywhere as where it begins; straight down it is as deep as it ends.
            const bool straight_down = to.sweep == 0 && apart(from.to, to.to) < SAME;
            Stroke stroke{.radius = bit.width() / 2,
                          .sure = height((straight_down ? deepest : std::max(from.z, to.z)) + rise.value_or(0) + shallow),
                          .deepest = height(deepest),
                          .whole = rise.has_value(),
                          .side = side,
                          .cut = count_};
            if (to.sweep == 0) {
                stroke.way = cutting::line(plan(from.to), plan(to.to));
            } else {
                const Point centre = plan(to.centre), start = plan(from.to) - centre;
                stroke.way = cutting::arc(centre, size(start), std::atan2(start.y, start.x), mirrored ? -to.sweep : to.sweep);
            }
            stroke.box = cutting::box_of(stroke.way);
            strokes_.push_back(std::move(stroke));
        }
    return count_++;
}

/** Takes in the strokes that cover the whole patch, and drops those that do not matter to it. */
void CutBlank::settle(Patch &patch, Face side) const {
    const double sign = side == Face::top ? 1 : -1;
    const Point middle = (patch.low + patch.high) * 0.5;
    const double half = apart(patch.low, patch.high) / 2;
    std::erase_if(patch.open, [&](std::size_t number) {
        const auto &one = strokes_[number];
        const double within = one.radius + EDGE;
        if (one.box.low.x > patch.high.x + within || one.box.high.x < patch.low.x - within || one.box.low.y > patch.high.y + within || one.box.high.y < patch.low.y - within)
            return true;
        const double off = distance(one.way, middle);
        if (off >= within + half)
            return true;
        if (!one.whole || off > one.radius - EDGE - half)
            return false;
        if (one.side == side) {
            patch.height = std::min(patch.height, sign * one.sure);
            patch.least = std::min(patch.least, sign * one.deepest);
        } else {
            patch.back = std::max(patch.back, sign * one.sure);
            patch.most = std::max(patch.most, sign * one.deepest);
        }
        return true;
    });
    // What is no deeper than the patch is already changes nothing.
    std::erase_if(patch.open, [&](std::size_t number) {
        const auto &one = strokes_[number];
        return one.side == side ? sign * one.deepest >= patch.height - SAME : sign * one.deepest <= patch.back + SAME;
    });
}

CutBlank::Patch CutBlank::whole_patch(Face side, const cutting::Box &area, const Counted &counted) const {
    const double outer = side == Face::top ? whole_.high.z : -whole_.low.z, back = side == Face::top ? whole_.low.z : -whole_.high.z;
    Patch patch{.low = area.low, .high = area.high, .height = outer, .least = outer, .back = back, .most = back};
    for (std::size_t i = 0; i < strokes_.size(); ++i)
        if (!counted || counted->at(strokes_[i].cut))
            patch.open.push_back(i);
    settle(patch, side);
    return patch;
}

/** Goes through the patches from the highest, and the largest of these first; those that are not settled are halved. */
class CutBlank::Search {
  public:
    Search(const CutBlank &blank, Face side, Patch first) : blank_(blank), side_(side) { put(std::move(first)); }

    struct Found {
        double height = 0;
        bool certain = false;      ///< Material stands here, all over the patch.
        Point low = {}, high = {};
    };
    /** The next place with material, or with some that may be there; nothing when there is no more. */
    std::optional<Found> next(double smallest) {
        while (!waiting_.empty() && !given_up()) {
            ++looked_;
            std::ranges::pop_heap(waiting_, Later{});
            auto patch = std::move(waiting_.back());
            waiting_.pop_back();
            const bool settled = patch.open.empty();
            if (!settled && patch.size() > smallest) {
                halve(std::move(patch));
                continue;
            }
            return Found{.height = patch.height, .certain = settled && patch.height - patch.least < SAME && !patch.may_be_gone(), .low = patch.low, .high = patch.high};
        }
        return {};
    }
    bool given_up() const { return looked_ >= MOST_PLACES; }
    /** Nothing that was not looked at is higher. */
    std::optional<double> highest_left() const { return waiting_.empty() ? std::nullopt : std::optional(waiting_.front().height); }

  private:
    struct Later {
        bool operator()(const Patch &a, const Patch &b) const { return std::abs(a.height - b.height) > SAME ? a.height < b.height : a.size() < b.size(); }
    };
    void put(Patch patch) {
        if (patch.gone())
            return;
        waiting_.push_back(std::move(patch));
        std::ranges::push_heap(waiting_, Later{});
    }
    void halve(Patch patch) {
        auto second = patch;
        if (patch.high.x - patch.low.x > patch.high.y - patch.low.y)
            patch.high.x = second.low.x = (patch.low.x + patch.high.x) / 2;
        else
            patch.high.y = second.low.y = (patch.low.y + patch.high.y) / 2;
        for (auto *one : {&patch, &second}) {
            blank_.settle(*one, side_);
            put(std::move(*one));
        }
    }

    const CutBlank &blank_;
    Face side_;
    std::vector<Patch> waiting_; ///< A heap.
    int looked_ = 0;
};

Outermost CutBlank::outermost(Face side, const Counted &counted) const {
    const double sign = side == Face::top ? 1 : -1;
    Search search(*this, side, whole_patch(side, plan(), counted));
    if (const auto found = search.next(SMALLEST)) {
        Outermost result{.height = sign * found->height};
        if (found->certain) {
            result.place.emplace();
            result.place->add(found->low);
            result.place->add(found->high);
        }
        return result;
    }
    const auto left = search.highest_left();
    return {.height = left ? sign * *left : side == Face::top ? whole_.low.z : whole_.high.z};
}

bool CutBlank::still_there(Face side, const Outermost &found) const {
    if (!found.place)
        return false;
    const auto patch = whole_patch(side, *found.place, {});
    return patch.open.empty() && !patch.may_be_gone() && std::abs(patch.least - (side == Face::top ? found.height : -found.height)) < SAME;
}

Level CutBlank::level(Face side, const cutting::Box &area, double floor) const {
    const double sign = side == Face::top ? 1 : -1;
    Search search(*this, side, whole_patch(side, area, {}));
    Support support((area.low + area.high) * 0.5, std::min(area.width(), area.height()) / 8);
    std::optional<double> outer;
    while (const auto found = search.next(outer ? 2 * STEADY : SMALLEST)) {
        if (!outer)
            outer = found->height;
        if (!found->certain || std::min(found->high.x - found->low.x, found->high.y - found->low.y) < STEADY)
            continue;
        support.add(found->low, found->high);
        if (support.holds())
            return {.outer = sign * *outer, .inner = sign * std::max(found->height, sign * floor)};
    }
    if (!outer)
        outer = search.highest_left().value_or(sign * floor);
    return {.outer = sign * std::max(*outer, sign * floor), .inner = floor, .looked_at_all = !search.given_up()};
}

Spot CutBlank::at(Face side, Point place) const {
    constexpr double HALF = 0.1;
    const auto all = plan();
    const Point middle{std::clamp(place.x, all.low.x + HALF, all.high.x - HALF), std::clamp(place.y, all.low.y + HALF, all.high.y - HALF)};
    cutting::Box probe;
    probe.add(middle - Point{HALF, HALF});
    probe.add(middle + Point{HALF, HALF});
    const double sign = side == Face::top ? 1 : -1;
    auto patch = whole_patch(side, probe, {});
    const bool gone = patch.gone();
    const double outer = patch.height;
    for (const auto number : patch.open) {
        const auto &one = strokes_[number];
        if (one.side == side)
            patch.least = std::min(patch.least, sign * one.deepest);
        else
            patch.most = std::max(patch.most, sign * one.deepest);
    }
    return {.level = {.outer = sign * outer, .inner = sign * patch.least}, .gone = gone, .may_be_gone = patch.may_be_gone()};
}

} // namespace core::cam
