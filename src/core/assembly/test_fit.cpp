#include "core/assembly/test_fit.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <set>
#include <tuple>
#include <utility>
#include <vector>

namespace assembly {
namespace {

using features::joint::Contact;
using features::joint::Piece;

constexpr double TOUCH = 0.001; ///< mm; two faces nearer than this touch.
constexpr const char *MOVE = "A length does not mend this: move one of the parts, or change its size.";

/** Where a line enters and leaves a closed mesh. */
struct Span {
    double in, out;
};

/** The parts of a line inside a mesh, in order; none when the line runs along a face or an edge, where nothing can be told. */
std::vector<Span> spans(const kernel::Mesh &mesh, const Vec3 &from, const Vec3 &way) {
    const auto [u, v] = beside(way);
    const double pu = dot(from, u), pv = dot(from, v);
    std::vector<double> in, out;
    for (const auto &triangle : mesh.triangles) {
        std::array<double, 3> a{}, b{};
        for (std::size_t i = 0; i < 3; ++i) {
            const auto &at = mesh.points[triangle.points[i]].position;
            a[i] = dot(at, u) - pu;
            b[i] = dot(at, v) - pv;
        }
        const double w0 = a[1] * b[2] - a[2] * b[1], w1 = a[2] * b[0] - a[0] * b[2], w2 = a[0] * b[1] - a[1] * b[0], area = w0 + w1 + w2;
        if (std::abs(area) < 1e-9 || !((w0 > 0 && w1 > 0 && w2 > 0) || (w0 < 0 && w1 < 0 && w2 < 0)))
            continue;
        const auto depth = [&](std::size_t i) { return dot(add(mesh.points[triangle.points[i]].position, from, -1), way); };
        (area > 0 ? out : in).push_back((w0 * depth(0) + w1 * depth(1) + w2 * depth(2)) / area);
    }
    std::ranges::sort(in);
    std::ranges::sort(out);
    std::vector<Span> all;
    if (in.size() != out.size())
        return all;
    for (std::size_t i = 0; i < in.size(); ++i) {
        if (out[i] < in[i])
            return {};
        all.push_back({in[i], out[i]});
    }
    return all;
}

/** What is open along a line between the first part and the second, from where to where; nothing when it does not meet both. */
std::optional<Span> opening(const Item &first, const Item &second, const Vec3 &from, const Vec3 &way) {
    const auto others = spans(*second.mesh, from, way);
    if (others.empty() || others.front().in > REACH)
        return std::nullopt;
    const double start = others.front().in;
    std::optional<double> end;
    for (const auto &one : spans(*first.mesh, from, way)) {
        if (one.in < start && one.out > start + TOUCH)
            return Span{start, start}; // in each other, which is told as an overlap
        if (one.out <= start + TOUCH)
            end = one.out;
    }
    return end ? std::optional(Span{std::min(*end, start), start}) : std::nullopt;
}

/** Whether a place of the end lies in a piece that is cut out, with the room around it. */
bool in_a_cut(const Piece &piece, const Contact &where, const Vec3 &at) {
    const auto axis = unit(add(piece.to, piece.from, -1));
    const double lean = dot(axis, where.n);
    if (std::abs(lean) < 0.1)
        return true;
    // The place on the axis of the piece at the height of the face.
    const auto middle = add(piece.from, axis, dot(add(at, piece.from, -1), where.n) / lean);
    const auto off = add(at, middle, -1);
    if (piece.round)
        return std::sqrt(dot(off, off)) < piece.wide;
    return std::abs(dot(off, piece.u)) < piece.wide / 2 + TOUCH && std::abs(dot(off, piece.v)) < piece.high / 2 + TOUCH;
}

Block block_between(const Vec3 &centre, const Contact &where, const Span &open, double wide, double high) {
    const auto at = [&](double n) { return add(centre, where.n, n); };
    return {.from = at(open.in), .to = at(open.out), .u = where.u, .v = where.v, .wide = wide, .high = high};
}

/**
 * The largest gap of a joint that is made. Its faces are parallel, so of the lines through one face the shortest tells how far apart
 * they are: the others may go through a hole or a chamfer. The end of a tenon and the shoulder around it are looked at each by itself.
 */
std::optional<Place> gap_in(const Item &first, const Item &second, const joints::Worked &joint) {
    const auto &where = joint.layout->where;
    std::optional<Place> worst;
    const auto look = [&](const std::vector<Vec3> &lines, const Vec3 &centre, double wide, double high) {
        std::optional<Span> least;
        for (const auto &from : lines)
            if (const auto open = opening(first, second, from, where.n); open && (!least || open->out - open->in < least->out - least->in))
                least = open;
        if (!least || least->out - least->in <= LEAST_GAP || (worst && worst->size >= least->out - least->in))
            return;
        const double size = least->out - least->in;
        worst = Place{.size = size, .block = block_between(centre, where, *least, wide, high), .way = where.n, .longer = size, .reason = {}};
    };
    std::vector<const Piece *> cut;
    for (const auto &piece : joint.layout->pieces) {
        if (!piece.adds) {
            cut.push_back(&piece);
            continue;
        }
        const auto centre = add(piece.from, where.n, dot(add(where.centre, piece.from, -1), where.n)); // on the face of the first part
        std::vector<Vec3> lines;
        for (const auto &[a, b] : {std::pair{0.013, 0.017}, std::pair{-0.41, -0.39}, std::pair{0.41, -0.38}, std::pair{-0.39, 0.42}, std::pair{0.38, 0.41}})
            lines.push_back(add(add(centre, piece.u, a * piece.wide), piece.v, b * piece.high));
        look(lines, centre, piece.wide, piece.high);
    }
    const auto added = [&](const Vec3 &at) {
        return std::ranges::any_of(joint.layout->pieces, [&](const auto &piece) { return piece.adds && in_a_cut(piece, where, at); });
    };
    std::vector<Vec3> around;
    for (int i = 0; i < 9; ++i)
        for (int k = 0; k < 7; ++k) {
            const auto at = where.at(where.width * (0.973 * i / 8 - 0.4871), where.thickness * (0.951 * k / 6 - 0.4759), 0);
            if (!added(at) && std::ranges::none_of(cut, [&](const auto *piece) { return in_a_cut(*piece, where, at); }))
                around.push_back(at);
        }
    look(around, where.centre, where.width, where.thickness);
    return worst;
}

/** The place in a box that is nearest to a point. */
Vec3 nearest(const Box &box, const Vec3 &to) {
    return {std::clamp(to.x, box.low.x, box.high.x), std::clamp(to.y, box.low.y, box.high.y), std::clamp(to.z, box.low.z, box.high.z)};
}

/** The gap of a joint that cannot be made, or that waits for one. */
std::optional<Place> gap_between(const Scene &scene, const Item &first, const Item &second, const joints::Worked &joint, core::Units units) {
    if (const auto where = facing(scene, joint, units)) {
        if (where->apart <= LEAST_GAP)
            return std::nullopt;
        return Place{.size = where->apart, .block = block_between(where->centre, *where, {0, where->apart}, where->width, where->thickness),
                     .way = where->n, .longer = where->apart, .reason = {}};
    }
    const auto apart = kernel::gap(first.solid->shape, second.solid->shape);
    if (!apart || *apart <= LEAST_GAP)
        return std::nullopt;
    const auto middle = add({}, add(first.box.low, first.box.high), 0.5);
    const auto to = nearest(second.box, middle), from = nearest(first.box, to);
    const auto way = unit(add(to, from, -1));
    const auto [u, v] = beside(dot(way, way) > 0.5 ? way : Vec3{0, 0, 1});
    return Place{.size = *apart, .block = {.from = from, .to = to, .u = u, .v = v, .wide = *apart, .high = *apart}, .reason = MOVE};
}

/** The separate pieces of a mesh, each as the numbers of its triangles. */
std::vector<std::vector<std::size_t>> lumps(const kernel::Mesh &mesh) {
    std::vector<std::size_t> root(mesh.triangles.size());
    std::iota(root.begin(), root.end(), std::size_t{0});
    const auto find = [&](std::size_t i) {
        while (root[i] != i)
            i = root[i] = root[root[i]];
        return i;
    };
    std::map<std::tuple<std::int64_t, std::int64_t, std::int64_t>, std::size_t> seen; // faces do not share points
    const auto step = [](double at) { return static_cast<std::int64_t>(std::llround(at * 1e4)); };
    for (std::size_t i = 0; i < mesh.triangles.size(); ++i)
        for (const auto number : mesh.triangles[i].points) {
            const auto &at = mesh.points[number].position;
            const auto [found, fresh] = seen.try_emplace({step(at.x), step(at.y), step(at.z)}, i);
            if (!fresh)
                root[find(i)] = find(found->second);
        }
    std::map<std::size_t, std::vector<std::size_t>> by;
    for (std::size_t i = 0; i < root.size(); ++i)
        by[find(i)].push_back(i);
    std::vector<std::vector<std::size_t>> all;
    for (auto &[one, its] : by)
        all.push_back(std::move(its));
    return all;
}

/** How deep one piece is, the least way out of it, as a box. */
std::pair<double, Block> depth_of(const kernel::Mesh &mesh, const std::vector<std::size_t> &triangles) {
    std::vector<Vec3> ways, points;
    for (const auto number : triangles) {
        const auto &its = mesh.triangles[number].points;
        const auto &a = mesh.points[its[0]].position;
        for (const auto one : its)
            points.push_back(mesh.points[one].position);
        const auto normal = cross(add(mesh.points[its[1]].position, a, -1), add(mesh.points[its[2]].position, a, -1));
        if (dot(normal, normal) < 1e-16)
            continue;
        const auto way = unit(normal);
        if (ways.size() < 200 && std::ranges::none_of(ways, [&](const auto &one) { return std::abs(dot(one, way)) > 1 - 1e-6; }))
            ways.push_back(way);
    }
    const auto along = [&](const Vec3 &way) {
        double low = std::numeric_limits<double>::max(), high = std::numeric_limits<double>::lowest();
        for (const auto &point : points) {
            low = std::min(low, dot(point, way));
            high = std::max(high, dot(point, way));
        }
        return std::pair{low, high};
    };
    double least = std::numeric_limits<double>::max();
    Vec3 n{0, 0, 1};
    for (const auto &way : ways)
        if (const auto [low, high] = along(way); high - low < least - 1e-9) {
            least = high - low;
            n = way;
        }
    auto [u, v] = beside(n);
    for (const auto &way : ways)
        if (std::abs(dot(way, n)) < 1e-6) { // so that the box lies as the piece does
            u = way;
            v = cross(n, u);
            break;
        }
    const auto [n0, n1] = along(n);
    const auto [u0, u1] = along(u);
    const auto [v0, v1] = along(v);
    const auto middle = add(add({}, u, (u0 + u1) / 2), v, (v0 + v1) / 2);
    return {ways.empty() ? 0 : least, Block{.from = add(middle, n, n0), .to = add(middle, n, n1), .u = u, .v = v, .wide = u1 - u0, .high = v1 - v0}};
}

/** Whether one of two bodies is made to be in the other: the hardware of a joint, or a library part in the hole that is cut for it. */
bool belongs(const Scene &scene, const Item &a, const Item &b) {
    for (const auto &[one, other] : {std::pair{&a, &b}, std::pair{&b, &a}}) {
        if (!one->owner.empty() && std::ranges::any_of(scene.joints, [&](const auto &joint) {
                return joint.id == one->owner && (joint.first == other->id || joint.second == other->id);
            }))
            return true;
        if (const auto *body = eval::body_in(scene.plan, other->id))
            for (const auto &step : body->steps)
                if (step.type.starts_with("footprint") && std::ranges::find(step.uses, one->id) != step.uses.end())
                    return true;
    }
    return false;
}

std::optional<Place> overlap_of(const Scene &scene, const Item &a, const Item &b, core::Units units) {
    const auto common = kernel::combine(kernel::Boolean::intersect, a.solid->shape, b.solid->shape);
    if (!common || kernel::face_count(*common) == 0)
        return std::nullopt;
    const auto mesh = kernel::tessellate(*common, eval::SCREEN_CHORD, eval::SCREEN_ANGLE);
    if (!mesh)
        return std::nullopt;
    Place place{.overlap = true, .first = a.id, .second = b.id, .reason = MOVE};
    for (const auto &one : lumps(*mesh))
        if (const auto [depth, block] = depth_of(*mesh, one); depth > std::max(place.size, LEAST_OVERLAP)) {
            place.size = depth;
            place.block = block;
        }
    if (place.size <= LEAST_OVERLAP)
        return std::nullopt;
    for (const auto &joint : scene.joints) {
        if (!((joint.first == a.id && joint.second == b.id) || (joint.first == b.id && joint.second == a.id)))
            continue;
        place.first = joint.first;
        place.second = joint.second;
        place.joint = joint.id;
        place.joint_name = joint.name;
        // One that goes in too far is made shorter; one that lies beside its place is not mended by that.
        if (const auto where = joint.layout ? std::nullopt : facing(scene, joint, units);
            where && where->apart < 0 && std::abs(-where->apart - place.size) < TOUCH) {
            place.way = where->n;
            place.longer = where->apart;
            place.reason.clear();
        }
        break;
    }
    return place;
}

/** The gap of a joint, if it has one. */
std::optional<Place> gap_of(const Scene &scene, const joints::Worked &joint, core::Units units) {
    const auto *first = scene.item(joint.first), *second = scene.item(joint.second);
    if (!first || !second)
        return std::nullopt;
    auto place = joint.layout ? gap_in(*first, *second, joint) : gap_between(scene, *first, *second, joint, units);
    if (place) {
        place->first = joint.first;
        place->second = joint.second;
        place->joint = joint.id;
        place->joint_name = joint.name;
    }
    return place;
}

/** What two parts have in common, if they are not made to be in each other. */
std::optional<Place> overlap_between(const Scene &scene, const Item &a, const Item &b, core::Units units) {
    return share(a.box, b.box, LEAST_OVERLAP / 2) && !belongs(scene, a, b) ? overlap_of(scene, a, b, units) : std::nullopt;
}

} // namespace

std::optional<Place> place_of(const Scene &scene, const joints::Worked &joint, core::Units units) {
    if (auto gap = gap_of(scene, joint, units))
        return gap;
    const auto *first = scene.item(joint.first), *second = scene.item(joint.second);
    return first && second ? overlap_between(scene, *first, *second, units) : std::nullopt;
}

std::optional<std::vector<Place>> places_of(const Scene &scene, core::Units units, const std::function<bool()> &stop) {
    std::vector<Place> all;
    for (std::size_t i = 0; i < scene.items.size(); ++i)
        for (std::size_t k = i + 1; k < scene.items.size(); ++k) {
            if (stop())
                return std::nullopt;
            if (auto place = overlap_between(scene, scene.items[i], scene.items[k], units))
                all.push_back(std::move(*place));
        }
    for (const auto &joint : scene.joints) {
        if (stop())
            return std::nullopt;
        if (auto place = gap_of(scene, joint, units))
            all.push_back(std::move(*place));
    }
    // Of equal ones the overlaps, which come first in the list, stay first.
    std::ranges::stable_sort(all, [](const auto &a, const auto &b) { return a.size > b.size + 1e-6; });
    return all;
}

} // namespace assembly
