/**
 * @file
 * What the view shows, and what is under a point of it. Works on the meshes of the C interface without any graphics device.
 */
#pragma once

#include "camera.h"
#include "cut.h"
#include "placement.h"

#include "hackcad/hc_api.h"

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace render {

struct Level;

/** The sorts of things a member can point at. */
enum class Kind { face, edge, vertex, body };

/** One of them. Numbers are those of the mesh, from 1; a body has the number 0. */
struct Item {
    std::string body;
    Kind kind = Kind::body;
    std::uint32_t number = 0;
    bool operator==(const Item &) const = default;
};

/** An item and the point of it that is under the pointer. */
struct Hit {
    Item item;
    Vec3 point;
};

/** A rectangle in a view, in pixels. */
struct Rectangle {
    Vec2 from, to; ///< The upper left and the lower right corner.
};

/** Consecutive elements of a list. */
struct Range {
    std::uint32_t first = 0, count = 0;
};

/** The corners of the box around something. */
struct Bounds {
    Vec3 low, high;
};

/** The mesh of one body, in the order in which the renderer and the search need it. It never changes. */
class Body {
public:
    /** A point of the triangles, as the graphics device reads it. */
    struct Vertex {
        float position[3], normal[3];
    };
    /** A straight piece of an edge, as the graphics device reads it. */
    struct Segment {
        float from[3], to[3];
        float start = 0; ///< How far along its edge it begins, in mm, for dashes that go on over the pieces of a curve.
    };

    /** Copies a mesh. */
    explicit Body(const hc_mesh &mesh);
    ~Body();
    Body(const Body &) = delete;
    Body &operator=(const Body &) = delete;

    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> triangles; ///< Three indices each, sorted by face.
    std::vector<Range> faces;             ///< By face number: its place in `triangles`, counted in indices.
    std::vector<Segment> segments;        ///< Sorted by edge.
    std::vector<Range> edges;             ///< By edge number: its place in `segments`. Empty for a seam, which nobody should see.
    std::vector<Vec3> corners;            ///< The points where edges end; vertex n is corners[n - 1].
    std::vector<std::vector<std::uint32_t>> face_edges; ///< By face number: the edges around it.
    Bounds bounds;

    /**
     * Goes over the triangles that may matter: `enters` is asked for a box around some of them whether to look into it, and `take` gets
     * the place in `triangles` where each one begins. Ends, with true, as soon as `take` returns true. Any thread may call it.
     */
    bool walk(const std::function<bool(const Bounds &)> &enters, const std::function<bool(std::uint32_t)> &take) const;

    /** Lighter versions of the mesh, from the finest to the coarsest, made when first asked for (detail.h). */
    const std::vector<Level> &levels() const;

private:
    friend class Scene;
    struct Tree;
    /** For every end of every edge: the corner it is at and the direction in which the edge leaves it. */
    struct End {
        std::uint32_t edge, corner;
        Vec3 direction;
    };
    const Tree &tree() const;
    std::vector<End> ends;
    mutable std::unique_ptr<Tree> tree_; // made when something is first looked for in this body, by whichever thread does so
    mutable std::once_flag tree_made_;
    mutable std::shared_ptr<const std::vector<Level>> levels_; // like the tree
    mutable std::once_flag levels_made_;
};

/** The eight corners of the box of the mesh of a body, where it stands. */
std::array<Vec3, 8> corners_of(const Placed &placed);

/** The box around a body where it stands: that around the turned box of its mesh, so up to 1.8 times as large for one that is askew. */
Bounds box_of(const Placed &placed);
/** A copy of a mesh, moved to a place. */
std::shared_ptr<const Body> moved(const Body &body, const Placement &at);
/** The body with its mesh moved to where it stands: a copy, unless it stays where it is. */
inline std::shared_ptr<const Body> in_place(const Placed &placed) { return placed.at.stays() ? placed.body : moved(*placed, placed.at); }

/** What a view shows although something is in front of it, which changes what the pointer finds. */
struct SeenThrough {
    bool all = false;              ///< In x-ray and wireframe: nothing hides anything.
    std::set<std::string> faint;   ///< The bodies drawn see-through because they are in front of those in `behind`.
    std::set<std::string> behind;  ///< The bodies of the selection.
    bool operator==(const SeenThrough &) const = default;
};

/** The bodies in the view. */
class Scene {
public:
    /** How near to a vertex or an edge the pointer has to be, in pixels. */
    static constexpr double REACH = 6;

    /** Adds a body, or replaces the one with the same ID. */
    void set(const std::string &id, std::shared_ptr<const Body> body, const Placement &at = {}) { set(id, Placed{std::move(body), at}); }
    /** The same with its place. */
    void set(const std::string &id, Placed placed) {
        bodies_.insert_or_assign(id, std::move(placed));
        slice_.reset();
    }
    /** Takes a body away. */
    void remove(const std::string &id) {
        bodies_.erase(id);
        slice_.reset();
    }
    /** Takes all bodies away. */
    void clear() {
        bodies_.clear();
        slice_.reset();
    }
    /** All bodies by ID. */
    const std::map<std::string, Placed> &bodies() const { return bodies_; }
    /** The body with an ID, or null. Its points are those of the mesh; where it stands is told by bodies(). */
    const Body *find(std::string_view id) const;
    /** Whether there is such an item. */
    bool has(const Item &item) const;

    /** The box around all bodies; nothing when there are none. */
    std::optional<Bounds> bounds() const;

    /** Hides one side of a plane, or nothing again. What is hidden is not found by any of the searches below. */
    void set_cut(const std::optional<Cut> &cut);
    /** The plane that was set. */
    const std::optional<Cut> &cut() const { return cut_; }
    /**
     * What the plane hides and the cut faces it makes; null without a plane, and with one that has the whole model on one side, which
     * then stays whole. Made when first asked for after a change, so a scene that several threads use is asked once before.
     */
    const Slice *slice() const;
    /** Takes over the plane and the cut faces of a scene of which this one shows the same bodies with lighter meshes. */
    void share_slice(const Scene &full);

    /**
     * What is under a pixel: a vertex, else an edge, at most `reach` pixels away, else the face. Only what the camera
     * sees counts. A cut face is in the way of what is behind it and is nothing to point at itself.
     *
     * With seen_through(): of what is under a faint body, that of the selection (R-VIEW-008 C6), otherwise the faint body itself; and
     * when all is seen through, the first of pick_all().
     */
    std::optional<Hit> pick(const Camera &camera, const Size &size, const Vec2 &at, double reach = REACH) const;
    /**
     * All that is under a pixel, however much is in front of it: the vertices and then the edges within `reach`, the nearest to the
     * pixel first, then the faces from the front to the back (R-VIEW-007 C3). Of a body the faces that look towards the eye; one
     * that looks away only when none is in front of it, as in a body that a section has opened. A cut face hides nothing.
     */
    std::vector<Hit> pick_all(const Camera &camera, const Size &size, const Vec2 &at, double reach = REACH) const;
    /** Tells what the view shows although something is in front of it. */
    void set_seen_through(SeenThrough what) { through_ = std::move(what); }
    /** What was told. */
    const SeenThrough &seen_through() const { return through_; }
    /** The point of a face under a pixel. */
    std::optional<Vec3> surface(const Camera &camera, const Size &size, const Vec2 &at) const;
    /** How far along a ray the first face is, when one is nearer than `limit`. Any thread may ask it of its own copy of the scene. */
    std::optional<double> first_along(const Ray &ray, double limit) const;
    /**
     * The point of a body's triangles that is seen nearest to a pixel, at most `reach` pixels away; of two at the same place, the one in
     * front. Points behind a face count too: it is for bodies that one looks through, and it compares every point.
     */
    std::optional<Vec3> nearest_point(std::string_view id, const Camera &camera, const Size &size, const Vec2 &at, double reach = REACH) const;
    /** The bodies that are entirely in a rectangle or, with `crossed`, also those partly in it. */
    std::vector<Item> inside(const Camera &camera, const Size &size, const Rectangle &area, bool crossed) const;
    /** An edge and all that continue it without a corner, in the order of their numbers. */
    std::vector<Item> chain(const Item &edge) const;

private:
    struct Found;
    /** `without` are bodies that are not looked at. */
    Found nearest(const Ray &ray, double limit, const std::set<std::string> &without = {}) const;
    struct Candidate;
    /** The vertices, or the edges, that are within reach of a pixel, seen or not. */
    std::vector<Candidate> corners_near(const Camera &camera, const Size &size, const Vec2 &at, double reach) const;
    std::vector<Candidate> edges_near(const Camera &camera, const Size &size, const Vec2 &at, double reach) const;
    std::optional<Hit> pick_seen(const Camera &camera, const Size &size, const Vec2 &at, double reach, const std::set<std::string> &without) const;

    std::map<std::string, Placed> bodies_;
    std::optional<Cut> cut_;
    SeenThrough through_;
    mutable std::optional<std::shared_ptr<const Slice>> slice_; // nothing until it is asked for
};

} // namespace render
