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
    drop_repeated_joins(sketch, [](const Constraint &) { return true; });
}

/** The corner of a sketch that has a point; null when there is none. */
const Corner *corner_at(const Sketch &sketch, const std::string &point) {
    for (const auto &shape : sketch.corners)
        for (const auto &corner : shape.corners)
            if (corner.point == point)
                return &corner;
    return nullptr;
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

/** The state the steps of build_corners share. */
struct Work {
    Edited out;
    Sketch &made = out.sketch;
    Corners wanted;
    std::map<std::string, Constraint> before; ///< The rules as they were, for the labels of the size rules.
    std::vector<std::string> touched, old;
    std::vector<std::map<Kind, std::string>> own; ///< The pieces that each corner had: it keeps their IDs (R-SKT-034 C10).
    std::map<std::string, LineEnds> lines;
    std::set<std::string> full; ///< The sides the corners take all of.
    std::vector<Built> built;

    Work(const Sketch &sketch, Corners shape) : out{sketch}, wanted(std::move(shape)) {}
    Work(const Work &) = delete;
    Work &operator=(const Work &) = delete;

    Finish finish_of(const Corner &corner) const { return group_of(wanted, corner.group)->finish; }
    double size_of(const Corner &corner) const { return applied(*group_of(wanted, corner.group)); }
    void rule(const char *type, std::vector<Ref> refs, std::optional<double> value = {}) {
        made.constraints.push_back({new_rule(made), type, std::move(refs), value, {}, true});
    }
    /** An ID for a piece of this kind at a corner: the one it had, else a new one; never that of another corner. */
    std::string piece_id(std::size_t corner, Kind kind) {
        const auto had = own[corner].find(kind);
        return had != own[corner].end() && !made.find(had->second) ? had->second : new_entity(made, kind);
    }
};

/**
 * Gives each corner a point, takes the old pieces out and frees what held the old corners. What a corner was made of is in
 * the sketch, or, while the corners were sharp for a change, in `was`, the sketch before that.
 */
void take_old_pieces(Work &work, const Sketch &sketch, const Sketch &was) {
    auto &made = work.made;
    for (const auto &rule : sketch.constraints)
        work.before.emplace(rule.id, rule);
    for (auto &corner : work.wanted.corners) {
        if (corner.point.empty() || !made.find(corner.point)) {
            const auto place = corner_place(sketch, corner);
            corner.point = new_entity(made, Kind::point);
            made.entities.push_back({corner.point, Kind::point, {place.x, place.y}, true});
        }
        work.touched.push_back(corner.point);
        auto &own = work.own.emplace_back();
        for (auto *piece : {&corner.piece, &corner.help}) {
            if (const auto *entity = sketch.find(*piece)) {
                work.old.push_back(*piece);
                own.emplace(entity->kind, *piece);
            }
            piece->clear();
        }
        if (const auto *before = corner_at(was, corner.point); before && own.empty())
            for (const auto *piece : {&before->piece, &before->help})
                if (const auto *entity = was.find(*piece))
                    own.emplace(entity->kind, *piece);
    }
    drop(work.out, work.old);
    free_corners(made, work.wanted);
    work.out.removed = 0; // what held the old corners is made again
}

/** The sides go from corner point to corner point again, drawn. */
void rejoin_sides(Work &work) {
    for (const auto &corner : work.wanted.corners)
        for (const auto *end : {&corner.in, &corner.out}) {
            auto &ends = work.lines.try_emplace(end->entity, LineEnds{{end->entity, Spot::start}, {end->entity, Spot::end}}).first->second;
            (end->spot == Spot::start ? ends.start : ends.end) = {corner.point, Spot::whole};
        }
    for (const auto &corner : work.wanted.corners) {
        const auto place = corner_place(work.made, corner);
        for (const auto *end : {&corner.in, &corner.out}) {
            auto &line = entity_in(work.made, end->entity);
            const std::size_t first = end->spot == Spot::start ? 0 : 2;
            line.numbers[first] = place.x;
            line.numbers[first + 1] = place.y;
            line.construction = false;
        }
    }
}

/** Moves what is known about the sides that get shorter to their ends, and finds the sides that the corners take all of. */
void shorten_sides(Work &work, const Room &room) {
    const auto &wanted = work.wanted;
    for (const auto &[line, ends] : work.lines) {
        const bool shorter = std::any_of(wanted.corners.begin(), wanted.corners.end(), [&](const Corner &corner) {
            return (corner.in.entity == line || corner.out.entity == line) && work.finish_of(corner) != Finish::sharp;
        });
        if (shorter)
            move_side_rules(work.made, line, ends);
    }
    for (const auto &side : room.sides) {
        double taken = 0;
        for (const auto end : {side.from, side.to})
            if (end)
                taken += room.take(*end, work.finish_of(wanted.corners[*end]), work.size_of(wanted.corners[*end]));
        if (taken > 0 && taken >= side.length - FULL)
            work.full.insert(side.line);
    }
}

/** Builds the piece of one corner (an arc, a chamfer line and its construction arc, or none) and what ties it. */
Built build_piece(Work &work, const Room &room, std::size_t i, const Vec &a, const Vec &b, const Vec &place) {
    auto &made = work.made;
    auto &corner = work.wanted.corners[i];
    const Ref point{corner.point, Spot::whole};
    const auto finish = work.finish_of(corner);
    Built now{.at_in = point, .at_out = point, .measured = {}};
    if (finish == Finish::round) {
        const double half = std::atan(room.half_tan[i]);
        const auto middle = place + unit(room.in[i] + room.out[i]) * (work.size_of(corner) / std::sin(half));
        corner.piece = work.piece_id(i, Kind::arc);
        Entity arc{corner.piece, Kind::arc, {}};
        const bool from_a = arc_between(middle, a, b, arc.numbers);
        made.entities.push_back(std::move(arc));
        now = {{corner.piece, from_a ? Spot::start : Spot::end}, {corner.piece, from_a ? Spot::end : Spot::start}, corner.piece};
    } else if (finish == Finish::chamfer) {
        corner.piece = work.piece_id(i, Kind::line);
        corner.help = work.piece_id(i, Kind::arc);
        made.entities.push_back({corner.piece, Kind::line, {a.x, a.y, b.x, b.y}});
        Entity help{corner.help, Kind::arc, {}, true};
        const bool from_a = arc_between(place, a, b, help.numbers);
        made.entities.push_back(std::move(help));
        work.rule("coincident", {{corner.help, Spot::center}, point});
        work.rule("coincident", {{corner.piece, Spot::start}, {corner.help, from_a ? Spot::start : Spot::end}});
        work.rule("coincident", {{corner.piece, Spot::end}, {corner.help, from_a ? Spot::end : Spot::start}});
        now = {{corner.piece, Spot::start}, {corner.piece, Spot::end}, corner.help};
    }
    return now;
}

/** Builds the pieces of every corner and ties them to the sides. */
void build_pieces(Work &work, const Room &room) {
    auto &made = work.made;
    for (std::size_t i = 0; i < work.wanted.corners.size(); ++i) {
        auto &corner = work.wanted.corners[i];
        const Ref point{corner.point, Spot::whole};
        const auto finish = work.finish_of(corner);
        const double take = room.take(i, finish, work.size_of(corner));
        const auto place = corner_place(made, corner);
        const auto a = place + room.in[i] * take, b = place + room.out[i] * take;
        const Built now = build_piece(work, room, i, a, b, place);
        for (const auto &[end, piece_end, along] : {std::tuple{corner.in, now.at_in, a}, std::tuple{corner.out, now.at_out, b}}) {
            work.touched.push_back(end.entity);
            if (finish == Finish::sharp || work.full.contains(end.entity)) {
                work.rule("coincident", {end, point});
            } else {
                auto &line = entity_in(made, end.entity);
                const std::size_t first = end.spot == Spot::start ? 0 : 2;
                line.numbers[first] = along.x;
                line.numbers[first + 1] = along.y;
                work.rule("coincident", {end, piece_end});
                work.rule("on", {point, {end.entity, Spot::whole}});
            }
            if (finish == Finish::round)
                work.rule("tangent", {{end.entity, Spot::whole}, {corner.piece, Spot::whole}});
        }
        if (!corner.piece.empty())
            work.touched.push_back(corner.piece);
        if (!corner.help.empty())
            work.touched.push_back(corner.help);
        work.built.push_back(now);
    }
}

/** A side that the corners take all of carries them as a construction line; they meet on it. */
void join_full_sides(Work &work, const Room &room) {
    for (const auto &side : room.sides) {
        if (!work.full.contains(side.line))
            continue;
        entity_in(work.made, side.line).construction = true;
        const auto join = [&](std::optional<std::size_t> corner, bool leaving) -> std::optional<Ref> {
            if (!corner)
                return std::nullopt;
            return leaving ? work.built[*corner].at_out : work.built[*corner].at_in;
        };
        const auto first = join(side.from, true), second = join(side.to, false);
        if (first && second) {
            work.rule("coincident", {*first, *second});
            if (first->entity != work.wanted.corners[*side.from].point && second->entity != work.wanted.corners[*side.to].point)
                work.rule("on", {*first, {side.line, Spot::whole}});
        } else {
            const auto &corner = work.wanted.corners[side.from ? *side.from : *side.to];
            const auto &end = side.from ? corner.out : corner.in;
            work.rule("coincident", {*(first ? first : second), {end.entity, end.spot == Spot::start ? Spot::end : Spot::start}});
        }
    }
}

/** One dimension and the equal rules of each group. */
void size_groups(Work &work) {
    auto &made = work.made;
    auto &wanted = work.wanted;
    std::erase_if(wanted.groups, [&](const CornerGroup &group) {
        return std::none_of(wanted.corners.begin(), wanted.corners.end(), [&](const Corner &corner) { return corner.group == group.letter; });
    });
    for (auto &group : wanted.groups) {
        if (group.finish == Finish::sharp)
            continue;
        std::vector<std::string> members;
        for (std::size_t i = 0; i < wanted.corners.size(); ++i)
            if (wanted.corners[i].group == group.letter)
                members.push_back(work.built[i].measured);
        const bool taken = std::any_of(made.constraints.begin(), made.constraints.end(), [&](const Constraint &one) { return one.id == group.rule; });
        if (group.rule.empty() || taken)
            group.rule = new_rule(made);
        Constraint size{group.rule, "radius", {{members[0], Spot::whole}}, applied(group), {}, true};
        if (const auto was = work.before.find(group.rule); was != work.before.end())
            size.label = was->second.label;
        made.constraints.push_back(std::move(size));
        for (std::size_t k = 1; k < members.size(); ++k)
            work.rule("equal", {{members[0], Spot::whole}, {members[k], Spot::whole}});
    }
}

/** Does what build_corners() does; `was` is the sketch as it was before its corners were made sharp for a change, else the same. */
Edit built_from(const Sketch &sketch, Corners wanted, std::optional<std::size_t> kept, const Sketch &was) {
    if (!corners_whole(sketch, wanted) && !std::all_of(wanted.corners.begin(), wanted.corners.end(), [&](const Corner &corner) {
            return sketch.find(corner.in.entity) && sketch.find(corner.out.entity);
        }))
        return Refused{"This shape has changed; pick it again"};
    Work work{sketch, std::move(wanted)};
    take_old_pieces(work, sketch, was);
    rejoin_sides(work);
    const Room room(work.made, work.wanted);
    shorten_sides(work, room);
    build_pieces(work, room);
    join_full_sides(work, room);
    size_groups(work);
    if (kept && *kept < work.made.corners.size())
        work.made.corners[*kept] = work.wanted;
    else
        work.made.corners.push_back(work.wanted);
    work.out.entities = work.touched;
    if (!settle(work.out, work.touched))
        return Refused{"The rules of this sketch don't allow these corners"};
    snap_radii(work.out.sketch, work.wanted);
    return std::move(work.out);
}

/** Builds the shape again from `shape` and takes the result into `made`; the reason when it is refused. */
std::optional<std::string> rebuild(Sketch &made, const Corners &shape, std::size_t i, const Sketch &was) {
    auto built = built_from(made, shape, i, was);
    if (auto *refused = std::get_if<Refused>(&built))
        return refused->why;
    made = std::get<Edited>(std::move(built)).sketch;
    return std::nullopt;
}

} // namespace

Edit build_corners(const Sketch &sketch, Corners wanted, std::optional<std::size_t> kept) {
    return built_from(sketch, std::move(wanted), kept, sketch);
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
        if (const auto why = rebuild(made, sharp, i, sketch))
            return *why;
        made.corners[i].groups = groups;
    }
    return made;
}

std::variant<Sketch, std::string> refit_corners(const Sketch &sketch, const Sketch &was, const std::function<double(double)> &step) {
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
        if (const auto why = rebuild(made, shape, i, was))
            return *why;
    }
    return made;
}

} // namespace sketch
