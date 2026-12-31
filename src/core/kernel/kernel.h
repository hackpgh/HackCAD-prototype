/**
 * @file
 * The kernel adapter (A-KERN-1): solids, their measures and their meshes, in HackCAD's own types.
 *
 * Open CASCADE is behind this header and nowhere else: only the files of this folder may include it, and
 * CMakeLists.txt gives its headers to nothing else. Every function returns a value or a Failure, never throws a
 * kernel exception, and never changes the shapes it is given, so several threads may use one shape.
 * Lengths are in millimetres and angles in degrees.
 */
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace kernel {

/** Why an operation gave no result. */
enum class Error {
    open_profile,       ///< An outline does not end where it starts, or has a gap.
    self_crossing,      ///< An outline crosses or touches itself or another outline.
    hole_outside,       ///< A hole lies outside the outline or inside another hole.
    zero_distance,      ///< The solid would be 0.001 mm thick or less.
    direction_in_plane, ///< The direction runs along the plane of the profile.
    bad_input,          ///< A size, a position or a tolerance that cannot be used.
    empty_result,       ///< Nothing is left of the shape.
    out_of_memory,      ///< There was not enough memory. The only failure that the same work need not meet again.
    lost_reference,     ///< A face, an edge or a corner that it needs is not there any more.
    taper_closes,       ///< The sides of a tapered extrude meet before its end; Failure::value is where.
    touches_nothing,    ///< A join, cut or intersect would not change the body it works on.
    end_not_met,        ///< The shape does not reach the face where it is to end.
    face_vanishes,      ///< A face would pass the opposite side or shrink to nothing; Failure::value is the largest distance.
    profile_crosses_axis, ///< A revolved profile lies on both sides of its axis.
    axis_not_in_plane,    ///< The axis of a revolve does not lie in the plane of its profile.
    path_too_tight,       ///< A path bends more tightly than the profile allows; Failure::value is where, in mm along it.
    path_leaves_face,     ///< A path followed on a face runs off it; Failure::value is where, in mm along it.
    guide_misses_profile, ///< A guide curve of a loft does not touch every profile.
    same_plane,           ///< Two neighbouring profiles of a loft lie in one plane.
    too_large,            ///< A round or bevel is larger than the room beside its edge; Failure::value is that room.
    cannot_round,         ///< An edge cannot be rounded at a size that fits beside it.
    blend_failed,         ///< The corners where rounds meet cannot be blended, while standard corners can be made.
    bad_count,            ///< A count of copies that is not a whole number from 0 to 1000, or more than 10000 in all.
    bodies_do_not_touch,  ///< Bodies that are to be joined do not touch.
    touches_on_edge_only, ///< Bodies that are to be joined touch only along an edge or at a point.
    nothing_left,         ///< A cut or an intersection of bodies leaves nothing.
    wall_too_thick,       ///< A shell wall does not fit the body; Failure::value is the largest that does, Failure::part the face.
    layers_do_not_fit,    ///< Wall, gap and liner of a shell need more room than the body has; Failure::value is their sum.
    cannot_draft,         ///< A face cannot lean at the draft angle; Failure::part is the face.
    corner_too_tight,     ///< A profile run round edges reaches the axis of a curved one; Failure::part is that edge, value its radius.
    not_closed_opening,   ///< A picked edge does not run round a closed opening of a face.
    no_common_plane,      ///< Two bodies do not meet on one flat plane.
    no_wall_on_seam,      ///< No wall runs closed along the plane where two bodies meet.
    kernel_failure,     ///< Open CASCADE failed, or made a shape that fails its own check.
};

/** The name of an error, such as `open_profile`. */
const char *name(Error error);

/** An error and the reason in plain words. */
struct Failure {
    Error error;
    std::string reason;
    std::optional<double> value = {}; ///< A distance in mm that the error is about, where it has one.
    std::uint32_t part = 0;           ///< The edge that the error is about, from 1, where it is about one; else 0.
    friend bool operator==(const Failure &, const Failure &) = default;
};

/** A value or the reason there is none. */
template <typename T> class [[nodiscard]] Result {
  public:
    /** A result that worked. */
    Result(T value) : content_(std::move(value)) {}
    /** A result that did not. */
    Result(Failure failure) : content_(std::move(failure)) {}

    /** Whether there is a value. */
    explicit operator bool() const { return std::holds_alternative<T>(content_); }
    /** The value; only when there is one. */
    const T &operator*() const { return std::get<T>(content_); }
    /** A member of the value; only when there is one. */
    const T *operator->() const { return &std::get<T>(content_); }
    /** The failure; only when there is no value. */
    const Failure &failure() const { return std::get<Failure>(content_); }

  private:
    std::variant<T, Failure> content_;
};

/** A point on the plane of a profile. */
struct Point2 {
    double x = 0, y = 0;
    friend bool operator==(const Point2 &, const Point2 &) = default;
};

/** A point or a direction in space. */
struct Vec3 {
    double x = 0, y = 0, z = 0;
    friend bool operator==(const Vec3 &, const Vec3 &) = default;
};

/** Where a profile lies: its origin, its x axis and the normal it is seen from. The default is the XY plane. */
struct Plane {
    Vec3 origin;
    Vec3 x_axis{1, 0, 0};
    Vec3 normal{0, 0, 1};
};

/** A straight piece of an outline. */
struct Line {
    Point2 from, to;
};

/** A circular piece of an outline, given by its ends and any point between them. */
struct Arc {
    Point2 from, through, to;
};

/** A full circle, an outline of its own. */
struct Circle {
    Point2 centre;
    double radius = 0;
};

/** A free piece of an outline: a cubic Bezier curve, which starts at its first pole and ends at its last. With weights that differ it
 * is an exact piece of an ellipse too. */
struct Bezier {
    std::array<Point2, 4> poles;
    std::array<double, 4> weights{1, 1, 1, 1};
};

/** The point of a curve at `along`, from 0 at its start to 1 at its end. */
Point2 point_on(const Bezier &curve, double along);

/** One piece of an outline. */
using Curve = std::variant<Line, Arc, Circle, Bezier>;

/** Pieces in order, each starting where the one before ends; either way round. */
using Outline = std::vector<Curve>;

/** A flat closed outline with any number of holes. */
struct Profile {
    Outline outer;
    std::vector<Outline> holes;
    Plane plane;
};

/** A shape of the kernel. Copies are cheap and share it; it never changes. */
class Shape {
  public:
    struct Content; ///< Known only inside the adapter.

    /** Used by the adapter. */
    explicit Shape(std::shared_ptr<const Content> content) : content_(std::move(content)) {}
    /** Used by the adapter. */
    const Content &content() const { return *content_; }

  private:
    std::shared_ptr<const Content> content_;
};

/** What two shapes become. */
enum class Boolean {
    join,      ///< Everything that is in either; faces in one surface are merged.
    cut,       ///< The first without the second.
    intersect, ///< What is in both.
};

/** Size and counts of a shape. */
struct Measures {
    double volume = 0;  ///< mm³
    double surface = 0; ///< mm²
    Vec3 low, high;     ///< Corners of the bounding box along the axes.
    int faces = 0;
    int edges = 0; ///< The line where a round face closes on itself counts as an edge.
    int corners = 0;
    int solids = 0; ///< Separate closed solids.
};

/** One corner of a triangle, with the direction the surface faces there. */
struct MeshPoint {
    Vec3 position, normal;
};

/** A triangle: three indices into Mesh::points, counter-clockwise seen from outside, and its face. */
struct Triangle {
    std::array<std::uint32_t, 3> points;
    std::uint32_t face; ///< From 1 to Measures::faces.
};

/** An edge as straight pieces. */
struct Polyline {
    std::vector<Vec3> points;
    std::uint32_t edge; ///< From 1 to Measures::edges.
};

/** Triangles and edge lines of a shape. Faces do not share points, so that a sharp edge keeps two normals. */
struct Mesh {
    std::vector<MeshPoint> points;
    std::vector<Triangle> triangles;
    std::vector<Polyline> edges;
};

/** A box with one corner in the origin. */
Result<Shape> box(double width, double depth, double height);

/** Moves a profile by `distance` along `direction` (of any length) and returns the solid it passes through. */
Result<Shape> extrude(const Profile &profile, const Vec3 &direction, double distance);

/**
 * Moves faces along their outward normals by `distance` (negative into the material); the faces around them extend or shrink to
 * meet them. A round face changes its radius. `face_vanishes` when a face would pass the opposite side or shrink to nothing.
 */
Result<Shape> push_faces(const Shape &shape, const std::vector<std::uint32_t> &faces, double distance);
/**
 * How far a profile has to go along the normal of its plane to end in a flat face that is parallel to it; negative when the face
 * lies behind the plane. `bad_input` for a face that is not flat or not parallel; `end_not_met` when the profile, moved there,
 * does not overlap the face.
 */
Result<double> reach(const Profile &profile, const Shape &shape, std::uint32_t face);
/** The shortest distance between two shapes in mm: 0 when they touch or overlap, or a corner of one is within 0.0000001 mm of the other. */
Result<double> gap(const Shape &first, const Shape &second);
/**
 * The shortest distance in mm from a shape to the skin of another, some of whose faces do not count (their numbers from 1): what
 * holds the first one, for example. 0 as well when the middle of the first one lies inside the other; nothing when no face counts.
 */
Result<std::optional<double>> gap_beside(const Shape &shape, const Shape &around, const std::vector<std::uint32_t> &left_out);
/**
 * Combines two shapes. The result may be several solids in one shape. When the kernel fails it is tried again with a
 * tolerance of 0.00001 mm and then of 0.0001 mm (R-HIST-003 C3).
 * @param tolerance receives the one of the last try, 0 for the kernel's own
 */
Result<Shape> combine(Boolean operation, const Shape &first, const Shape &second, double *tolerance = nullptr);

/** About how many bytes a shape takes. An estimate from its parts that never asks the kernel for work. */
std::size_t bytes_of(const Shape &shape);

/** Names this adapter and its kernel. Raise the number of the adapter when one of its functions gives another result. */
std::string_view version();

/** How many faces a shape has, as Measures::faces, but without measuring anything. */
std::uint32_t face_count(const Shape &shape);

/** Volume, surface, bounding box and counts. */
Result<Measures> measure(const Shape &shape);

/** Only the bounding box of measure(), the rest left 0: the size of a body on a printer's bed (R-PRT-003). */
Result<Measures> bounding_box(const Shape &shape);

/** Only the volume and the bounding box of measure(), the rest left 0: what a ghost needs, without measuring the surface. */
Result<Measures> volume_and_box(const Shape &shape);

/** Size and form of a face. */
struct FaceMeasures {
    double area = 0; ///< mm²
    bool flat = false;
};

/** Measures one face, from 1 to Measures::faces, as a mesh counts them. */
Result<FaceMeasures> measure_face(const Shape &shape, std::uint32_t face);

/** The length in mm of one edge, from 1 to Measures::edges, as a mesh counts them. */
Result<double> edge_length(const Shape &shape, std::uint32_t edge);

/**
 * The mesh of a shape.
 * @param chord the furthest a triangle or line may be from the true surface or edge, at least 0.0001 mm
 * @param angle the largest angle between neighbouring facets of a round face, from 1 to 90 degrees
 */
Result<Mesh> tessellate(const Shape &shape, double chord, double angle);

/** A mesh and how exact it came out. */
struct AccurateMesh {
    Mesh mesh;
    double distance = 0; ///< The farthest that a curved face is from its triangles, in mm, as measured at their middles and sides.
    double angle = 0;    ///< The largest angle between two neighbouring triangles of a curved face, in degrees.
};

/**
 * As tessellate(), but measures what the kernel made and meshes again more finely where it is over, for files (R-XCH-001 C3). The kernel's
 * own mesh goes over its tolerance on leaning and cut round faces.
 * @param quick whether by the mesher that is ten times as fast on a face with ten thousand points; the other is that of tessellate()
 */
Result<AccurateMesh> accurate_mesh(const Shape &shape, double chord, double angle, bool quick = true);

/**
 * The faces of `after` that are new against `before`: neither the same as one of its faces nor in the surface of one, which a
 * face that a boolean only cut down or merged is; and the faces of `before` that are gone in that way, such as the top of a slab
 * that a cut takes off. Cheaper than a boolean, for a ghost of what a step adds or takes away.
 */
Result<Shape> changed_faces(const Shape &before, const Shape &after);

} // namespace kernel
