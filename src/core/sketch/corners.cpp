// The corners of a closed shape: finding them, naming them and the room that the sides leave them (R-SKT-034 to R-SKT-036).
#include "core/sketch/corners.h"

#include "core/sketch/corner_room.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace sketch {
namespace {

constexpr double NEAR = 1e-6; // mm: ends that are joined are this near after a solve

bool drawn(const Entity &entity) { return !entity.construction && (entity.kind == Kind::line || entity.kind == Kind::arc); }

Spot other(Spot spot) { return spot == Spot::start ? Spot::end : Spot::start; }

/** One line or arc of the outline, and the ends by which the way goes in and out of it. */
struct Step {
    const Entity *entity;
    Spot enter, leave;
};

/** The ends of drawn lines and arcs at a place, but one. */
std::vector<Ref> ends_at(const Sketch &sketch, Vec place, const Ref &but) {
    std::vector<Ref> found;
    for (const auto &entity : sketch.entities)
        if (drawn(entity))
            for (const Spot spot : {Spot::start, Spot::end})
                if (Ref ref{entity.id, spot}; ref != but && length(vec(*position(sketch, ref)) - place) <= NEAR)
                    found.push_back(ref);
    return found;
}

/** The construction point that a fillet put between two lines, held on both of them; empty when there is none. */
std::string fillet_point(const Sketch &sketch, const std::string &a, const std::string &b) {
    std::map<std::string, int> on;
    for (const auto &rule : sketch.constraints)
        if (rule.type == "on" && rule.refs.size() == 2 && (rule.refs[1].entity == a || rule.refs[1].entity == b))
            if (const auto *point = sketch.find(rule.refs[0].entity); point && point->kind == Kind::point && point->construction)
                if (++on[point->id] == 2)
                    return point->id;
    return {};
}

std::string letter_of(std::size_t index) {
    std::string out;
    for (auto left = index + 1; left > 0; left = (left - 1) / 26)
        out.insert(out.begin(), static_cast<char>('A' + (left - 1) % 26));
    return out;
}

/** The corners of a closed outline as they are drawn, each fillet a group of its own and the sharp ones one group. */
Corners drawn_corners(const Sketch &sketch, const std::vector<Step> &steps) {
    Corners shape;
    const auto n = steps.size();
    for (std::size_t k = 0; k < n; ++k) {
        const auto &step = steps[k], &next = steps[(k + 1) % n], &after = steps[(k + 2) % n];
        if (step.entity->kind != Kind::line)
            continue;
        if (next.entity->kind == Kind::line) {
            shape.corners.push_back({{}, {step.entity->id, step.leave}, {next.entity->id, next.enter}});
        } else if (after.entity->kind == Kind::line && after.entity != step.entity) {
            if (auto point = fillet_point(sketch, step.entity->id, after.entity->id); !point.empty())
                shape.corners.push_back({std::move(point), {step.entity->id, step.leave}, {after.entity->id, after.enter}, next.entity->id});
        }
    }
    return shape;
}

/** Clockwise from the top left corner. */
void clockwise(const Sketch &sketch, Corners &shape) {
    double area = 0;
    const auto n = shape.corners.size();
    for (std::size_t i = 0; i < n; ++i)
        area += cross(corner_place(sketch, shape.corners[i]), corner_place(sketch, shape.corners[(i + 1) % n]));
    if (area > 0) {
        std::reverse(shape.corners.begin(), shape.corners.end());
        for (auto &corner : shape.corners)
            std::swap(corner.in, corner.out);
    }
    std::size_t first = 0;
    for (std::size_t i = 1; i < n; ++i) {
        const auto at = corner_place(sketch, shape.corners[i]), best = corner_place(sketch, shape.corners[first]);
        if (at.y > best.y + NEAR || (std::abs(at.y - best.y) <= NEAR && at.x < best.x))
            first = i;
    }
    std::rotate(shape.corners.begin(), shape.corners.begin() + static_cast<std::ptrdiff_t>(first), shape.corners.end());
}

/** The sharp corners in one group, each fillet in one of its own, lettered in the order of the corners. */
void group_drawn(const Sketch &sketch, Corners &shape) {
    std::string sharp;
    for (auto &corner : shape.corners) {
        if (corner.piece.empty() && !sharp.empty()) {
            corner.group = sharp;
            continue;
        }
        corner.group = letter_of(shape.groups.size());
        CornerGroup group{corner.group};
        if (corner.piece.empty()) {
            sharp = corner.group;
        } else {
            const auto *arc = sketch.find(corner.piece);
            group.finish = Finish::round;
            group.size = arc->numbers[2];
            for (const auto &rule : sketch.constraints)
                if (rule.type == "radius" && rule.refs.size() == 1 && rule.refs[0].entity == corner.piece)
                    group.rule = rule.id;
        }
        shape.groups.push_back(std::move(group));
    }
}

} // namespace

const CornerGroup *group_of(const Corners &shape, const std::string &letter) {
    const auto found = std::find_if(shape.groups.begin(), shape.groups.end(), [&](const CornerGroup &group) { return group.letter == letter; });
    return found == shape.groups.end() ? nullptr : &*found;
}

double applied(const CornerGroup &group) {
    if (group.finish == Finish::sharp)
        return 0;
    return group.largest ? std::min(*group.largest, group.size) : group.size;
}

/** Whether everything a shape names is there. */
bool corners_whole(const Sketch &sketch, const Corners &shape) {
    const auto is = [&](const std::string &id, Kind kind) {
        const auto *entity = sketch.find(id);
        return entity && entity->kind == kind;
    };
    return std::all_of(shape.corners.begin(), shape.corners.end(), [&](const Corner &corner) {
        return is(corner.point, Kind::point) && is(corner.in.entity, Kind::line) && is(corner.out.entity, Kind::line) &&
               (corner.piece.empty() || sketch.find(corner.piece)) && (corner.help.empty() || is(corner.help, Kind::arc)) &&
               group_of(shape, corner.group);
    });
}

Vec corner_place(const Sketch &sketch, const Corner &corner) {
    if (const auto *point = sketch.find(corner.point); point && point->kind == Kind::point)
        return {point->numbers[0], point->numbers[1]};
    return vec(*position(sketch, corner.in));
}

FoundCorners find_corners(const Sketch &sketch, const std::string &entity) {
    for (std::size_t i = 0; i < sketch.corners.size(); ++i) {
        const auto &shape = sketch.corners[i];
        const bool names = std::any_of(shape.corners.begin(), shape.corners.end(), [&](const Corner &corner) {
            return corner.point == entity || corner.piece == entity || corner.help == entity || corner.in.entity == entity || corner.out.entity == entity;
        });
        if (names && corners_whole(sketch, shape))
            return {Outline::closed, shape, i};
    }
    const auto *first = sketch.find(entity);
    if (!first || !drawn(*first))
        return {};
    std::vector<Step> steps{{first, Spot::start, Spot::end}};
    bool closed = false;
    while (steps.size() <= sketch.entities.size()) {
        const auto &step = steps.back();
        const Ref leaving{step.entity->id, step.leave};
        const auto next = ends_at(sketch, vec(*position(sketch, leaving)), leaving);
        if (next.size() != 1)
            break;
        if (next[0].entity == first->id) {
            closed = next[0].spot == Spot::start && steps.size() > 1;
            break;
        }
        steps.push_back({sketch.find(next[0].entity), next[0].spot, other(next[0].spot)});
    }
    if (!closed) {
        const Ref back{first->id, Spot::start};
        const bool chain = steps.size() > 1 || !ends_at(sketch, vec(*position(sketch, back)), back).empty();
        return {chain ? Outline::open : Outline::none};
    }
    auto shape = drawn_corners(sketch, steps);
    if (shape.corners.size() < 3)
        return {};
    clockwise(sketch, shape);
    group_drawn(sketch, shape);
    return {Outline::closed, std::move(shape)};
}

std::vector<std::string> corner_names(const Sketch &sketch, const Corners &shape) {
    std::vector<std::string> names;
    const auto n = shape.corners.size();
    if (n == 4) {
        Vec middle{0, 0};
        for (const auto &corner : shape.corners)
            middle = middle + corner_place(sketch, corner) * 0.25;
        for (const auto &corner : shape.corners) {
            const auto at = corner_place(sketch, corner);
            names.push_back(std::string(at.y > middle.y ? "top " : "bottom ") + (at.x < middle.x ? "left" : "right"));
        }
        if (std::set<std::string>(names.begin(), names.end()).size() == n)
            return names;
        names.clear();
    }
    for (std::size_t i = 0; i < n; ++i)
        names.push_back("corner " + std::to_string(i + 1));
    return names;
}

std::vector<std::string> presets(const Sketch &sketch, const Corners &shape) {
    if (corner_names(sketch, shape).front() == "top left")
        return {"all", "top_bottom", "left_right", "diagonals", "each"};
    return {"all", "each"};
}

std::string where(const Sketch &sketch, const Corners &shape, const std::string &letter) {
    const auto names = corner_names(sketch, shape);
    std::set<std::string> in;
    for (std::size_t i = 0; i < shape.corners.size(); ++i)
        if (shape.corners[i].group == letter)
            in.insert(names[i]);
    if (in.size() == names.size())
        return "all";
    const std::pair<std::set<std::string>, const char *> sides[] = {
        {{"top left", "top right"}, "top"},         {{"bottom left", "bottom right"}, "bottom"}, {{"top left", "bottom left"}, "left"},
        {{"top right", "bottom right"}, "right"},   {{"top left", "bottom right"}, "diagonal"}, {{"top right", "bottom left"}, "diagonal"}};
    for (const auto &[corners, word] : sides)
        if (in == corners)
            return word;
    std::string out;
    for (std::size_t i = 0; i < shape.corners.size(); ++i)
        if (shape.corners[i].group == letter)
            out += (out.empty() ? "" : ", ") + names[i];
    return out;
}

std::optional<Misfit> misfit(const Sketch &sketch, const Corners &shape, const std::string &letter, Finish finish, double size,
                             const std::function<double(double)> &step) {
    const Room room(sketch, shape);
    std::vector<std::pair<Finish, double>> asked;
    for (const auto &corner : shape.corners) {
        const auto *group = group_of(shape, corner.group);
        asked.push_back(corner.group == letter ? std::pair{finish, finish == Finish::sharp ? 0.0 : size}
                                               : std::pair{group->finish, applied(*group)});
    }
    Misfit out{.largest = INFINITY, .corners = {}, .sides = {}};
    for (const auto &side : room.sides) {
        double taken = 0, other = 0, each = 0;
        for (const auto end : {side.from, side.to}) {
            if (!end)
                continue;
            const auto &[how, value] = asked[*end];
            const double take = room.take(*end, how, value);
            taken += take;
            if (shape.corners[*end].group == letter)
                each += room.take(*end, how, 1);
            else
                other += take;
        }
        if (each > 0)
            out.largest = std::min(out.largest, std::max(0.0, (side.length - other) / each));
        if (taken <= side.length + NEAR)
            continue;
        out.sides.push_back(side.line);
        for (const auto end : {side.from, side.to})
            if (end && shape.corners[*end].group == letter &&
                std::find(out.corners.begin(), out.corners.end(), *end) == out.corners.end())
                out.corners.push_back(*end);
    }
    if (out.sides.empty())
        return std::nullopt;
    std::sort(out.corners.begin(), out.corners.end());
    out.largest = step(std::isfinite(out.largest) ? out.largest : 0);
    return out;
}

bool corners_limited(const Sketch &sketch) {
    return std::any_of(sketch.corners.begin(), sketch.corners.end(), [](const Corners &shape) {
        return std::any_of(shape.groups.begin(), shape.groups.end(), [](const CornerGroup &group) { return group.largest.has_value(); });
    });
}

namespace {

/**
 * Whether the corners still cut off what lies between their sides: after a large change of a size the solver can also meet the
 * rules with an arc on the far side of its corner, or with the long way round.
 */
bool corners_inside(const Sketch &sketch, const Corners &shape, const Room &room) {
    for (std::size_t i = 0; i < shape.corners.size(); ++i) {
        const auto &corner = shape.corners[i];
        if (corner.piece.empty())
            continue;
        const auto place = corner_place(sketch, corner);
        for (const auto &[end, way] : {std::pair{&corner.in, &room.in[i]}, std::pair{&corner.out, &room.out[i]}})
            if (dot(vec(*position(sketch, *end)) - place, *way) < -NEAR)
                return false;
        const auto *piece = sketch.find(corner.piece);
        if (piece->kind != Kind::arc)
            continue;
        const auto &arc = piece->numbers;
        const double turn = std::remainder(arc[4] - arc[3], 2 * std::numbers::pi); // below 0: more than half a turn
        if (turn < 0 || dot(Vec{arc[0], arc[1]} - place, room.in[i] + room.out[i]) < 0)
            return false;
    }
    return true;
}

} // namespace

bool corners_fit(const Sketch &sketch) {
    for (const auto &shape : sketch.corners) {
        if (!corners_whole(sketch, shape))
            continue;
        const Room room(sketch, shape);
        if (!corners_inside(sketch, shape, room))
            return false;
        for (const auto &side : room.sides) {
            double taken = 0;
            for (const auto end : {side.from, side.to})
                if (end) {
                    const auto *group = group_of(shape, shape.corners[*end].group);
                    taken += room.take(*end, group->finish, applied(*group));
                }
            if (taken > side.length + NEAR)
                return false;
        }
    }
    return true;
}

} // namespace sketch
