#include "core/print/hull.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <map>
#include <numeric>
#include <optional>
#include <utility>
#include <vector>

namespace core::print {
namespace {

constexpr std::size_t NONE = std::numeric_limits<std::size_t>::max();
/** How far a point may lie outside a side, as a share of the size of all, and still count as on it. */
constexpr double ON_SIDE = 1e-9;

/** A triangle of the hull, counter-clockwise seen from outside. */
struct Face {
    std::array<std::size_t, 3> corners{};
    Vec3 normal;
    double offset = 0;
    std::array<std::size_t, 3> next{NONE, NONE, NONE}; ///< The face across the edge from corner k to corner k + 1.
    std::vector<std::size_t> outside;                  ///< The points above it that no face before it took.
    bool alive = true;
};

class Hull {
public:
    Hull(const std::vector<Vec3> &points, const std::function<bool()> &stop) : points_(points), stop_(stop) {
        double size = 0;
        for (const auto &point : points)
            size = std::max({size, std::abs(point.x), std::abs(point.y), std::abs(point.z)});
        near_ = std::max(size, 1.0) * ON_SIDE * 1000;
    }

    /** Builds it; false when the points span no volume, or work was stopped. */
    bool build() {
        const auto first = simplex();
        if (!first)
            return false;
        std::vector<std::size_t> all(points_.size());
        std::iota(all.begin(), all.end(), std::size_t{0});
        share(all, {}, std::vector<std::size_t>(first->begin(), first->end()));
        for (std::size_t f = 0; f < faces_.size(); ++f) {
            if ((f & 63U) == 0 && stop_ && stop_())
                return false;
            if (faces_[f].alive && !faces_[f].outside.empty())
                grow(f);
        }
        return true;
    }

    const std::vector<Face> &faces() const { return faces_; }

private:
    double above(const Face &face, std::size_t point) const { return dot_of(face.normal, points_[point]) - face.offset; }

    /** A face through three points, turned so that `inside` lies below it. */
    std::size_t add(std::size_t a, std::size_t b, std::size_t c, std::optional<std::size_t> inside = std::nullopt) {
        Face face;
        face.corners = {a, b, c};
        face.normal = unit(cross_of(points_[b] - points_[a], points_[c] - points_[a]));
        face.offset = dot_of(face.normal, points_[a]);
        if (inside && dot_of(face.normal, points_[*inside]) - face.offset > 0) {
            std::swap(face.corners[1], face.corners[2]);
            face.normal = face.normal * -1;
            face.offset = -face.offset;
        }
        faces_.push_back(std::move(face));
        return faces_.size() - 1;
    }

    /** Joins the faces whose edges meet, each edge once in either direction. */
    void link(const std::vector<std::size_t> &faces) {
        std::map<std::pair<std::size_t, std::size_t>, std::pair<std::size_t, int>> edges;
        for (const auto f : faces)
            for (int k = 0; k < 3; ++k) {
                const auto from = faces_[f].corners[std::size_t(k)], to = faces_[f].corners[std::size_t((k + 1) % 3)];
                if (const auto found = edges.find({to, from}); found != edges.end()) {
                    faces_[f].next[std::size_t(k)] = found->second.first;
                    faces_[found->second.first].next[std::size_t(found->second.second)] = f;
                } else {
                    edges.insert_or_assign({from, to}, std::pair{f, k});
                }
            }
    }

    /** The first four faces, from four points far apart; nothing when there are none such. */
    std::optional<std::array<std::size_t, 4>> simplex() {
        if (points_.size() < 4)
            return std::nullopt;
        std::array<std::size_t, 6> extremes{};
        for (std::size_t i = 0; i < points_.size(); ++i)
            for (int axis = 0; axis < 3; ++axis) {
                const auto value = [axis](const Vec3 &p) { return axis == 0 ? p.x : axis == 1 ? p.y : p.z; };
                if (value(points_[i]) < value(points_[extremes[std::size_t(2 * axis)]]))
                    extremes[std::size_t(2 * axis)] = i;
                if (value(points_[i]) > value(points_[extremes[std::size_t(2 * axis + 1)]]))
                    extremes[std::size_t(2 * axis + 1)] = i;
            }
        std::size_t a = 0, b = 0;
        double widest = -1;
        for (const auto i : extremes)
            for (const auto j : extremes)
                if (const double apart = length_of(points_[i] - points_[j]); apart > widest) {
                    widest = apart;
                    a = i;
                    b = j;
                }
        const Vec3 along = unit(points_[b] - points_[a]);
        const auto farthest = [this](const std::function<double(const Vec3 &)> &measure) {
            std::size_t best = 0;
            double most = -1;
            for (std::size_t i = 0; i < points_.size(); ++i)
                if (const double value = measure(points_[i]); value > most) {
                    most = value;
                    best = i;
                }
            return std::pair{best, most};
        };
        const auto [c, off_line] = farthest([&](const Vec3 &p) { return length_of(cross_of(p - points_[a], along)); });
        const Vec3 normal = unit(cross_of(points_[b] - points_[a], points_[c] - points_[a]));
        const auto [d, off_plane] = farthest([&](const Vec3 &p) { return std::abs(dot_of(normal, p - points_[a])); });
        if (widest <= near_ || off_line <= near_ || off_plane <= near_)
            return std::nullopt;
        std::array<std::size_t, 4> first{add(a, b, c, d), add(a, b, d, c), add(b, c, d, a), add(c, a, d, b)};
        link({first.begin(), first.end()});
        return first;
    }

    /** Gives each point to the first face it lies above; the others are inside. */
    void share(const std::vector<std::size_t> &points, const std::vector<std::size_t> &except, const std::vector<std::size_t> &to) {
        for (const auto point : points) {
            if (std::ranges::find(except, point) != except.end())
                continue;
            for (const auto f : to)
                if (above(faces_[f], point) > near_) {
                    faces_[f].outside.push_back(point);
                    break;
                }
        }
    }

    /** Adds the farthest point above a face: the faces it sees go, and new ones join it to their rim. */
    void grow(std::size_t start) {
        const auto &outside = faces_[start].outside;
        const auto eye = *std::ranges::max_element(outside, {}, [&](std::size_t p) { return above(faces_[start], p); });
        std::map<std::size_t, bool> seen{{start, true}};
        std::vector<std::size_t> visible{start}, stack{start};
        struct Rim {
            std::size_t from, to, beyond;
        };
        std::vector<Rim> rim;
        while (!stack.empty()) {
            const auto f = stack.back();
            stack.pop_back();
            for (std::size_t k = 0; k < 3; ++k) {
                const auto n = faces_[f].next[k];
                auto known = seen.find(n);
                if (known == seen.end()) {
                    known = seen.emplace(n, above(faces_[n], eye) > near_).first;
                    if (known->second) {
                        visible.push_back(n);
                        stack.push_back(n);
                    }
                }
                if (!known->second)
                    rim.push_back({faces_[f].corners[k], faces_[f].corners[(k + 1) % 3], n});
            }
        }
        std::vector<std::size_t> made, orphans;
        for (const auto f : visible) {
            faces_[f].alive = false;
            orphans.insert(orphans.end(), faces_[f].outside.begin(), faces_[f].outside.end());
            faces_[f].outside.clear();
        }
        for (const auto &edge : rim) {
            const auto f = add(edge.from, edge.to, eye);
            made.push_back(f);
            faces_[f].next[0] = edge.beyond;
            for (std::size_t k = 0; k < 3; ++k)
                if (faces_[edge.beyond].corners[k] == edge.to && faces_[edge.beyond].corners[(k + 1) % 3] == edge.from)
                    faces_[edge.beyond].next[k] = f;
        }
        std::map<std::pair<std::size_t, std::size_t>, std::size_t> open;
        for (const auto f : made)
            for (std::size_t k = 1; k < 3; ++k) {
                const auto from = faces_[f].corners[k], to = faces_[f].corners[(k + 1) % 3];
                if (const auto found = open.find({to, from}); found != open.end()) {
                    faces_[f].next[k] = found->second;
                    for (std::size_t j = 1; j < 3; ++j)
                        if (faces_[found->second].corners[j] == to)
                            faces_[found->second].next[j] = f;
                } else {
                    open.insert_or_assign({from, to}, f);
                }
            }
        share(orphans, {eye}, made);
    }

    const std::vector<Vec3> &points_;
    const std::function<bool()> &stop_;
    double near_ = 0;
    std::vector<Face> faces_;
};

} // namespace

std::optional<std::vector<HullSide>> hull_sides(const std::vector<Vec3> &points, double flat, const std::function<bool()> &stop) {
    Hull hull(points, stop);
    if (!hull.build())
        return std::nullopt;
    const auto &faces = hull.faces();
    std::vector<std::size_t> parents(faces.size());
    std::iota(parents.begin(), parents.end(), std::size_t{0});
    const auto same_plane = [&](const Face &a, const Face &b) {
        return std::ranges::all_of(b.corners, [&](std::size_t p) { return std::abs(dot_of(a.normal, points[p]) - a.offset) <= flat; }) &&
               std::ranges::all_of(a.corners, [&](std::size_t p) { return std::abs(dot_of(b.normal, points[p]) - b.offset) <= flat; });
    };
    for (std::size_t f = 0; f < faces.size(); ++f)
        if (faces[f].alive)
            for (const auto n : faces[f].next)
                if (n != NONE && faces[n].alive && same_plane(faces[f], faces[n]))
                    parents[group_root(parents, f)] = group_root(parents, n);
    std::map<std::size_t, HullSide> sides; // by root, so in the order of the faces
    for (std::size_t f = 0; f < faces.size(); ++f) {
        if (!faces[f].alive)
            continue;
        const auto &[a, b, c] = faces[f].corners;
        const Vec3 doubled = cross_of(points[b] - points[a], points[c] - points[a]);
        auto &side = sides[group_root(parents, f)];
        side.normal = side.normal + doubled * 0.5;
        side.area += length_of(doubled) / 2;
        side.corners.insert(side.corners.end(), faces[f].corners.begin(), faces[f].corners.end());
    }
    std::vector<HullSide> result;
    for (auto &[key, side] : sides) {
        side.normal = unit(side.normal);
        std::ranges::sort(side.corners);
        side.corners.erase(std::unique(side.corners.begin(), side.corners.end()), side.corners.end());
        double sum = 0;
        for (const auto p : side.corners)
            sum += dot_of(side.normal, points[p]);
        side.offset = sum / static_cast<double>(side.corners.size());
        result.push_back(std::move(side));
    }
    return result;
}

} // namespace core::print
