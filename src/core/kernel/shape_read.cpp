#include "core/kernel/shape_read.h"

#include "core/kernel/shape_sound.h"
#include "core/kernel/shape_words.h"

#include <BRep_Builder.hxx>
#include <BRep_PointOnCurve.hxx>
#include <BRep_PointOnCurveOnSurface.hxx>
#include <BRep_PointOnSurface.hxx>
#include <BRep_PointRepresentation.hxx>
#include <BRep_TVertex.hxx>
#include <Geom2d_Curve.hxx>
#include <GeomAbs_Shape.hxx>
#include <Geom_Curve.hxx>
#include <Geom_Surface.hxx>
#include <Standard_OutOfMemory.hxx>
#include <TopAbs_Orientation.hxx>
#include <TopAbs_ShapeEnum.hxx>
#include <TopLoc_Location.hxx>
#include <TopoDS.hxx>
#include <TopoDS_CompSolid.hxx>
#include <TopoDS_Compound.hxx>
#include <TopoDS_Edge.hxx>
#include <TopoDS_Face.hxx>
#include <TopoDS_Shell.hxx>
#include <TopoDS_Solid.hxx>
#include <TopoDS_Vertex.hxx>
#include <TopoDS_Wire.hxx>
#include <gp_Trsf.hxx>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <exception>
#include <new>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace kernel {
namespace {

constexpr std::string_view VERSION = "CASCADE Topology V3, (c) Open Cascade";

/** How often one location is applied in another; the kernel writes 1 and -1. */
constexpr int MOST_POWER = 100;
/** Curves and seams of one edge; an edge between two faces has three or four. */
constexpr int MOST_CURVES = 1000;
/** How deep shapes lie in each other: from a corner to a solid it is six. */
constexpr int DEEPEST = 50;
/**
 * Shapes in a shape, those that are there twice counted twice, for each in the table; a body has three or four. Without
 * it a text of 2 KB makes 2^40 of one corner.
 */
constexpr double MOST_TIMES = 100;
/** The largest gap in mm that a shape may say it has. */
constexpr double MOST_GAP = 10;

/** A shape of the table, with what lies in it. */
struct Kept {
    TopoDS_Shape shape;
    double parts = 1;
    int depth = 1;
};

/** Reads the tables one after the other. */
class Reader {
  public:
    explicit Reader(const std::string &text) : words_(text) {}

    TopoDS_Shape shape() {
        words_.line(VERSION);
        for (int count = words_.table("Locations"); count > 0; --count)
            locations_.push_back(location());
        for (int count = words_.table("Curve2ds"); count > 0; --count)
            flat_curves_.push_back(flat_curve(words_));
        for (int count = words_.table("Curves"); count > 0; --count)
            curves_.push_back(curve(words_));
        nothing("Polygon3D");
        nothing("PolygonOnTriangulations");
        for (int count = words_.table("Surfaces"); count > 0; --count)
            surfaces_.push_back(surface(words_));
        nothing("Triangulations");
        count_ = words_.table("TShapes");
        shapes_.reserve(static_cast<std::size_t>(count_));
        for (int i = 0; i < count_; ++i)
            shapes_.push_back(kept());
        const auto word = words_.next();
        const auto result = reference(word).first;
        words_.end();
        need_sound(result);
        return result;
    }

  private:
    /** A table for triangles, which shape_text() leaves out. */
    void nothing(std::string_view name) { need(words_.table(name) == 0); }

    template <typename T> const T &one(const std::vector<T> &all) {
        return all[static_cast<std::size_t>(words_.integer(1, static_cast<int>(all.size())) - 1)];
    }

    /** Numbers of a location start at 1 too, and 0 is none. */
    TopLoc_Location place() {
        const int number = words_.integer(0, static_cast<int>(locations_.size()));
        return number ? locations_[static_cast<std::size_t>(number - 1)].first : TopLoc_Location();
    }

    /** A location, and whether it is one motion and not a chain of others. */
    std::pair<TopLoc_Location, bool> location() {
        if (words_.integer(1, 2) == 1)
            return {TopLoc_Location(motion()), true};
        TopLoc_Location all;
        for (int links = 0; const int number = words_.integer(0, static_cast<int>(locations_.size())); ++links) {
            const auto &[link, alone] = locations_[static_cast<std::size_t>(number - 1)];
            const int power = words_.integer(-MOST_POWER, MOST_POWER);
            need(alone && power != 0 && links < MOST_POWER);
            all = link.Powered(power) * all;
        }
        return {all, false};
    }

    /** A turn or a mirror and a shift. */
    gp_Trsf motion() {
        std::array<std::array<double, 4>, 3> rows{};
        for (auto &row : rows)
            for (auto &number : row)
                number = words_.real();
        for (std::size_t i = 0; i < 3; ++i)
            for (std::size_t j = 0; j <= i; ++j) {
                double product = 0;
                for (std::size_t k = 0; k < 3; ++k)
                    product += rows[i][k] * rows[j][k];
                need(std::abs(product - (i == j ? 1 : 0)) < 1e-6); // no scale: the kernel refuses it later, in the middle of its work
            }
        gp_Trsf result;
        const auto &[x, y, z] = rows;
        result.SetValues(x[0], x[1], x[2], x[3], y[0], y[1], y[2], y[3], z[0], z[1], z[2], z[3]);
        return result;
    }

    /** `+3 0`: the shape that is third from the end of the table, the way round it is, and its location. */
    std::pair<TopoDS_Shape, const Kept *> reference(std::string_view word) {
        static constexpr std::string_view WAYS = "+-ie";
        static constexpr std::array ORIENTATIONS{TopAbs_FORWARD, TopAbs_REVERSED, TopAbs_INTERNAL, TopAbs_EXTERNAL};
        const auto way = word.empty() ? std::string_view::npos : WAYS.find(word.front());
        need(way != std::string_view::npos);
        const auto number = whole(word.substr(1), 1, count_);
        const auto index = static_cast<std::size_t>(count_ - number);
        need(index < shapes_.size()); // only what is before it, so that nothing lies in itself
        TopoDS_Shape shape = shapes_[index].shape;
        shape.Orientation(ORIENTATIONS[way]);
        shape.Location(place(), false);
        return {shape, &shapes_[index]};
    }

    static GeomAbs_Shape smoothness(std::string_view word) {
        static constexpr std::array<std::pair<std::string_view, GeomAbs_Shape>, 7> NAMES{
            {{"C0", GeomAbs_C0}, {"C1", GeomAbs_C1}, {"C2", GeomAbs_C2}, {"C3", GeomAbs_C3}, {"CN", GeomAbs_CN}, {"G1", GeomAbs_G1}, {"G2", GeomAbs_G2}}};
        const auto found = std::find_if(NAMES.begin(), NAMES.end(), [&](const auto &name) { return name.first == word; });
        need(found != NAMES.end());
        return found->second;
    }

    double tolerance() {
        const double number = words_.real();
        need(number >= 0 && number <= MOST_GAP);
        return number;
    }

    TopoDS_Vertex corner() {
        const double size = tolerance();
        const auto at = point(words_);
        TopoDS_Vertex result;
        builder_.MakeVertex(result, at, size);
        auto &places = static_cast<BRep_TVertex *>(result.TShape().get())->ChangePoints();
        for (int all = 0;; ++all) {
            const double along = words_.real();
            const int kind = words_.integer(0, 3);
            if (kind == 0)
                return result;
            need(all < MOST_CURVES);
            places.Append(on_line(kind, along));
        }
    }

    /** Where a corner lies on a curve or a surface. */
    Handle(BRep_PointRepresentation) on_line(int kind, double along) {
        if (kind == 1) {
            const auto &line = one(curves_);
            return new BRep_PointOnCurve(along, line, place());
        }
        if (kind == 2) {
            const auto &line = one(flat_curves_);
            const auto &face = one(surfaces_);
            return new BRep_PointOnCurveOnSurface(along, line, face, place());
        }
        const double across = words_.real();
        const auto &face = one(surfaces_);
        return new BRep_PointOnSurface(along, across, face, place());
    }

    TopoDS_Edge edge() {
        TopoDS_Edge result;
        builder_.MakeEdge(result);
        const double size = tolerance();
        builder_.SameParameter(result, words_.flag());
        builder_.SameRange(result, words_.flag());
        const bool shrunk = words_.flag();
        builder_.Degenerated(result, shrunk);
        bool in_space = false, on_face = false;
        for (int curves = 0; const int kind = words_.integer(0, 4); ++curves) {
            need(curves < MOST_CURVES);
            if (kind == 1) {
                need(!in_space);
                in_space = true;
                const auto &line = one(curves_);
                builder_.UpdateEdge(result, line, place(), size);
                const auto [first, last] = range();
                builder_.Range(result, first, last, true);
            } else if (kind == 4) {
                const auto smooth = smoothness(words_.next());
                const auto &face = one(surfaces_);
                const auto at = place();
                const auto &other = one(surfaces_);
                builder_.Continuity(result, face, other, at, place(), smooth);
            } else {
                on_face = true;
                on_surface(result, kind == 3, size);
            }
        }
        need(shrunk ? on_face && !in_space : in_space); // one that is a point has only curves on faces
        return result;
    }

    /** The curve of an edge on a surface, or both where the surface closes on itself. */
    void on_surface(const TopoDS_Edge &edge, bool seam, double size) {
        const auto &line = one(flat_curves_);
        const auto word = seam ? words_.next() : std::string_view(); // `4CN`: the second curve and how smooth the seam is
        const auto digits = std::min(word.find_first_not_of("0123456789"), word.size());
        const auto &other = seam ? flat_curves_[static_cast<std::size_t>(whole(word.substr(0, digits), 1, static_cast<int>(flat_curves_.size())) - 1)] : line;
        const auto smooth = seam ? smoothness(word.substr(digits)) : GeomAbs_C0;
        const auto &face = one(surfaces_);
        const auto at = place();
        const auto [first, last] = range();
        if (seam) {
            builder_.UpdateEdge(edge, line, other, face, at, size);
            builder_.Continuity(edge, face, face, at, at, smooth);
        } else {
            builder_.UpdateEdge(edge, line, face, at, size);
        }
        builder_.Range(edge, face, at, first, last);
    }

    std::pair<double, double> range() {
        const double first = words_.real(), last = words_.real();
        need(first < last);
        return {first, last};
    }

    TopoDS_Face face() {
        TopoDS_Face result;
        const bool whole_surface = words_.flag();
        const double size = tolerance();
        const auto &on = one(surfaces_);
        builder_.MakeFace(result, on, place(), size);
        builder_.NaturalRestriction(result, whole_surface);
        return result;
    }

    TopoDS_Shape empty(std::string_view kind) {
        const auto made = [](auto shape, auto make) {
            make(shape);
            return TopoDS_Shape(shape);
        };
        if (kind == "Ve")
            return corner();
        if (kind == "Ed")
            return edge();
        if (kind == "Wi")
            return made(TopoDS_Wire(), [&](auto &shape) { builder_.MakeWire(shape); });
        if (kind == "Fa")
            return face();
        if (kind == "Sh")
            return made(TopoDS_Shell(), [&](auto &shape) { builder_.MakeShell(shape); });
        if (kind == "So")
            return made(TopoDS_Solid(), [&](auto &shape) { builder_.MakeSolid(shape); });
        if (kind == "CS")
            return made(TopoDS_CompSolid(), [&](auto &shape) { builder_.MakeCompSolid(shape); });
        need(kind == "Co");
        return made(TopoDS_Compound(), [&](auto &shape) { builder_.MakeCompound(shape); });
    }

    /** Whether one kind lies in another: each in the next larger, and all in a group. */
    static bool fits(TopAbs_ShapeEnum inner, TopAbs_ShapeEnum outer) {
        return outer == TopAbs_COMPOUND || (inner != TopAbs_COMPOUND && static_cast<int>(inner) == static_cast<int>(outer) + 1);
    }

    /** One of the table of shapes, with those before it that lie in it. */
    Kept kept() {
        Kept result{.shape = empty(words_.next())};
        const auto flags = words_.next();
        need(flags.size() == 7 && flags.find_first_not_of("01") == std::string_view::npos);
        for (auto word = words_.next(); word != "*"; word = words_.next()) {
            const auto [shape, inner] = reference(word);
            need(fits(shape.ShapeType(), result.shape.ShapeType()));
            builder_.Add(result.shape, shape);
            result.parts += inner->parts;
            result.depth = std::max(result.depth, inner->depth + 1);
            need(result.parts <= MOST_TIMES * (count_ + 100.0) && result.depth <= DEEPEST);
        }
        result.shape.Free(flags[0] == '1');
        result.shape.Modified(flags[1] == '1');
        result.shape.Checked(flags[2] == '1');
        result.shape.Orientable(flags[3] == '1');
        result.shape.Closed(flags[4] == '1');
        result.shape.Infinite(flags[5] == '1');
        result.shape.Convex(flags[6] == '1');
        return result;
    }

    Words words_;
    BRep_Builder builder_;
    std::vector<std::pair<TopLoc_Location, bool>> locations_;
    std::vector<Handle(Geom2d_Curve)> flat_curves_;
    std::vector<Handle(Geom_Curve)> curves_;
    std::vector<Handle(Geom_Surface)> surfaces_;
    std::vector<Kept> shapes_;
    int count_ = 0;
};

} // namespace

TopoDS_Shape shape_of(const std::string &text) {
    try {
        return Reader(text).shape();
    } catch (const std::bad_alloc &) {
        throw;
    } catch (const Standard_OutOfMemory &) {
        throw;
    } catch (const std::exception &) { // Damaged, or the kernel refused numbers that make no curve
        return {};
    }
}

} // namespace kernel
