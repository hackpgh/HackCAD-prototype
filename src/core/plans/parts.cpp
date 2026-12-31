#include "core/plans/parts.h"

#include "core/bodies.h"
#include "core/drawing/shown.h"
#include "core/eval/key.h"
#include "core/eval/model_stock.h"
#include "core/eval/model_turning.h"
#include "core/eval/plan.h"
#include "core/print/process.h"
#include "core/stock/cut.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace plans {
namespace {

constexpr double SAME = 0.05; ///< Up to this lengths and places count as equal (mm).

using Axes = std::array<Vec3, 3>; ///< The directions that become x, y and z.

double in_way(const Vec3 &a, const Vec3 &way) { return a.x * way.x + a.y * way.y + a.z * way.z; }

/** The motion that turns these directions onto x, y and z. */
kernel::Motion onto(const Axes &axes) {
    kernel::Motion motion;
    motion.turn = {axes[0].x, axes[0].y, axes[0].z, axes[1].x, axes[1].y, axes[1].z, axes[2].x, axes[2].y, axes[2].z};
    return motion;
}

/** The 24 ways to turn a box onto its sides. */
std::vector<Axes> turns() {
    const std::array<Vec3, 6> ways{Vec3{1, 0, 0}, Vec3{-1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, -1, 0}, Vec3{0, 0, 1}, Vec3{0, 0, -1}};
    std::vector<Axes> result;
    for (const auto &x : ways)
        for (const auto &y : ways)
            if (std::abs(in_way(x, y)) < 0.5)
                result.push_back({x, y, Vec3{x.y * y.z - x.z * y.y, x.z * y.x - x.x * y.z, x.x * y.y - x.y * y.x}});
    return result;
}

/** An edge as it is compared: where its half is, how long it is and its ends in the middle. */
struct Edge {
    Vec3 half, ends;
    double length = 0;
};

double apart(const Vec3 &a, const Vec3 &b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }

std::vector<Edge> edges_of(const kernel::Mesh &mesh) {
    std::vector<Edge> result;
    for (const auto &[points, number] : mesh.edges) {
        if (points.size() < 2)
            continue;
        Edge edge{.half = points.front(), .ends = {(points.front().x + points.back().x) / 2, (points.front().y + points.back().y) / 2, (points.front().z + points.back().z) / 2}};
        for (std::size_t i = 1; i < points.size(); ++i)
            edge.length += apart(points[i - 1], points[i]);
        double left = edge.length / 2;
        for (std::size_t i = 1; i < points.size(); ++i) {
            const double step = apart(points[i - 1], points[i]);
            if (step >= left && step > 0) {
                const double t = left / step;
                const auto &a = points[i - 1], &b = points[i];
                edge.half = {a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t};
                break;
            }
            left -= step;
        }
        result.push_back(edge);
    }
    return result;
}

/** A part with what it is compared by. */
struct Found {
    Part part;
    std::vector<Edge> edges;
    double volume = 0;
};

bool same_size(const Vec3 &a, const Vec3 &b) { return std::abs(a.x - b.x) <= SAME && std::abs(a.y - b.y) <= SAME && std::abs(a.z - b.z) <= SAME; }

/** Whether the edges of one, turned about the middle of its box, lie on those of the other. */
bool lie_on(const Found &a, const Found &b, const Axes &axes) {
    const Vec3 half{a.part.size.x / 2, a.part.size.y / 2, a.part.size.z / 2}, other{b.part.size.x / 2, b.part.size.y / 2, b.part.size.z / 2};
    const auto turned = [&](const Vec3 &point) {
        const Vec3 from{point.x - half.x, point.y - half.y, point.z - half.z};
        return Vec3{in_way(from, axes[0]) + other.x, in_way(from, axes[1]) + other.y, in_way(from, axes[2]) + other.z};
    };
    std::vector<bool> used(b.edges.size(), false);
    for (const auto &edge : a.edges) {
        const auto at = turned(edge.half), ends = turned(edge.ends);
        std::size_t match = 0;
        while (match < b.edges.size() && (used[match] || std::abs(b.edges[match].length - edge.length) > SAME || apart(b.edges[match].half, at) > SAME ||
                                          apart(b.edges[match].ends, ends) > SAME))
            ++match;
        if (match == b.edges.size())
            return false;
        used[match] = true;
    }
    return true;
}

bool equal(const Found &a, const Found &b) {
    const auto &p = a.part, &q = b.part;
    const std::string none;
    if ((p.stock ? p.stock->id : none) != (q.stock ? q.stock->id : none) || p.grain != q.grain || p.turned != q.turned || a.edges.size() != b.edges.size())
        return false;
    if (!same_size(p.size, q.size) || std::abs(a.volume - b.volume) > 1e-3 * std::max(a.volume, 1.0))
        return false;
    static const auto all = turns();
    return std::ranges::any_of(all, [&](const Axes &axes) {
        if (p.grain && std::abs(axes[0].x) < 0.5)
            return false; // the grain would run across
        const std::array sides{std::abs(in_way(p.size, axes[0])), std::abs(in_way(p.size, axes[1])), std::abs(in_way(p.size, axes[2]))};
        return std::abs(sides[0] - q.size.x) <= SAME && std::abs(sides[1] - q.size.y) <= SAME && std::abs(sides[2] - q.size.z) <= SAME && lie_on(a, b, axes);
    });
}

/** The directions of a body without a step that says how it lies: those along the axes that give the sizes of the cut list. */
Axes by_size(const kernel::Measures &box, const stock::Sizes &size) {
    const std::array<Vec3, 3> ways{Vec3{1, 0, 0}, Vec3{0, 1, 0}, Vec3{0, 0, 1}};
    const std::array<double, 3> sides{box.high.x - box.low.x, box.high.y - box.low.y, box.high.z - box.low.z};
    std::array<std::size_t, 3> order{0, 1, 2}, best{0, 1, 2};
    double least = -1;
    do {
        const double off = std::abs(sides[order[0]] - size.length) + std::abs(sides[order[1]] - size.width) + std::abs(sides[order[2]] - size.thickness);
        if (least < 0 || off < least - 1e-6) {
            least = off;
            best = order;
        }
    } while (std::ranges::next_permutation(order).found);
    const auto &x = ways[best[0]], &y = ways[best[1]];
    return {x, y, Vec3{x.y * y.z - x.z * y.y, x.z * y.x - x.x * y.z, x.x * y.y - x.y * y.x}};
}

std::size_t seen_marks(const Part &part, const char *kind) {
    const auto lines = core::drawing::lines_of({part.shape}, {.bodies = {part.key}, .kind = kind, .hidden = false, .smooth = false});
    return lines ? (*lines)->marks.size() : 0;
}

/** Lays a shape down along these directions with its corner at the origin. */
std::optional<Found> laid(const kernel::Shape &shape, const std::string &key, const Axes &axes, Part like) {
    Seen turned;
    if (!turned.add(shape, key, onto(axes)))
        return std::nullopt;
    Seen placed;
    if (!placed.add(turned.shapes.front(), turned.keys.front(), kernel::shifted({-turned.low.x, -turned.low.y, -turned.low.z})))
        return std::nullopt;
    like.shape = placed.shapes.front();
    like.key = placed.keys.front();
    like.size = placed.high;
    return Found{.part = std::move(like), .edges = {}, .volume = 0};
}

} // namespace

std::optional<std::vector<Part>> parts_of(const core::Model &model, const std::function<bool()> &stop) {
    const auto results = core::drawing::evaluated(model, stop);
    if (!results)
        return std::nullopt;
    const auto plan = eval::plan_of(model);
    const auto pieces = stock::pieces_of(model);
    std::vector<Found> all;
    for (const auto &body : core::print::bodies_for(model, core::print::Output::cut_lists)) {
        if (stop())
            return std::nullopt;
        const auto *report = results->body(body.id);
        const auto piece = std::ranges::find(pieces.all, body.id, &stock::Piece::body);
        if (!report || !report->solid || !report->key || piece == pieces.all.end())
            continue;
        const auto solids = kernel::solids(report->solid->shape);
        std::map<long long, std::size_t> known; // by volume, their places in `all`
        for (std::size_t i = 0; i < solids.size(); ++i) {
            const auto measured = kernel::volume_and_box(solids[i]);
            if (!measured)
                continue;
            const auto volume = std::llround(measured->volume);
            const auto *step = stock::cut_step(plan, body);
            Axes axes = by_size(*measured, piece->size);
            if (step) {
                const auto lying = eval::model_stock::lying(*step);
                axes = {lying.along, lying.across, lying.up};
            }
            Part like{.bodies = {body.id}, .names = {}, .count = piece->count, .stock = piece->stock, .grain = piece->grain, .note = piece->note,
                      .turned = std::ranges::any_of(body.steps, [](const auto &one) { return one.type == eval::model_turning::TYPE; }), .shape = solids[i], .key = {}, .size = {}};
            const auto suffix = eval::text_of(*report->key) + "/" + std::to_string(i);
            like.names.push_back(core::body_name(model, body.id, body.name, body.part));
            auto found = laid(solids[i], suffix, axes, std::move(like));
            if (!found)
                continue;
            if (seen_marks(found->part, "bottom") > seen_marks(found->part, "top")) { // the side with more to see is up
                auto over = laid(found->part.shape, found->part.key, {Vec3{1, 0, 0}, Vec3{0, -1, 0}, Vec3{0, 0, -1}}, found->part);
                if (over)
                    found = std::move(over);
            }
            found->volume = measured->volume;
            const auto mesh = kernel::tessellate(found->part.shape, 0.1, 10);
            if (mesh)
                found->edges = edges_of(*mesh);
            const auto same = std::ranges::find_if(all, [&](const Found &one) { return equal(*found, one); });
            const auto before = known.find(volume);
            if (same == all.end() && before != known.end() && !same_size(all[before->second].part.size, found->part.size)) {
                all[before->second].part.count += piece->count; // a copy that is turned in another way than its step lies
                continue;
            }
            if (same == all.end()) {
                known.emplace(volume, all.size());
                all.push_back(std::move(*found));
                continue;
            }
            known.emplace(volume, static_cast<std::size_t>(same - all.begin()));
            same->part.count += piece->count;
            if (std::ranges::find(same->part.bodies, body.id) == same->part.bodies.end()) {
                same->part.bodies.push_back(body.id);
                same->part.names.push_back(found->part.names.front());
            }
        }
    }
    std::vector<Part> result;
    for (auto &one : all)
        result.push_back(std::move(one.part));
    return result;
}

} // namespace plans
