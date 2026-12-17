// The corners of a shape built afresh from their points: rounds, chamfers and sharp corners, and their rules (R-SKT-034 C2, C8).
#include "core/sketch/corner_room.h"
#include "core/sketch/corners.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <numbers>
#include <optional>
#include <set>
#include <tuple>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace sketch {
namespace {

constexpr double FULL = 1e-7; // mm: corners that leave less of a side than this take all of it

Entity &entity_in(Sketch &sketch, const std::string &id) {
    return *std::find_if(sketch.entities.begin(), sketch.entities.end(), [&](const Entity &entity) { return entity.id == id; });
}

/** The numbers of an arc about `middle` from `a` to `b` the short way; whether it starts at `a`. */
bool arc_between(Vec middle, Vec a, Vec b, std::vector<double> &numbers) {
    const bool from_a = cross(a - middle, b - middle) > 0;
    const auto first = from_a ? a : b, last = from_a ? b : a;
    const double start = std::atan2(first.y - middle.y, first.x - middle.x);
    double end = std::atan2(last.y - middle.y, last.x - middle.x);
    while (end <= start)
        end += 2 * std::numbers::pi;
    numbers = {middle.x, middle.y, length(a - middle), start, end};
    return from_a;
}

/** The ends of a line by the corners they are at; the end itself where there is no corner. */
struct LineEnds {
    Ref start, end;
};

/** Takes out what joined the lines at the corners, and puts what named their ends on the corner points. */
void free_corners(Sketch &sketch, const Corners &shape) {
    const auto at_corner = [&](const Constraint &rule) {
        for (const auto &corner : shape.corners) {
            const Ref point{corner.point, Spot::whole};
            const auto here = [&](const Ref &ref) { return ref == corner.in || ref == corner.out || ref == point; };
            if (rule.type == "coincident" && rule.refs.size() == 2 && here(rule.refs[0]) && here(rule.refs[1]))
                return true;
            if (rule.type == "on" && rule.refs.size() == 2 && rule.refs[0] == point &&
                (rule.refs[1].entity == corner.in.entity || rule.refs[1].entity == corner.out.entity))
                return true;
        }
        return false;
    };
    std::erase_if(sketch.constraints, at_corner);
    for (auto &rule : sketch.constraints)
        for (auto &ref : rule.refs)
            for (const auto &corner : shape.corners)
                if (ref == corner.in || ref == corner.out)
                    ref = {corner.point, Spot::whole};
    std::vector<Constraint> kept;
    for (auto &rule : sketch.constraints) {
        const bool joins = rule.type == "coincident" && rule.refs.size() == 2;
        const bool again = joins && std::any_of(kept.begin(), kept.end(), [&](const Constraint &other) {
            return other.type == "coincident" && (other.refs == rule.refs || (other.refs[0] == rule.refs[1] && other.refs[1] == rule.refs[0]));
        });
        if (!joins || (rule.refs[0] != rule.refs[1] && !again))
            kept.push_back(std::move(rule));
    }
    sketch.constraints = std::move(kept);
}

/** Puts what is known about the whole of a side that gets shorter on the points at its ends, as the fillet does. */
void move_side_rules(Sketch &sketch, const std::string &line, const LineEnds &ends) {
    const Ref whole{line, Spot::whole};
    std::vector<Constraint> extra;
    for (auto &rule : sketch.constraints) {
        const auto named = std::find(rule.refs.begin(), rule.refs.end(), whole);
        if (named == rule.refs.end())
            continue;
        if (rule.type == "length") {
            rule.type = "distance";
            rule.refs = {ends.start, ends.end};
        } else if ((rule.type == "horizontal_distance" || rule.type == "vertical_distance") && rule.refs.size() == 1) {
            rule.refs = {ends.start, ends.end};
        } else if (rule.type == "midpoint") {
            const auto middle = rule.refs[named == rule.refs.begin() ? 1 : 0];
            rule.type = "symmetric";
            rule.refs = {ends.start, ends.end, middle};
        } else if (rule.type == "lock") {
            auto other = rule;
            rule.refs = {ends.start};
            rule.locked.resize(2);
            other.refs = {ends.end};
            other.locked.erase(other.locked.begin(), other.locked.begin() + 2);
            extra.push_back(std::move(other));
        }
    }
    for (auto &rule : extra) {
        rule.id = new_rule(sketch);
        sketch.constraints.push_back(std::move(rule));
    }
}

/** What a corner is made of, and the ends of it on its two sides. */
struct Built {
    Ref at_in, at_out; ///< Where it meets the line before it and the one after it.
    std::string measured; ///< What its group's dimension and equal rules name: the arc, or the chamfer's construction arc.
};

/// The solver meets a radius within 1e-6 and the last digits differ from one compiler to the next; the radius of a corner is
/// the size its group was given, so a radius that is as good as that takes it exactly (52.5, not 52.49999999999999). That
/// holds for every arc of the group: the one its dimension names and those its equal rules tie to it.
void snap_radii(Sketch &sketch, const Corners &shape) {
    for (const auto &group : shape.groups) {
        if (group.finish == Finish::sharp)
            continue;
        const auto rule = std::find_if(sketch.constraints.begin(), sketch.constraints.end(), [&](const Constraint &one) { return one.id == group.rule; });
        if (rule == sketch.constraints.end() || rule->type != "radius" || rule->refs.size() != 1 || !rule->value)
            continue;
        const double size = *rule->value;
        std::set<std::string> tied{rule->refs[0].entity};
        for (bool more = true; more;) {
            more = false;
            for (const auto &equal : sketch.constraints)
                if (equal.type == "equal" && equal.refs.size() == 2 && equal.refs[0].spot == Spot::whole && equal.refs[1].spot == Spot::whole &&
                    tied.contains(equal.refs[0].entity) != tied.contains(equal.refs[1].entity)) {
                    tied.insert(equal.refs[0].entity);
                    tied.insert(equal.refs[1].entity);
                    more = true;
                }
        }
        for (auto &arc : sketch.entities)
            if ((arc.kind == Kind::arc || arc.kind == Kind::circle) && tied.contains(arc.id) && arc.numbers.size() > 2 &&
                std::abs(arc.numbers[2] - size) < 1e-6)
                arc.numbers[2] = size;
    }
}

} // namespace

Edit build_corners(const Sketch &sketch, Corners wanted, std::optional<std::size_t> kept) {
    if (!corners_whole(sketch, wanted) && !std::all_of(wanted.corners.begin(), wanted.corners.end(), [&](const Corner &corner) {
            return sketch.find(corner.in.entity) && sketch.find(corner.out.entity);
        }))
        return Refused{"This shape has changed; pick it again"};
    Edited out{sketch};
    auto &made = out.sketch;
    std::map<std::string, Constraint> before;
    for (const auto &rule : sketch.constraints)
        before.emplace(rule.id, rule);
    std::vector<std::string> touched, old;
    std::map<std::string, Kind> reusable; // pieces that may keep their IDs
    for (auto &corner : wanted.corners) {
        if (corner.point.empty() || !made.find(corner.point)) {
            const auto place = corner_place(sketch, corner);
            corner.point = new_entity(made, Kind::point);
            made.entities.push_back({corner.point, Kind::point, {place.x, place.y}, true});
        }
        touched.push_back(corner.point);
        for (auto *piece : {&corner.piece, &corner.help})
            if (!piece->empty()) {
                if (const auto *entity = sketch.find(*piece)) {
                    old.push_back(*piece);
                    reusable.emplace(*piece, entity->kind);
                }
                piece->clear();
            }
    }
    drop(out, old);
    free_corners(made, wanted);
    out.removed = 0; // what held the old corners is made again

    // The sides go from corner point to corner point again, drawn.
    std::map<std::string, LineEnds> lines;
    for (const auto &corner : wanted.corners)
        for (const auto *end : {&corner.in, &corner.out}) {
            auto &ends = lines.try_emplace(end->entity, LineEnds{{end->entity, Spot::start}, {end->entity, Spot::end}}).first->second;
            (end->spot == Spot::start ? ends.start : ends.end) = {corner.point, Spot::whole};
        }
    for (const auto &corner : wanted.corners) {
        const auto place = corner_place(made, corner);
        for (const auto *end : {&corner.in, &corner.out}) {
            auto &line = entity_in(made, end->entity);
            const std::size_t first = end->spot == Spot::start ? 0 : 2;
            line.numbers[first] = place.x;
            line.numbers[first + 1] = place.y;
            line.construction = false;
        }
    }
    const Room room(made, wanted);
    const auto finish_of = [&](const Corner &corner) { return group_of(wanted, corner.group)->finish; };
    const auto size_of = [&](const Corner &corner) { return applied(*group_of(wanted, corner.group)); };
    for (const auto &[line, ends] : lines) {
        const bool shorter = std::any_of(wanted.corners.begin(), wanted.corners.end(), [&](const Corner &corner) {
            return (corner.in.entity == line || corner.out.entity == line) && finish_of(corner) != Finish::sharp;
        });
        if (shorter)
            move_side_rules(made, line, ends);
    }
    std::set<std::string> full;
    for (const auto &side : room.sides) {
        double taken = 0;
        for (const auto end : {side.from, side.to})
            if (end)
                taken += room.take(*end, finish_of(wanted.corners[*end]), size_of(wanted.corners[*end]));
        if (taken > 0 && taken >= side.length - FULL)
            full.insert(side.line);
    }

    const auto rule = [&](const char *type, std::vector<Ref> refs, std::optional<double> value = {}) {
        made.constraints.push_back({new_rule(made), type, std::move(refs), value, {}, true});
    };
    const auto piece_id = [&](Kind kind) {
        for (auto found = reusable.begin(); found != reusable.end(); ++found)
            if (found->second == kind) {
                auto id = found->first;
                reusable.erase(found);
                return id;
            }
        return new_entity(made, kind);
    };
    std::vector<Built> built;
    for (std::size_t i = 0; i < wanted.corners.size(); ++i) {
        auto &corner = wanted.corners[i];
        const Ref point{corner.point, Spot::whole};
        const auto finish = finish_of(corner);
        const double take = room.take(i, finish, size_of(corner));
        const auto place = corner_place(made, corner);
        const auto a = place + room.in[i] * take, b = place + room.out[i] * take;
        Built now{.at_in = point, .at_out = point, .measured = {}};
        if (finish == Finish::round) {
            const double half = std::atan(room.half_tan[i]);
            const auto middle = place + unit(room.in[i] + room.out[i]) * (size_of(corner) / std::sin(half));
            corner.piece = piece_id(Kind::arc);
            Entity arc{corner.piece, Kind::arc, {}};
            const bool from_a = arc_between(middle, a, b, arc.numbers);
            made.entities.push_back(std::move(arc));
            now = {{corner.piece, from_a ? Spot::start : Spot::end}, {corner.piece, from_a ? Spot::end : Spot::start}, corner.piece};
        } else if (finish == Finish::chamfer) {
            corner.piece = piece_id(Kind::line);
            corner.help = new_entity(made, Kind::arc);
            made.entities.push_back({corner.piece, Kind::line, {a.x, a.y, b.x, b.y}});
            Entity help{corner.help, Kind::arc, {}, true};
            const bool from_a = arc_between(place, a, b, help.numbers);
            made.entities.push_back(std::move(help));
            rule("coincident", {{corner.help, Spot::center}, point});
            rule("coincident", {{corner.piece, Spot::start}, {corner.help, from_a ? Spot::start : Spot::end}});
            rule("coincident", {{corner.piece, Spot::end}, {corner.help, from_a ? Spot::end : Spot::start}});
            now = {{corner.piece, Spot::start}, {corner.piece, Spot::end}, corner.help};
        }
        for (const auto &[end, piece_end, along] : {std::tuple{corner.in, now.at_in, a}, std::tuple{corner.out, now.at_out, b}}) {
            touched.push_back(end.entity);
            if (finish == Finish::sharp || full.contains(end.entity)) {
                rule("coincident", {end, point});
            } else {
                auto &line = entity_in(made, end.entity);
                const std::size_t first = end.spot == Spot::start ? 0 : 2;
                line.numbers[first] = along.x;
                line.numbers[first + 1] = along.y;
                rule("coincident", {end, piece_end});
                rule("on", {point, {end.entity, Spot::whole}});
            }
            if (finish == Finish::round)
                rule("tangent", {{end.entity, Spot::whole}, {corner.piece, Spot::whole}});
        }
        if (!corner.piece.empty())
            touched.push_back(corner.piece);
        if (!corner.help.empty())
            touched.push_back(corner.help);
        built.push_back(now);
    }
    // A side that the corners take all of carries them as a construction line; they meet on it.
    for (const auto &side : room.sides) {
        if (!full.contains(side.line))
            continue;
        entity_in(made, side.line).construction = true;
        const auto join = [&](std::optional<std::size_t> corner, bool leaving) -> std::optional<Ref> {
            if (!corner)
                return std::nullopt;
            return leaving ? built[*corner].at_out : built[*corner].at_in;
        };
        const auto first = join(side.from, true), second = join(side.to, false);
        if (first && second) {
            rule("coincident", {*first, *second});
            if (first->entity != wanted.corners[*side.from].point && second->entity != wanted.corners[*side.to].point)
                rule("on", {*first, {side.line, Spot::whole}});
        } else {
            const auto &corner = wanted.corners[side.from ? *side.from : *side.to];
            const auto &end = side.from ? corner.out : corner.in;
            rule("coincident", {*(first ? first : second), {end.entity, end.spot == Spot::start ? Spot::end : Spot::start}});
        }
    }
    // One dimension and the equal rules of each group.
    std::erase_if(wanted.groups, [&](const CornerGroup &group) {
        return std::none_of(wanted.corners.begin(), wanted.corners.end(), [&](const Corner &corner) { return corner.group == group.letter; });
    });
    for (auto &group : wanted.groups) {
        if (group.finish == Finish::sharp)
            continue;
        std::vector<std::string> members;
        for (std::size_t i = 0; i < wanted.corners.size(); ++i)
            if (wanted.corners[i].group == group.letter)
                members.push_back(built[i].measured);
        const bool taken = std::any_of(made.constraints.begin(), made.constraints.end(), [&](const Constraint &one) { return one.id == group.rule; });
        if (group.rule.empty() || taken)
            group.rule = new_rule(made);
        Constraint size{group.rule, "radius", {{members[0], Spot::whole}}, applied(group), {}, true};
        if (const auto was = before.find(group.rule); was != before.end())
            size.label = was->second.label;
        made.constraints.push_back(std::move(size));
        for (std::size_t k = 1; k < members.size(); ++k)
            rule("equal", {{members[0], Spot::whole}, {members[k], Spot::whole}});
    }
    if (kept && *kept < made.corners.size())
        made.corners[*kept] = wanted;
    else
        made.corners.push_back(wanted);
    out.entities = touched;
    if (!settle(out, touched))
        return Refused{"The rules of this sketch don't allow these corners"};
    snap_radii(out.sketch, wanted);
    return out;
}

std::variant<Sketch, std::string> flatten_corners(const Sketch &sketch) {
    auto made = sketch;
    for (std::size_t i = 0; i < made.corners.size(); ++i) {
        if (!corners_whole(made, made.corners[i]))
            continue;
        auto sharp = made.corners[i];
        const auto groups = sharp.groups;
        for (auto &group : sharp.groups)
            group.finish = Finish::sharp;
        auto flat = build_corners(made, sharp, i);
        if (auto *refused = std::get_if<Refused>(&flat))
            return refused->why;
        made = std::get<Edited>(std::move(flat)).sketch;
        made.corners[i].groups = groups;
    }
    return made;
}

std::variant<Sketch, std::string> refit_corners(const Sketch &sketch, const std::function<double(double)> &step) {
    auto made = sketch;
    std::erase_if(made.corners, [&](const Corners &shape) { return !corners_whole(made, shape); });
    for (std::size_t i = 0; i < made.corners.size(); ++i) {
        auto shape = made.corners[i];
        for (auto &group : shape.groups)
            group.largest.reset();
        for (std::size_t g = 0; g < shape.groups.size(); ++g) {
            auto &group = shape.groups[g];
            if (group.finish == Finish::sharp)
                continue;
            auto so_far = shape; // the groups after this one wait for their turn
            for (std::size_t later = g + 1; later < so_far.groups.size(); ++later)
                so_far.groups[later].finish = Finish::sharp;
            if (const auto wrong = misfit(made, so_far, group.letter, group.finish, group.size, step))
                group.largest = wrong->largest;
        }
        auto fitted = build_corners(made, shape, i);
        if (auto *refused = std::get_if<Refused>(&fitted))
            return refused->why;
        made = std::get<Edited>(std::move(fitted)).sketch;
    }
    return made;
}

} // namespace sketch
