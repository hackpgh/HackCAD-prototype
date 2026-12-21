/**
 * @file
 * A mesh whose tolerance is measured and not only asked for: what an export needs (R-XCH-001 C3).
 *
 * The mesher of Open CASCADE goes over its tolerance on leaning and cut round faces: up to half as much again in distance, and a triangle
 * with all its corners on the edge of the cut can stand askew by many times the angle. So each curved face is looked at: triangles that
 * stand askew get the other diagonal with their neighbour, and what is still over is meshed again more finely.
 */
#include "core/kernel/inside.h"
#include "core/kernel/meshing.h"

#include <BRepAdaptor_Surface.hxx>
#include <BRepGProp_Face.hxx>
#include <BRep_Tool.hxx>
#include <GeomAbs_SurfaceType.hxx>
#include <Poly_Triangle.hxx>
#include <Poly_Triangulation.hxx>
#include <Precision.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_Face.hxx>
#include <gp_Pnt.hxx>
#include <gp_Pnt2d.hxx>
#include <gp_Vec.hxx>
#include <gp_Vec2d.hxx>
#include <gp_XY.hxx>
#include <gp_XYZ.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <map>
#include <numbers>
#include <optional>
#include <utility>
#include <vector>

namespace kernel {
namespace {

using Corners = std::array<int, 3>;
/** The two ends of a side, the smaller number first. */
using Side = std::pair<int, int>;

/** How far a mesh is over what was asked for: 1 is exactly that. */
struct Overrun {
    double distance = 0, angle = 0;
    void take(const Overrun &other) {
        distance = std::max(distance, other.distance);
        angle = std::max(angle, other.angle);
    }
    double worst() const { return std::max(distance, angle); }
};

Side side(int a, int b) { return {std::min(a, b), std::max(a, b)}; }

/** The triangles of one curved face, which can be looked at and given other diagonals. */
class Net {
  public:
    Net(const TopoDS_Face &face, Poly_Triangulation &net, double chord, double angle)
        : surface_(face), net_(net), chord_(chord), angle_(angle * std::numbers::pi / 180) {
        for (int i = 1; i <= net.NbTriangles(); ++i) {
            Corners corners{};
            net.Triangle(i).Get(corners[0], corners[1], corners[2]);
            triangles_.push_back(corners);
        }
        for (std::size_t t = 0; t < triangles_.size(); ++t)
            for (std::size_t k = 0; k < 3; ++k)
                sides_[side(triangles_[t][k], triangles_[t][(k + 1) % 3])].push_back(t);
    }

    /** Gives triangles that stand askew the other diagonal with a neighbour, where that is better for the worse of the two. */
    void straighten() {
        std::vector<std::size_t> waiting;
        for (std::size_t t = 0; t < triangles_.size(); ++t)
            if (askew(triangles_[t]) > 1)
                waiting.push_back(t);
        bool changed = false;
        // Every flip makes the worse of two triangles better; the limit is only for numbers that differ in the last digit.
        for (std::size_t left = 20 * waiting.size(); !waiting.empty() && left > 0; --left) {
            const auto t = waiting.back();
            waiting.pop_back();
            if (const auto other = flip_best(t)) {
                changed = true;
                for (const auto one : {t, *other})
                    if (askew(triangles_[one]) > 1)
                        waiting.push_back(one);
            }
        }
        if (changed)
            for (std::size_t t = 0; t < triangles_.size(); ++t)
                net_.SetTriangle(static_cast<int>(t) + 1, Poly_Triangle(triangles_[t][0], triangles_[t][1], triangles_[t][2]));
    }

    /** The worst of the face: how far the surface is from the triangles, and the angle between two neighbours. */
    Overrun overrun() const {
        Overrun worst;
        for (const auto &corners : triangles_)
            worst.take({.distance = distance(corners) / chord_, .angle = 0});
        for (const auto &[ends, both] : sides_) {
            if (both.size() != 2)
                continue;
            const gp_Vec one = normal(triangles_[both[0]]), other = normal(triangles_[both[1]]);
            if (wide(triangles_[both[0]]) && wide(triangles_[both[1]]))
                worst.take({.distance = 0, .angle = one.Angle(other) / angle_});
        }
        return worst;
    }

  private:
    gp_Vec normal(const Corners &c) const {
        const gp_Pnt a = net_.Node(c[0]);
        return gp_Vec(a, net_.Node(c[1])).Crossed(gp_Vec(a, net_.Node(c[2])));
    }

    /** Whether a triangle has a height that says which way it faces: a sliver of a ten-thousandth of a mm does not. */
    bool wide(const Corners &c) const {
        double longest = 0;
        for (std::size_t k = 0; k < 3; ++k)
            longest = std::max(longest, net_.Node(c[k]).Distance(net_.Node(c[(k + 1) % 3])));
        return normal(c).Magnitude() > 1e-4 * longest;
    }

    /** The surface at the middle of some nodes: the point, and which way it faces; it has no way at a tip. */
    std::pair<gp_Pnt, gp_Vec> middle(std::initializer_list<int> nodes) const {
        gp_XY uv(0, 0);
        for (const int node : nodes)
            uv += net_.UVNode(node).XY();
        uv /= static_cast<double>(nodes.size());
        gp_Pnt point;
        gp_Vec way;
        surface_.Normal(uv.X(), uv.Y(), point, way);
        return {point, way};
    }

    /** How far the surface is from the middle of some nodes, straight out of it. */
    double distance(std::initializer_list<int> nodes) const {
        const auto [point, way] = middle(nodes);
        gp_XYZ flat(0, 0, 0);
        for (const int node : nodes)
            flat += net_.Node(node).XYZ();
        flat /= static_cast<double>(nodes.size());
        const double size = way.Magnitude();
        return size < Precision::Confusion() ? 0 : std::abs(gp_Vec(gp_Pnt(flat), point).Dot(way)) / size;
    }

    double distance(const Corners &c) const {
        return std::max({distance({c[0], c[1], c[2]}), distance({c[0], c[1]}), distance({c[1], c[2]}), distance({c[2], c[0]})});
    }

    /** How badly a triangle stands: over 1 when it is askew of its surface by half the angle, or too far from it. */
    double askew(const Corners &c) const {
        const gp_Vec own = normal(c), way = middle({c[0], c[1], c[2]}).second;
        const double turned =
            own.Magnitude() < Precision::SquareConfusion() || way.Magnitude() < Precision::Confusion() ? 0 : own.Angle(way);
        return std::max(2 * turned / angle_, distance(c) / chord_);
    }

    /** Twice the area on the plan of the surface; its sign tells which way round. */
    double plan_area(const Corners &c) const {
        const gp_Pnt2d a = net_.UVNode(c[0]);
        return gp_Vec2d(a, net_.UVNode(c[1])).Crossed(gp_Vec2d(a, net_.UVNode(c[2])));
    }

    /** Flips the side of a triangle that gains most, and gives the neighbour; nothing when no flip is better. */
    std::optional<std::size_t> flip_best(std::size_t t) {
        std::optional<std::size_t> best;
        double least = askew(triangles_[t]);
        std::array<Corners, 2> chosen{};
        Side ends;
        for (std::size_t k = 0; k < 3; ++k) {
            const int a = triangles_[t][k], b = triangles_[t][(k + 1) % 3], c = triangles_[t][(k + 2) % 3];
            const auto &both = sides_.at(side(a, b));
            if (both.size() != 2)
                continue;
            const auto other = both[0] == t ? both[1] : both[0];
            const auto &corners = triangles_[other];
            const int d = *std::find_if(corners.begin(), corners.end(), [&](int node) { return node != a && node != b; });
            if (sides_.contains(side(c, d)))
                continue;
            const Corners one{a, d, c}, two{d, b, c};
            const double area = plan_area(triangles_[t]);
            if (!(plan_area(one) * area > 0 && plan_area(two) * area > 0) || !wide(one) || !wide(two))
                continue;
            const double now = std::max(askew(triangles_[t]), askew(corners)), then = std::max(askew(one), askew(two));
            if (then < 0.999 * now && then < least) {
                least = then;
                best = other;
                chosen = {one, two};
                ends = side(a, b);
            }
        }
        if (best)
            put(t, *best, chosen, ends);
        return best;
    }

    void put(std::size_t t, std::size_t other, const std::array<Corners, 2> &chosen, const Side &gone) {
        const auto leave = [&](std::size_t triangle) {
            for (std::size_t k = 0; k < 3; ++k)
                std::erase(sides_[side(triangles_[triangle][k], triangles_[triangle][(k + 1) % 3])], triangle);
        };
        const auto enter = [&](std::size_t triangle, const Corners &corners) {
            triangles_[triangle] = corners;
            for (std::size_t k = 0; k < 3; ++k)
                sides_[side(corners[k], corners[(k + 1) % 3])].push_back(triangle);
        };
        leave(t);
        leave(other);
        sides_.erase(gone);
        enter(t, chosen[0]);
        enter(other, chosen[1]);
    }

    BRepGProp_Face surface_;
    Poly_Triangulation &net_;
    double chord_, angle_;
    std::vector<Corners> triangles_; ///< By number, from 0.
    std::map<Side, std::vector<std::size_t>> sides_;
};

/** Straightens the curved faces of a copy and says how far the worst is over. */
Overrun straightened(const TopoDS_Shape &original, const MeshedCopy &copy, double chord, double angle) {
    Overrun worst;
    const auto faces = parts(original, TopAbs_FACE);
    for (int f = 1; f <= faces.Extent(); ++f) {
        TopoDS_Face face = TopoDS::Face(copy.face(faces(f)));
        if (BRepAdaptor_Surface(face, false).GetType() == GeomAbs_Plane)
            continue;
        TopLoc_Location location;
        const auto net = BRep_Tool::Triangulation(face, location);
        if (net.IsNull())
            continue; // mesh_from() says so
        // The nodes are where the face is without its place, and the triangles go round as the surface does, whichever side is outside.
        Net one(TopoDS::Face(face.Located(TopLoc_Location()).Oriented(TopAbs_FORWARD)), *net, chord, angle);
        one.straighten();
        worst.take(one.overrun());
    }
    return worst;
}

} // namespace

Result<AccurateMesh> accurate_mesh(const Shape &shape, double chord, double angle, bool quick) {
    if (const auto bad = bad_mesh_input(chord, angle))
        return *bad;
    return guarded([&]() -> Result<AccurateMesh> {
        const TopoDS_Shape &original = shape.content().shape;
        std::optional<MeshedCopy> best;
        Overrun least;
        double fine_chord = chord, fine_angle = angle;
        // The distance comes first. An angle that a finer mesh does not make better is that of slivers where a face runs to a point: it would
        // only become a hundred thousand of them.
        for (int i = 0; i < 6; ++i) {
            auto copy = meshed_copy(original, fine_chord, fine_angle, quick);
            const auto over = straightened(original, copy, chord, angle);
            const bool nearer = std::max(over.distance, 1.0) < std::max(least.distance, 1.0), straighter = over.angle < 0.9 * least.angle;
            const bool better = !best || nearer || (straighter && over.distance <= std::max(least.distance, 1.0));
            if (better) {
                best = std::move(copy);
                least = over;
            }
            if (least.worst() <= 1.0001 || (!better && least.distance <= 1))
                break;
            if (over.distance > 1)
                fine_chord = std::max(0.0001, fine_chord * std::clamp(0.95 / over.distance, 0.25, 0.8));
            else
                fine_angle = std::max(1.0, fine_angle * std::clamp(0.95 / over.angle, 0.5, 0.8));
        }
        auto mesh = mesh_from(original, *best);
        if (!mesh)
            return mesh.failure();
        return AccurateMesh{.mesh = *std::move(mesh), .distance = least.distance * chord, .angle = least.angle * angle};
    });
}

} // namespace kernel
