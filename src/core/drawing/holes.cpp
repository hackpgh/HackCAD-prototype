#include "core/drawing/holes.h"

#include "core/attach/attachment.h"
#include "core/drawing/dimension_layout.h"
#include "core/drawing/lines.h"
#include "core/eval/model_steps.h"
#include "core/features/hole_sizes.h"
#include "core/kernel/bores.h"
#include "core/sketch/dimensions.h"
#include "core/units.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

using eval::model_steps::reference;
using eval::model_steps::value;
using kernel::HollowWall;
using kernel::Vec3;

constexpr double PI = std::numbers::pi;
/** Lengths that differ by less are the same (mm), and directions whose product differs by less from 1. */
constexpr double SAME = 1e-4, STRAIGHT = 1e-6;
/** How far round the wall of a hole goes that no hole step made: a rounded inner corner or a notch goes less far. */
constexpr double ROUND = 1.5 * PI;
/** Whether a hole is open is looked at this far from its end and this near to its wall, in shares of its radius. */
constexpr double PAST = 0.05, BESIDE = 0.98;

double dot(const Vec3 &a, const Vec3 &b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
Vec3 plus(const Vec3 &a, const Vec3 &b, double times = 1) { return {a.x + b.x * times, a.y + b.y * times, a.z + b.z * times}; }
double length(const Vec3 &a) { return std::sqrt(dot(a, a)); }

using Steps = std::map<std::string, const eval::Step *>;

Steps hole_steps(const Evaluated &evaluated) {
    Steps steps;
    for (const auto &body : evaluated.plan.bodies)
        for (const auto &step : body.steps)
            if (step.type == "hole")
                steps.emplace(step.id, &step);
    return steps;
}

/** The thread of a step: its name and its diameter; nothing when it makes a plain hole or its size is not one of the library. */
std::optional<std::pair<std::string, double>> thread_of(const eval::Step &step) {
    if (reference(step, "kind") != "tapped")
        return std::nullopt;
    const auto *size = features::hole_size(reference(step, "size"));
    if (!size || size->insert)
        return std::nullopt;
    return std::pair{features::thread_name(*size) + (reference(step, "hand") == "left" ? " LH" : ""), size->nominal};
}

/** The name of the place in a hole step that a face belongs to, such as `pattern-1/2,1/hole-1/point-2`, with the step. */
std::optional<std::pair<std::string, const eval::Step *>> place_named(const std::string &path, const Steps &steps) {
    constexpr std::string_view POINT = "/point-";
    for (auto at = path.find(POINT); at != std::string::npos; at = path.find(POINT, at + 1)) {
        const auto before = path.find_last_of("/+", at - 1);
        const auto step = steps.find(path.substr(before == std::string::npos ? 0 : before + 1, at - (before == std::string::npos ? 0 : before + 1)));
        if (step == steps.end())
            continue;
        const auto joined = path.rfind('+', at);
        const auto begin = joined == std::string::npos ? 0 : joined + 1;
        const auto end = std::find_if(path.begin() + static_cast<std::ptrdiff_t>(at + POINT.size()), path.end(),
                                      [](char c) { return !std::isdigit(static_cast<unsigned char>(c)); });
        return std::pair{std::string(path.begin() + static_cast<std::ptrdiff_t>(begin), end), step->second};
    }
    return std::nullopt;
}

/** Whether two walls go round one axis. */
bool coaxial(const HollowWall &a, const HollowWall &b) {
    const auto apart = plus(b.at, a.at, -1);
    return std::abs(dot(a.axis, b.axis)) > 1 - STRAIGHT && length(plus(apart, a.axis, -dot(apart, a.axis))) < SAME;
}

/** A wall with its ends counted from a point along an axis that is parallel to its own. */
HollowWall seen_from(const HollowWall &wall, const Vec3 &at, const Vec3 &axis) {
    auto result = wall;
    const double begin = dot(plus(wall.at, at, -1), axis);
    result.at = plus(at, axis, 0);
    result.axis = axis;
    if (dot(wall.axis, axis) > 0) {
        result.from = begin + wall.from;
        result.to = begin + wall.to;
    } else {
        result.from = begin - wall.to;
        result.to = begin - wall.from;
        std::swap(result.radius, result.other);
    }
    return result;
}

double wide(const HollowWall &wall) { return std::max(wall.radius, wall.other); }

/** What is wider than the drilled part before one of its ends: a counterbore, or else a countersink. */
void add_head(Hole::End &end, const std::vector<HollowWall> &walls, double drilled, double middle, bool start, double reach) {
    const HollowWall *head = nullptr;
    for (const auto &wall : walls)
        if (wide(wall) > drilled + SAME && ((wall.from + wall.to) / 2 < middle) == start &&
            (!head || std::pair(!wall.cone, wide(wall)) > std::pair(!head->cone, wide(*head))))
            head = &wall;
    if (!head)
        return;
    end.widest = wide(*head);
    if (head->cone) {
        const double angle = 2 * std::atan2(std::abs(head->radius - head->other), head->to - head->from) * 180 / PI;
        end.size.more.push_back({.kind = "countersink", .value = 2 * end.widest, .angle = std::round(angle * 1e6) / 1e6});
    } else {
        end.size.more.push_back({.kind = "counterbore", .value = 2 * end.widest});
        end.size.more.push_back({.kind = "depth", .value = reach});
    }
}

/** A hole from its walls; nothing when none of them is a cylinder. */
std::optional<Hole> hole_from(std::vector<HollowWall> walls, const eval::Step *step) {
    const auto first = std::find_if(walls.begin(), walls.end(), [](const HollowWall &wall) { return !wall.cone; });
    if (first == walls.end())
        return std::nullopt;
    auto at = first->at;
    const auto axis = first->axis;
    Hole hole;
    if (step && reference(*step, "kind") == "slot") {
        for (const auto &wall : walls) { // the round end farthest from this one
            const auto apart = plus(plus(wall.at, first->at, -1), axis, -dot(plus(wall.at, first->at, -1), axis));
            if (length(apart) > hole.slot) {
                hole.slot = length(apart);
                at = plus(first->at, apart, 0.5);
            }
        }
        hole.slot += 2 * first->radius;
    }
    double drilled = 1e300;
    for (auto &wall : walls) {
        wall = seen_from(wall, at, axis);
        if (!wall.cone)
            drilled = std::min(drilled, wall.radius);
    }
    std::erase_if(walls, [&](const HollowWall &wall) { return wall.cone && wide(wall) < drilled + SAME; }); // the tip of a drill
    double from = 1e300, to = -1e300, bore_from = 1e300, bore_to = -1e300;
    for (const auto &wall : walls) {
        from = std::min(from, wall.from);
        to = std::max(to, wall.to);
        if (!wall.cone && wall.radius < drilled + SAME) {
            bore_from = std::min(bore_from, wall.from);
            bore_to = std::max(bore_to, wall.to);
        }
    }
    hole.at = plus(at, axis, from);
    hole.axis = axis;
    hole.length = to - from;
    hole.radius = drilled;
    for (auto *end : {&hole.start, &hole.beyond}) {
        end->widest = drilled;
        end->size = {.form = Measured::Form::diameter, .value = 2 * drilled};
        if (const auto thread = step ? thread_of(*step) : std::nullopt) {
            end->size.more.push_back({.kind = "thread", .text = thread->first});
            end->widest = hole.thread = thread->second / 2;
        }
        const bool start = end == &hole.start;
        add_head(*end, walls, drilled, (bore_from + bore_to) / 2, start, start ? bore_from - from : to - bore_to);
    }
    return hole;
}

/** The hole the other way round. */
void turn(Hole &hole) {
    hole.at = plus(hole.at, hole.axis, hole.length);
    hole.axis = {-hole.axis.x, -hole.axis.y, -hole.axis.z};
    std::swap(hole.open, hole.open_beyond);
    std::swap(hole.start, hole.beyond);
}

/** Looks whether both ends of holes are open; a hole that is open at one end starts there. */
void look_at_ends(std::vector<Hole> &holes, const kernel::Shape &shape) {
    constexpr std::size_t AROUND = 8;
    std::vector<Vec3> points;
    for (const auto &hole : holes) {
        const Vec3 other = std::abs(hole.axis.x) < 0.9 ? Vec3{1, 0, 0} : Vec3{0, 1, 0};
        auto x = plus(other, hole.axis, -dot(other, hole.axis));
        x = plus({}, x, 1 / length(x));
        const Vec3 y{hole.axis.y * x.z - hole.axis.z * x.y, hole.axis.z * x.x - hole.axis.x * x.z, hole.axis.x * x.y - hole.axis.y * x.x};
        for (const double along : {-PAST * hole.radius, hole.length + PAST * hole.radius})
            for (std::size_t i = 0; i < AROUND; ++i) {
                const double angle = 2 * PI * static_cast<double>(i) / AROUND, reach = BESIDE * hole.radius;
                points.push_back(plus(plus(plus(hole.at, hole.axis, along), x, reach * std::cos(angle)), y, reach * std::sin(angle)));
            }
    }
    const auto filled = kernel::filled(shape, points);
    if (!filled)
        return;
    const auto open = [&](std::size_t from) {
        const auto begin = filled->begin() + static_cast<std::ptrdiff_t>(from);
        return std::none_of(begin, begin + AROUND, [](bool one) { return one; });
    };
    for (std::size_t i = 0; i < holes.size(); ++i) {
        holes[i].open = open(2 * i * AROUND);
        holes[i].open_beyond = open((2 * i + 1) * AROUND);
        if (!holes[i].open && holes[i].open_beyond)
            turn(holes[i]);
    }
}

/** The walls that no hole step made, together where they are of one hole: round one axis, with no material between them. */
std::vector<std::vector<HollowWall>> sorted_out(const std::vector<HollowWall> &walls, const kernel::Shape &shape) {
    std::vector<std::vector<HollowWall>> axes;
    for (const auto &wall : walls) {
        const auto same = std::find_if(axes.begin(), axes.end(), [&](const auto &one) { return coaxial(one.front(), wall); });
        if (same == axes.end())
            axes.push_back({wall});
        else
            same->push_back(seen_from(wall, same->front().at, same->front().axis));
    }
    std::vector<std::vector<HollowWall>> holes;
    for (auto &axis : axes) {
        std::sort(axis.begin(), axis.end(), [](const HollowWall &a, const HollowWall &b) { return a.from < b.from; });
        double reached = -1e300;
        for (const auto &wall : axis) {
            bool apart = reached < -1e299;
            if (!apart && wall.from > reached + SAME) {
                const auto between = kernel::filled(shape, {plus(wall.at, wall.axis, (reached + wall.from) / 2)});
                apart = !between || between->front();
            }
            if (apart)
                holes.emplace_back();
            holes.back().push_back(wall);
            reached = std::max(reached, wall.to);
        }
    }
    std::erase_if(holes, [](const std::vector<HollowWall> &one) {
        double least = 1e300, sweep = 0;
        for (const auto &wall : one)
            if (!wall.cone)
                least = std::min(least, wall.radius);
        for (const auto &wall : one)
            if (!wall.cone && wall.radius < least + SAME)
                sweep += wall.sweep;
        return sweep < ROUND;
    });
    return holes;
}

std::string kind_of(const Measured &size, double slot) {
    const auto fixed = [](double number) {
        std::array<char, 32> text{};
        std::snprintf(text.data(), text.size(), " %.3f", number);
        return std::string(text.data());
    };
    std::string kind = slot > 0 ? "slot" + fixed(slot) : std::string("round");
    if (size.more.empty() || size.more.front().kind != "thread")
        kind += fixed(size.value);
    const auto allowed = [](const std::optional<tolerance::Tolerance> &one) { return one ? " " + json::write(tolerance::to_json(*one)) : std::string(); };
    kind += allowed(size.tolerance);
    for (const auto &extra : size.more)
        kind += " " + extra.kind + (extra.kind == "thread" ? " " + extra.text : fixed(extra.value)) + (extra.angle > 0 ? fixed(extra.angle) : "") +
                allowed(extra.tolerance);
    return kind;
}

} // namespace

Measured callout_of(const eval::Step &step) {
    Measured callout{.form = Measured::Form::diameter, .value = value(step, "diameter")};
    if (const auto thread = thread_of(step))
        callout.more.push_back({.kind = "thread", .text = thread->first});
    if (reference(step, "through") == "yes")
        callout.more.push_back({.kind = "through"});
    else
        callout.more.push_back({.kind = "depth", .value = value(step, "depth")});
    const auto kind = reference(step, "kind");
    if (kind == "counterbore") {
        callout.more.push_back({.kind = "counterbore", .value = value(step, "head")});
        callout.more.push_back({.kind = "depth", .value = value(step, "headDepth")});
    } else if (kind == "countersink") {
        callout.more.push_back({.kind = "countersink", .value = value(step, "head"), .angle = value(step, "sinkAngle")});
    }
    return callout;
}

// trace: R-MACH-002.C7
void take_tolerances(Measured &callout, const Feature &feature) {
    if (callout.more.empty() || callout.more.front().kind != "thread")
        callout.tolerance = tolerance::of(feature, "diameter", callout.value);
    bool in_head = false; // a depth after a head is that of the head
    for (auto &extra : callout.more) {
        const bool head = extra.kind == "counterbore" || extra.kind == "countersink";
        if (head)
            extra.tolerance = tolerance::of(feature, "head", extra.value);
        else if (extra.kind == "depth")
            extra.tolerance = tolerance::of(feature, in_head ? "headDepth" : "depth", extra.value);
        in_head = in_head || head;
    }
}

bool has_threads(const Evaluated &evaluated) {
    const auto steps = hole_steps(evaluated);
    return std::any_of(steps.begin(), steps.end(), [](const auto &step) { return !step.second->suppressed && thread_of(*step.second).has_value(); });
}

std::vector<Hole> holes_of(const Evaluated &evaluated, const Gathered &gathered, bool threads_only) {
    const auto steps = hole_steps(evaluated);
    std::vector<Hole> all;
    for (std::size_t i = 0; i < gathered.shapes.size(); ++i) {
        const auto &id = gathered.ids[i];
        const auto body = evaluated.bodies(id);
        const auto walls = kernel::hollow_walls(gathered.shapes[i]);
        if (!body || !walls)
            continue;
        std::map<std::string, std::pair<const eval::Step *, std::vector<HollowWall>>> made;
        std::vector<HollowWall> others;
        std::map<std::uint32_t, std::string> names;
        for (const auto &wall : *walls) {
            const auto name = body->name_of(kernel::Part::face, wall.face, id);
            if (const auto place = name ? place_named(name->path, steps) : std::nullopt) {
                auto &one = made[place->first];
                one.first = place->second;
                one.second.push_back(wall);
            } else {
                others.push_back(wall);
                names[wall.face] = name ? name->path : std::string();
            }
        }
        std::vector<Hole> holes;
        const auto add = [&](const std::string &key, const std::vector<HollowWall> &of, const eval::Step *step) {
            auto hole = hole_from(of, step);
            if (!hole || (threads_only && hole->thread <= 0))
                return;
            hole->body = id;
            hole->key = key;
            if (const auto feature = step ? attach::feature_of(evaluated.model, step->id) : nullptr)
                for (auto *end : {&hole->start, &hole->beyond})
                    take_tolerances(end->size, *feature);
            hole->modelled = step && reference(*step, "thread") == "modelled";
            holes.push_back(std::move(*hole));
        };
        for (const auto &[key, one] : made)
            add(key, one.second, one.first);
        if (!threads_only)
            for (const auto &one : sorted_out(others, gathered.shapes[i])) {
                std::string key;
                for (const auto &wall : one)
                    if (const auto &name = names[wall.face]; !name.empty() && (key.empty() || name < key))
                        key = name;
                add(key, one, nullptr);
            }
        look_at_ends(holes, gathered.shapes[i]);
        for (auto &hole : holes) {
            const auto step = made.find(hole.key);
            const bool blind = step != made.end() && reference(*step->second.first, "through") != "yes" && !hole.open_beyond;
            hole.thread_length = hole.thread > 0 && blind ? std::min(hole.length, value(*step->second.first, "depth")) : hole.length;
            all.push_back(std::move(hole));
        }
    }
    return all;
}

std::vector<FacingHole> facing(const std::vector<Hole> &holes, const Place &place) {
    const auto &look = place.outlook.look;
    const auto into = plus({}, look.direction, 1 / length(look.direction));
    std::vector<Hole> open;
    std::vector<Vec3> before; // a little outside each
    for (auto hole : holes) {
        const double way = dot(hole.axis, into);
        if (std::abs(way) < 1 - STRAIGHT)
            continue;
        if (way < 0)
            turn(hole);
        if (!hole.open)
            continue;
        before.push_back(plus(hole.at, hole.axis, -PAST * hole.radius));
        open.push_back(std::move(hole));
    }
    std::vector<bool> covered(open.size());
    for (const auto &shape : place.gathered.shapes)
        if (const auto met = kernel::meets(shape, before, {-into.x, -into.y, -into.z}))
            for (std::size_t i = 0; i < open.size(); ++i)
                covered[i] = covered[i] || (*met)[i];
    std::vector<FacingHole> all;
    for (std::size_t i = 0; i < open.size(); ++i) {
        const auto &hole = open[i];
        if (covered[i])
            continue;
        all.push_back({.key = hole.body + ":" + hole.key,
                       .at = seen_at(look, hole.at),
                       .widest = std::max(hole.start.widest, hole.slot / 2),
                       .kind = kind_of(hole.start.size, hole.slot),
                       .order = hole.thread > 0 ? 2 * hole.thread : 2 * hole.radius,
                       .size = hole.start.size,
                       .slot = hole.slot,
                       .through = hole.open_beyond,
                       .depth = hole.thread > 0 ? hole.thread_length : hole.length}); // the drill goes deeper than its thread
    }
    const auto rank = [](const FacingHole &hole) {
        const auto rounded = [](double number) { return std::llround(number * 1e3); };
        return std::tuple(rounded(hole.order), hole.kind, rounded(hole.at.x), rounded(hole.at.y), hole.key);
    };
    std::sort(all.begin(), all.end(), [&](const FacingHole &a, const FacingHole &b) { return rank(a) < rank(b); });
    return all;
}

std::string size_text(const FacingHole &hole, const Display &display) {
    if (hole.slot > 0)
        return show_length(hole.size.value, display).text + " \u00D7 " + show_length(hole.slot, display).text + " SLOT";
    auto text = tolerance::on_one_line(label_text(hole.size, display));
    if (constexpr std::string_view PICKED = "\u00D8"; text.starts_with(PICKED)) // a plain hole has the same sign as the others
        text.replace(0, PICKED.size(), "\u2300");
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

} // namespace core::drawing
