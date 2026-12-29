/**
 * @file
 * What a section of the view hides and what it shows instead: one side of a plane goes, and the bodies that the plane goes through get
 * a cut face (R-VIEW-006). No graphics device and no Qt.
 */
#pragma once

#include "vec.h"

#include <functional>
#include <map>
#include <memory>
#include <string>

namespace render {

class Body;
struct Placed;

/** A plane that hides all that is in front of it, which is the side its normal points to. */
struct Cut {
    Vec3 normal{0, 0, 1};
    double distance = 0; ///< From the origin along the normal.
    bool operator==(const Cut &) const = default;

    /**
     * The cut along a plane through a point. It lies a thousandth of a millimetre behind it, so that a face in the plane is always
     * hidden, and shown again as a cut face, whatever its rounding.
     */
    static Cut through(const Vec3 &point, const Vec3 &normal) { return {normal, dot(point, normal) - 1e-3}; }
    /** How far a point is in front of the plane; negative behind it, where it is seen. */
    double ahead(const Vec3 &point) const { return dot(point, normal) - distance; }
    /** Whether a point is hidden. */
    bool hides(const Vec3 &point) const { return ahead(point) > 0; }
};

/** What a cut makes of the bodies of a scene. */
struct Slice {
    Cut cut;
    std::map<std::string, Placed, std::less<>> caps; ///< The cut faces with their outline, by the ID of the body, each where its body stands.
};

/**
 * The cut face of a closed body: what is inside it in the plane of the cut, as one face, and its outline as one edge; null when the
 * plane does not go through the body.
 */
std::shared_ptr<const Body> cap(const Body &body, const Cut &cut);

} // namespace render
