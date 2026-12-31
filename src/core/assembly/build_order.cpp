#include "core/assembly/build_order.h"

#include "core/assembly/instances.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

/** Two round surfaces that fit are drawn with triangles that may be in each other by this much, in mm. */
constexpr double ROUND = 3 * eval::SCREEN_CHORD;

using Point = std::array<double, 2>;

/** A triangle seen along a direction. */
struct Seen {
    std::array<Point, 3> at;
    Point low, high;
    std::array<double, 3> depth; ///< How far along the direction, as a · x + b · y + c.
};

/** The triangles of a mesh that look along a direction, or against it. */
std::vector<Seen> facing_along(const kernel::Mesh &mesh, const Vec3 &way, const std::array<Vec3, 2> &frame, bool along) {
    std::vector<Seen> all;
    for (const auto &triangle : mesh.triangles) {
        Seen one{};
        std::array<double, 3> depth{};
        for (std::size_t i = 0; i < 3; ++i) {
            const auto &at = mesh.points[triangle.points[i]].position;
            one.at[i] = {dot(at, frame[0]), dot(at, frame[1])};
            depth[i] = dot(at, way);
        }
        const auto &[a, b, c] = one.at;
        const double x1 = b[0] - a[0], y1 = b[1] - a[1], x2 = c[0] - a[0], y2 = c[1] - a[1], twice = x1 * y2 - x2 * y1;
        const double longest = std::max({std::hypot(x1, y1), std::hypot(x2, y2), std::hypot(x2 - x1, y2 - y1)});
        if (longest < 1e-9 || std::abs(twice) / longest < 1e-6 || (twice > 0) != along)
            continue;
        const double d1 = depth[1] - depth[0], d2 = depth[2] - depth[0];
        const double by_x = (d1 * y2 - d2 * y1) / twice, by_y = (x1 * d2 - x2 * d1) / twice;
        one.depth = {by_x, by_y, depth[0] - by_x * a[0] - by_y * a[1]};
        if (!along)
            std::swap(one.at[1], one.at[2]); // counter-clockwise, as clipping needs them
        for (std::size_t k = 0; k < 2; ++k) {
            one.low[k] = std::min({one.at[0][k], one.at[1][k], one.at[2][k]});
            one.high[k] = std::max({one.at[0][k], one.at[1][k], one.at[2][k]});
        }
        all.push_back(one);
    }
    return all;
}

/** What two triangles have in common, seen along the direction. */
std::vector<Point> common(const Seen &a, const Seen &b) {
    std::vector<Point> shape(a.at.begin(), a.at.end());
    for (std::size_t i = 0; i < 3 && !shape.empty(); ++i) {
        const auto &from = b.at[i], &to = b.at[(i + 1) % 3];
        const auto side = [&](const Point &at) { return (to[0] - from[0]) * (at[1] - from[1]) - (to[1] - from[1]) * (at[0] - from[0]); };
        std::vector<Point> left;
        for (std::size_t k = 0; k < shape.size(); ++k) {
            const auto &one = shape[k], &next = shape[(k + 1) % shape.size()];
            const double here = side(one), there = side(next);
            if (here >= 0)
                left.push_back(one);
            if ((here > 0 && there < 0) || (here < 0 && there > 0)) {
                const double part = here / (here - there);
                left.push_back({one[0] + (next[0] - one[0]) * part, one[1] + (next[1] - one[1]) * part});
            }
        }
        shape = std::move(left);
    }
    return shape;
}

/** How wide a flat shape is, about: twice its area over its longest way across. */
double breadth(const std::vector<Point> &shape) {
    double area = 0, longest = 0;
    for (std::size_t i = 0; i < shape.size(); ++i) {
        const auto &a = shape[i], &b = shape[(i + 1) % shape.size()];
        area += a[0] * b[1] - a[1] * b[0];
        for (const auto &other : shape)
            longest = std::max(longest, std::hypot(a[0] - other[0], a[1] - other[1]));
    }
    return longest < 1e-9 ? 0 : std::abs(area) / longest;
}

/** Whether a part that leaves along a direction runs into another one. */
bool runs_into(const Item &part, const Item &other, const Vec3 &way) {
    const auto frame = beside(way);
    // Most are told by their boxes, without a look at any triangle.
    if (extent(other.box, way)[1] < extent(part.box, way)[0] + ROUND)
        return false;
    for (const auto &across : frame) {
        const auto a = extent(part.box, across), b = extent(other.box, across);
        if (std::min(a[1], b[1]) - std::max(a[0], b[0]) < ROUND)
            return false;
    }
    const auto span = extent(*part.mesh, way), its = extent(*other.mesh, way);
    if (its[1] < span[0] + ROUND)
        return false; // it is behind
    for (const auto &across : frame) {
        const auto a = extent(*part.mesh, across), b = extent(*other.mesh, across);
        if (std::min(a[1], b[1]) - std::max(a[0], b[0]) < ROUND)
            return false;
    }
    const auto fronts = facing_along(*part.mesh, way, frame, true), backs = facing_along(*other.mesh, way, frame, false);
    for (const auto &front : fronts)
        for (const auto &back : backs) {
            if (front.low[0] > back.high[0] || back.low[0] > front.high[0] || front.low[1] > back.high[1] || back.low[1] > front.high[1])
                continue;
            const auto shape = common(front, back);
            if (shape.size() < 3 || breadth(shape) < ROUND)
                continue;
            Point middle{};
            for (const auto &at : shape)
                for (std::size_t k = 0; k < 2; ++k)
                    middle[k] += at[k] / static_cast<double>(shape.size());
            const auto depth = [&](const Seen &one) { return one.depth[0] * middle[0] + one.depth[1] * middle[1] + one.depth[2]; };
            if (depth(back) > depth(front) - ROUND)
                return true;
        }
    return false;
}

/** A tie from one of its items to the other. */
struct Link {
    const Tie *tie;
    std::string other;
    bool second; ///< Whether the item that looks along it is the second one of the tie.
};

using Links = std::map<std::string, std::vector<Link>, std::less<>>;

bool contains(const std::vector<std::string> &all, const std::string &one) { return std::ranges::find(all, one) != all.end(); }

/** Begins with the item it is told to, or with the one with the most joints; then the earliest joint that has one of its parts there brings the other (C1). */
std::vector<std::string> worked_out(const std::vector<const Item *> &parts, const std::vector<Tie> &ties, const Links &links, const std::string &begin) {
    std::vector<std::string> order;
    const auto known = [&](const std::string &id) { return std::ranges::find(parts, id, &Item::id) != parts.end(); };
    if (known(begin) && links.contains(begin))
        order.push_back(begin);
    for (;;) {
        std::string next;
        std::size_t most = 0;
        for (const auto &joint : ties) {
            const bool first = contains(order, joint.first), second = contains(order, joint.second);
            if (first == second || !known(joint.first) || !known(joint.second))
                continue;
            next = first ? joint.second : joint.first;
            break;
        }
        if (next.empty())
            for (const auto &joint : ties)
                for (const auto &id : {joint.first, joint.second})
                    if (const auto its = links.find(id); its != links.end() && its->second.size() > most && known(id) && !contains(order, id)) {
                        most = its->second.size();
                        next = id;
                    }
        if (next.empty())
            break;
        order.push_back(next);
    }
    for (const auto *part : parts)
        if (!contains(order, part->id))
            order.push_back(part->id);
    return order;
}

} // namespace

std::vector<Vec3> ways_out(const Vec3 &from) {
    std::vector<Vec3> all{{0, 0, 1}, {1, 0, 0}, {-1, 0, 0}, {0, -1, 0}, {0, 1, 0}, {0, 0, -1}};
    std::ranges::stable_sort(all, [&](const auto &a, const auto &b) { return dot(a, from) > dot(b, from) + 1e-6; });
    return all;
}

bool is_in(std::string_view path, std::string_view around) {
    return path == around || (path.size() > around.size() && path.starts_with(around) && path[around.size()] == '/');
}

std::optional<std::vector<Added>> put_in_order(const std::vector<const Item *> &parts, const std::vector<Tie> &ties, const std::vector<std::string> &stored,
                                               const std::string &begin, const std::function<bool()> &stop) {
    const auto item = [&](const std::string &id) -> const Item & { return **std::ranges::find(parts, id, &Item::id); };
    Links links;
    for (const auto &tie : ties) {
        links[tie.first].push_back({&tie, tie.second, false});
        links[tie.second].push_back({&tie, tie.first, true});
    }
    std::vector<std::string> order;
    for (const auto &id : stored)
        for (const auto *part : parts)
            if ((is_in(part->id, id) || is_in(id, part->id)) && !contains(order, part->id))
                order.push_back(part->id);
    for (auto &id : worked_out(parts, ties, links, begin))
        if (!contains(order, id))
            order.push_back(std::move(id));
    if (order.empty())
        return std::vector<Added>{};

    Box whole = item(order.front()).box;
    for (const auto *part : parts)
        whole = around(whole, part->box);
    const double half = std::max({whole.high.x - whole.low.x, whole.high.y - whole.low.y, whole.high.z - whole.low.z}) / 2;

    std::vector<Added> steps;
    Box together = item(order.front()).box;
    for (const auto &id : order) {
        const auto &part = item(id);
        if (steps.empty()) {
            steps.push_back({.body = id, .onto = {}, .joint = {}, .way = {}, .own = {}, .offset = {}, .blocked = {}});
            continue;
        }
        struct Way {
            Vec3 way;
            const Added *onto;
            std::string joint;
        };
        std::vector<Way> ways;
        for (const auto &link : links[id]) {
            const auto onto = std::ranges::find(steps, link.other, &Added::body);
            if (onto == steps.end())
                continue;
            for (const auto &way : link.tie->ways(link.second))
                ways.push_back({way, &*onto, link.tie->id});
        }
        if (ways.empty())
            for (const auto &way : ways_out(add(middle(part.box), middle(together), -1)))
                ways.push_back({way, nullptr, {}});
        Added added{.body = id, .onto = {}, .joint = {}, .way = {}, .own = {}, .offset = {}, .blocked = {}};
        const Way *taken = nullptr;
        for (const auto &one : ways) {
            if (stop())
                return std::nullopt;
            bool free = true;
            for (const auto &step : steps)
                if (runs_into(part, item(step.body), one.way)) {
                    free = false;
                    if (!contains(added.blocked, step.body))
                        added.blocked.push_back(step.body);
                }
            if (free) {
                added.blocked.clear();
                taken = &one;
                break;
            }
        }
        if (!taken)
            taken = &ways.front();
        added.way = taken->way;
        added.joint = taken->joint;
        Vec3 start;
        if (taken->onto) {
            added.onto = taken->onto->body;
            start = taken->onto->offset;
        }
        // Farther for each part that is there already, so that none lies in another (C2).
        for (std::size_t times = 1; times <= 2 * order.size() + 2; ++times) {
            added.own = add({}, taken->way, half * static_cast<double>(times));
            added.offset = add(start, added.own);
            const auto box = moved(part.box, added.offset);
            if (std::ranges::none_of(steps, [&](const auto &step) { return share(box, moved(item(step.body).box, step.offset), 0); }))
                break;
        }
        // In the order of the list, not in that of the ways that were tried.
        std::vector<std::string> blocked;
        for (const auto &step : steps)
            if (contains(added.blocked, step.body))
                blocked.push_back(step.body);
        added.blocked = std::move(blocked);
        together = around(together, part.box);
        steps.push_back(std::move(added));
    }
    return steps;
}

std::optional<std::vector<Added>> order_of(const Scene &scene, const core::Model &model, const std::function<bool()> &stop) {
    // A reference is not built, and the screws of a joint come with its part.
    std::vector<const Item *> parts;
    for (const auto &item : scene.items)
        if (item.process != "ref" && item.owner.empty())
            parts.push_back(&item);
    std::vector<Tie> ties;
    for (const auto &joint : scene.joints)
        ties.push_back({joint.id, joint.first, joint.second, [&](bool second) {
                            const auto where = joint.layout ? std::optional(joint.layout->where) : facing(scene, joint, model.units);
                            return where ? std::vector<Vec3>{add({}, where->n, second ? 1 : -1)} : std::vector<Vec3>{};
                        }});
    return put_in_order(parts, ties, model.build_order, {}, stop);
}

bool has_order(const core::Model &model, const eval::Plan &plan, bool of_assembly) {
    return std::ranges::any_of(model.build_order, [&](const auto &id) { return (eval::body_in(plan, id) == nullptr) == of_assembly; });
}

std::variant<core::Applied, core::Refusal> set_order(const core::Model &before, const json::Value &args) {
    const auto plan = eval::plan_of(before);
    std::vector<std::string> order;
    bool bodies = false, instances = false;
    for (const auto &one : *args.member("bodies")->as<json::Array>()) {
        const auto &id = *one.as<std::string>();
        const bool is_body = eval::body_in(plan, id) != nullptr;
        if (!is_body && (id.empty() || !stands(before, id)))
            return core::Refusal{"There is no body " + id + "."};
        if (contains(order, id))
            return core::Refusal{"The body " + id + " is in the list twice."};
        (is_body ? bodies : instances) = true;
        order.push_back(id);
    }
    // The parts in Model and the assembly have an order each; the other one stays.
    if (const auto *of = args.member("of"))
        (*of->as<std::string>() == "assembly" ? instances : bodies) = true;
    if (bodies && instances)
        return core::Refusal{"Give the bodies of the parts in Model, or the instances of the assembly, not both."};
    if (bodies || instances)
        for (const auto &id : before.build_order)
            if ((eval::body_in(plan, id) != nullptr) != bodies && !contains(order, id))
                order.push_back(id);
    if (order == before.build_order)
        return core::Refusal{"The build order is like that already."};
    core::Applied result{before, "Build order"};
    result.model.build_order = std::move(order);
    return result;
}

} // namespace assembly
