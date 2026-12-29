/**
 * @file
 * Another sketch shown in a sketch (R-SKT-041) or copied into it (R-SKT-040): its shapes seen through a map of the plane, and how
 * they are put into the sketch and taken out again. Where the other sketch is in the project, attach/overlays.h knows.
 */
#pragma once

#include "core/sketch/sketch.h"

#include <array>
#include <map>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace sketch {

/** A map of the plane that keeps straight lines straight: `p' = A p + shift`. One plane seen from another is such a map. */
struct Affine {
    double xx = 1, xy = 0, yx = 0, yy = 1;
    std::array<double, 2> shift = {0, 0};

    std::array<double, 2> operator()(const std::array<double, 2> &p) const;
    /** Whether it keeps every length. */
    bool keeps_sizes() const;
    /** Whether what runs anticlockwise runs clockwise after it. */
    bool mirrors() const { return xx * yy - xy * yx < 0; }
};

/** First one map, then the other. */
Affine then(const Affine &first, const Affine &second);

/** A shape after a map that keeps sizes. A spline has no numbers and stays as it is. */
Entity moved_shape(Entity entity, const Affine &map);

/** What an overlay shows now. */
struct Shown {
    /** With the IDs of the other sketch, and `construction` as there. */
    std::vector<Entity> shapes;
    bool flipped = false; ///< Whether it is seen the other way round.
};

/**
 * What an overlay of a sketch shows of the other one, which `seen` puts on the plane of this one: what is shown there as a
 * reference is left out. Where the planes are not parallel, circles become ellipses, arcs become curves through 17 points, and a
 * sketch that is seen from its edge becomes lines. A library part is turned about 0,0 of its shape instead of about the middle of its outline.
 */
Shown shown(const Sketch &source, const Affine &seen, const Overlay &overlay);

/**
 * What an overlay of a library part (R-LIB-019 C5) shows at another place: `was` is how it is in the sketch, `now` how it is to be.
 * It comes from the shapes in the sketch, so that it takes no library and builds nothing.
 */
Shown placed_again(const Sketch &sketch, const Overlay &was, const Overlay &now);

/** What put() did. */
enum class Put {
    same,    ///< Nothing changed.
    changed, ///< The lines are where they belong, and what is drawn on them followed.
    apart,   ///< The lines are where they belong, but the rules cannot hold what is drawn on them there: it stayed.
};

/** Lets drawn shapes follow fixed ones from the first sketch to the second; nothing when the rules cannot. */
using Follow = std::optional<Sketch> (*)(const Sketch &was, const Sketch &now);

/**
 * Puts the shapes that an overlay of the sketch shows into it, or moves those that are there. A shape that the other sketch
 * has no more is taken out; when a rule is on it, it stays where it was and is marked as lost.
 */
Put put(Sketch &sketch, const std::string &overlay, const Shown &now, Follow follow);

/** Takes an overlay out with its shapes and the rules on them. */
void take_out(Sketch &sketch, const std::string &overlay);

/** A sketch without its overlays, their shapes and the rules on them. */
Sketch without_overlays(const Sketch &sketch);

/**
 * Makes shapes of an overlay, or all of them when none is named, ordinary geometry where they are, with the rules that are on
 * them and locked in place; the overlay goes when all of it is asked for. The reason when a named one is none of its shapes.
 */
std::variant<Sketch, std::string> copy_in(const Sketch &sketch, const std::string &overlay, const std::vector<std::string> &entities);

/** Two sketches in one. */
struct Joined {
    Sketch sketch;
    std::vector<std::string> added;           ///< The IDs of the shapes of the second one.
    std::map<std::string, std::string> rules; ///< Its rules' IDs, and the ones they have now.
};

/** Adds the shapes, rules, corners and polygons of another sketch, which get new IDs. */
Joined joined(const Sketch &sketch, const Sketch &other);

/** The overlay with an ID; null when there is none. */
const Overlay *overlay_of(const Sketch &sketch, const std::string &id);

} // namespace sketch
