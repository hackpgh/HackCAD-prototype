// All rules that hold are listed, those that people would choose first; then the solver's independent() keeps the ones that say
// something new. The list stays short, also for profiles with hundreds of lines: each line is compared with one of its kind.
#include "core/sketch/shape_rules.h"

#include "core/sketch/curves.h"
#include "core/sketch/solver.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <limits>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace sketch {
namespace {

/** Points closer than this are one, and lengths that differ by less are equal, in mm. */
constexpr double SAME = 1e-5;
/** Directions that differ by less are the same, in radians. */
constexpr double SAME_WAY = 1e-6;

struct Place {
    Ref ref;
    Vec at;
};

double rounded(double value, double to) { return std::round(value / to) * to; }
double size_of_length(double value) { return rounded(value, 1e-6); }

bool is_round(const Entity &entity) { return entity.kind == Kind::circle || entity.kind == Kind::arc; }

/** Collects rules for a shape, and chooses among them. */
class Holder {
  public:
    explicit Holder(const Sketch &drawn, Ref middle) : sketch_(drawn), middle_(std::move(middle)) {
        sketch_.entities.reserve(2 * sketch_.entities.size()); // ellipses() adds points, and the lists below point into it
        for (const auto &entity : sketch_.entities) {
            switch (entity.kind) {
            case Kind::line:
                lines_.push_back(&entity);
                [[fallthrough]];
            case Kind::arc:
                for (const auto spot : {Spot::start, Spot::end})
                    add_place(ends_, {entity.id, spot});
                if (entity.kind == Kind::line)
                    break;
                [[fallthrough]];
            case Kind::circle:
                rounds_.push_back(&entity);
                add_place(centres_, {entity.id, Spot::center});
                break;
            case Kind::ellipse:
                add_place(centres_, {entity.id, Spot::center});
                break;
            case Kind::point:
                add_place(points_, {entity.id, Spot::whole});
                break;
            case Kind::spline:
                bent_.insert(entity.through.begin(), entity.through.end());
                break;
            }
        }
    }

    /** The rules that people would choose, then distances for what is left. */
    void choose_well() {
        joints();
        tangents();
        middles();
        directions();
        sizes();
        about_the_middle();
        places();
        distances();
    }

    /** Only joints and distances. */
    void hold_as_one() {
        joints();
        for (const auto *round : rounds_)
            add("radius", {{round->id}}, size_of_length(round->numbers[2]));
        distances();
        for (auto &rule : rules_)
            rule.hidden = rule.hidden || rule.type == "distance" || rule.type == "radius";
    }

    /** The shape with the rules that each say something new; nothing when it can still change its form. */
    std::optional<Sketch> result() {
        auto all = sketch_;
        all.constraints.insert(all.constraints.end(), rules_.begin(), rules_.end());
        number(all);
        const auto wrong = unmet(all);
        const std::set<std::string> broken(wrong.begin(), wrong.end());
        std::erase_if(all.constraints, [&](const Constraint &rule) { return broken.contains(rule.id); });
        const int in_place = about_one_centre() ? 2 : 3;
        const auto chosen = independent(all, in_place);
        const std::set<std::string> kept(chosen.begin(), chosen.end());
        std::erase_if(all.constraints, [&](const Constraint &rule) { return !kept.contains(rule.id); });
        number(all);
        if (auto solved = solve(all); solved.status == Status::solved)
            all = std::move(solved.sketch);
        else if (!unmet(all).empty())
            return std::nullopt;
        if (freedoms(all) != in_place)
            return std::nullopt;
        return all;
    }

    /** Whether there are curves that take no sizes. */
    bool has_bent() const {
        return std::any_of(sketch_.entities.begin(), sketch_.entities.end(),
                           [](const Entity &entity) { return entity.kind == Kind::spline || entity.kind == Kind::ellipse; });
    }

  private:
    void add_place(std::vector<Place> &to, Ref ref) {
        const auto at = position(sketch_, ref);
        to.push_back({std::move(ref), vec(*at)});
    }

    void add(std::string type, std::vector<Ref> refs, std::optional<double> value = {}, bool hidden = false) {
        rules_.push_back({.id = {}, .type = std::move(type), .refs = std::move(refs), .value = value, .locked = {}, .hidden = hidden});
    }

    static void number(Sketch &sketch) {
        sketch.last_rule = 0;
        for (auto &rule : sketch.constraints)
            rule.id = "c-" + std::to_string(++sketch.last_rule);
    }

    /** Whether every edge is a circle about one point, so that turning it changes nothing. */
    bool about_one_centre() const {
        if (!lines_.empty() || has_bent() || rounds_.empty())
            return false;
        const auto same = [&](const Place &place) { return length(place.at - centres_.front().at) <= SAME; };
        return std::all_of(rounds_.begin(), rounds_.end(), [](const Entity *one) { return one->kind == Kind::circle; }) &&
               std::all_of(centres_.begin(), centres_.end(), same) && std::all_of(points_.begin(), points_.end(), same);
    }

    /** Ends and the points of splines that meet are joined, and an end on another curve is held on it. */
    void joints() {
        std::vector<Place> meeting = ends_;
        for (const auto &place : points_)
            if (bent_.contains(place.ref.entity))
                meeting.push_back(place);
        for (const auto &place : meeting) {
            const auto same = std::find_if(corners_.begin(), corners_.end(), [&](const Place &corner) { return length(corner.at - place.at) <= SAME; });
            if (same == corners_.end())
                corners_.push_back(place);
            else
                add("coincident", {same->ref, place.ref});
        }
        for (const auto &corner : corners_)
            for (const auto &entity : sketch_.entities) {
                if ((entity.kind != Kind::line && !is_round(entity)) || entity.construction || entity.id == corner.ref.entity)
                    continue;
                const auto curve = curve_of(entity);
                const double t = curve.nearest(corner.at);
                if (length(curve.at(t) - corner.at) <= SAME &&
                    (curve.closed() || (length(curve.at(curve.from) - corner.at) > SAME && length(curve.at(curve.to) - corner.at) > SAME)))
                    add("on", {corner.ref, {entity.id}});
            }
    }

    /** Lines and arcs that go on smoothly where they meet. */
    void tangents() {
        const auto way = [](const Entity &entity, Vec at) {
            const auto curve = curve_of(entity);
            return unit(curve.towards(length(curve.at(curve.from) - at) <= SAME ? curve.from : curve.to));
        };
        for (std::size_t i = 0; i < ends_.size(); ++i)
            for (std::size_t j = i + 1; j < ends_.size(); ++j) {
                if (ends_[i].ref.entity == ends_[j].ref.entity || length(ends_[i].at - ends_[j].at) > SAME)
                    continue;
                const auto &a = *sketch_.find(ends_[i].ref.entity), &b = *sketch_.find(ends_[j].ref.entity);
                if (a.kind == Kind::line && b.kind == Kind::line)
                    continue;
                const bool same_circle = is_round(a) && is_round(b) && length(Vec{a.numbers[0], a.numbers[1]} - Vec{b.numbers[0], b.numbers[1]}) <= SAME;
                if (!same_circle && std::abs(cross(way(a, ends_[i].at), way(b, ends_[j].at))) <= 1e-5)
                    add("tangent", {{a.id}, {b.id}});
            }
    }

    /** Circles and arcs about one centre. */
    void middles() {
        std::vector<const Place *> first;
        for (const auto &place : centres_) {
            if (!is_round(*sketch_.find(place.ref.entity)))
                continue;
            const auto same = std::find_if(first.begin(), first.end(), [&](const Place *one) { return length(one->at - place.at) <= SAME; });
            if (same == first.end())
                first.push_back(&place);
            else
                add("concentric", {{(*same)->ref.entity}, {place.ref.entity}});
        }
    }

    /** Lines on one line, square to each other, parallel, or at an angle to the first; never to the axes, as the shape can be turned. */
    void directions() {
        std::vector<const Entity *> apart, kinds; // one of each straight line, one of each direction
        for (const auto *line : lines_) {
            const auto curve = curve_of(*line);
            const auto way = unit(curve.along);
            const auto on_it = [&](const Entity *other) {
                const auto its = curve_of(*other);
                const auto along = unit(its.along);
                return std::abs(cross(along, curve.middle - its.middle)) <= SAME && std::abs(cross(along, curve.at(1) - its.middle)) <= SAME;
            };
            if (const auto same = std::find_if(apart.begin(), apart.end(), on_it); same != apart.end())
                add("collinear", {{(*same)->id}, {line->id}});
            else
                apart.push_back(line);
            const auto turned = [&](const Entity *other, bool square) {
                const auto its = unit(curve_of(*other).along);
                return std::abs(square ? dot(its, way) : cross(its, way)) <= SAME_WAY;
            };
            const auto parallel = std::find_if(kinds.begin(), kinds.end(), [&](const Entity *other) { return turned(other, false); });
            const auto square = std::find_if(kinds.begin(), kinds.end(), [&](const Entity *other) { return turned(other, true); });
            if (parallel != kinds.end())
                add("parallel", {{(*parallel)->id}, {line->id}});
            else if (square != kinds.end())
                add("perpendicular", {{(*square)->id}, {line->id}});
            else if (!kinds.empty()) {
                const auto its = curve_of(*kinds.front()).along;
                add("angle", {{kinds.front()->id}, {line->id}}, rounded(std::atan2(cross(its, way), dot(its, way)), 1e-9));
            }
            if (parallel == kinds.end())
                kinds.push_back(line);
        }
    }

    /** Equal radii and lengths, and one size for each. */
    void sizes() {
        const auto one_size = [&](const std::vector<const Entity *> &entities, const auto &size, const auto &type) {
            std::vector<const Entity *> first;
            for (const auto *entity : entities) {
                const auto same = std::find_if(first.begin(), first.end(), [&](const Entity *one) { return std::abs(size(*one) - size(*entity)) <= SAME; });
                if (same != first.end()) {
                    add("equal", {{(*same)->id}, {entity->id}});
                    continue;
                }
                first.push_back(entity);
                add(type(*entity), {{entity->id}}, size_of_length(size(*entity) * (entity->kind == Kind::circle ? 2 : 1)));
            }
        };
        one_size(rounds_, [](const Entity &round) { return round.numbers[2]; },
                 [](const Entity &round) { return round.kind == Kind::circle ? "diameter" : "radius"; });
        one_size(lines_, [](const Entity &line) { return length(curve_of(line).along); }, [](const Entity &) { return "length"; });
    }

    /** A point in the middle is halfway between two corners that face each other across it. */
    void about_the_middle() {
        const auto at = position(sketch_, middle_);
        if (middle_.spot != Spot::whole || !at)
            return;
        for (const auto &corner : corners_) {
            const auto across = vec(*at) * 2 - corner.at;
            const auto facing = std::find_if(corners_.begin(), corners_.end(), [&](const Place &other) { return length(other.at - across) <= SAME; });
            if (facing != corners_.end() && !(facing->ref == corner.ref)) {
                add("symmetric", {corner.ref, facing->ref, middle_});
                return;
            }
        }
    }

    /** The points that place something: one of each corner, the centres and the points that belong to no spline. */
    std::vector<Place> key_places(bool with_bent) const {
        auto places = corners_;
        if (!with_bent)
            std::erase_if(places, [&](const Place &place) { return bent_.contains(place.ref.entity); });
        places.insert(places.end(), centres_.begin(), centres_.end());
        for (const auto &place : points_)
            if (!bent_.contains(place.ref.entity))
                places.push_back(place);
        return places;
    }

    /** Distances of points from the longest line and from the longest one that is not parallel to it, as people measure. */
    void places() {
        const auto longest = [&](const Entity *but) {
            const Entity *best = nullptr;
            for (const auto *line : lines_)
                if (!line->construction && (!but || std::abs(cross(unit(curve_of(*but).along), unit(curve_of(*line).along))) > 0.1) &&
                    (!best || length(curve_of(*line).along) > length(curve_of(*best).along) + SAME))
                    best = line;
            return best;
        };
        const auto *first = longest(nullptr);
        const auto *second = first ? longest(first) : nullptr;
        for (const auto &place : key_places(false))
            for (const auto *line : {first, second})
                if (line && place.ref.entity != line->id) {
                    const auto curve = curve_of(*line);
                    const double off = std::abs(cross(unit(curve.along), place.at - curve.middle));
                    if (off <= SAME)
                        add("on", {place.ref, {line->id}});
                    else
                        add("distance", {place.ref, {line->id}}, size_of_length(off));
                }
    }

    /** Distances from three points that are far from each other: with them any shape keeps its form. */
    void distances() {
        ellipses();
        const auto all = key_places(true);
        if (all.empty())
            return;
        const auto farthest = [&](const auto &how_far) {
            return *std::max_element(all.begin(), all.end(), [&](const Place &a, const Place &b) { return how_far(a.at) < how_far(b.at) - SAME; });
        };
        const auto a = all.front();
        const auto b = farthest([&](Vec at) { return length(at - a.at); });
        const auto c = farthest([&](Vec at) { return std::abs(cross(unit(b.at - a.at), at - a.at)); });
        for (const auto &from : {a, b, c})
            for (const auto &place : all) {
                const double apart = length(place.at - from.at);
                if (place.ref == from.ref)
                    continue;
                if (apart <= SAME)
                    add("coincident", {from.ref, place.ref});
                else
                    add("distance", {from.ref, place.ref}, size_of_length(apart), true);
            }
    }

    /** The two diameters of an ellipse, and a point on it that keeps it from turning about its middle. */
    void ellipses() {
        std::vector<Entity> more;
        for (const auto &entity : sketch_.entities) {
            if (entity.kind != Kind::ellipse)
                continue;
            const auto curve = curve_of(entity);
            add("major_diameter", {{entity.id}}, size_of_length(2 * std::max(length(curve.along), length(curve.across))));
            add("minor_diameter", {{entity.id}}, size_of_length(2 * entity.numbers[4]));
            const auto at = curve.at(std::numbers::pi / 4);
            more.push_back({.id = entity.id, .kind = Kind::point, .numbers = {at.x, at.y}, .construction = true});
        }
        for (auto &point : more) {
            const auto ellipse = point.id;
            point.id = new_entity(sketch_, Kind::point);
            sketch_.entities.push_back(point);
            add("on", {{point.id}, {ellipse}});
            add_place(points_, {point.id, Spot::whole});
        }
    }

    Sketch sketch_;
    Ref middle_;
    std::vector<const Entity *> lines_, rounds_;
    std::vector<Place> ends_, centres_, points_;
    std::vector<Place> corners_; ///< One end of those that meet at each place.
    std::set<std::string> bent_; ///< The points of splines.
    std::vector<Constraint> rules_;
};

} // namespace

std::optional<HeldShape> held_shape(const Sketch &drawn, const Ref &middle) {
    Holder well(drawn, middle);
    well.choose_well();
    if (auto held = well.result())
        return HeldShape{std::move(*held), well.has_bent()};
    Holder as_one(drawn, middle);
    as_one.hold_as_one();
    if (auto held = as_one.result())
        return HeldShape{std::move(*held), true};
    return std::nullopt;
}

} // namespace sketch
