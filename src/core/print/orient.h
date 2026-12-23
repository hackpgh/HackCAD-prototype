/**
 * @file
 * The ways a body can lie on the bed (R-PRT-006) and the surfaces that need support in each (R-PRT-007), worked out on its
 * triangles (A-PRT-1). Nothing here knows the document: views.cpp gives it the triangles and the printer.
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/print/bed_check.h"
#include "core/print/space.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace core::print {

/** The angle from vertical beyond which a downward surface needs support, when the printer does not say (R-PRT-007 C6). */
inline constexpr double OVERHANG_LIMIT = 45;

/** A body as triangles whose corners are shared, for the checks. */
struct Solid {
    struct Triangle {
        std::array<std::uint32_t, 3> corners;
        std::uint32_t face = 0; ///< Of the body, from 1.
        bool flat = false;      ///< On a flat face, so that a side of the hull lying on it is a genuine flat side.
    };
    std::vector<Vec3> points;
    std::vector<Triangle> triangles;
};

/**
 * Joins the points of a mesh that lie within 0.000001 mm of each other. A triangle is flat when all triangles of its face lie in
 * one plane; of a mesh from a file, whose faces say nothing, when the triangles in its plane that it touches by edges make
 * at least 2 % of the surface.
 */
Solid solid_of(const kernel::Mesh &mesh, bool from_file = false);

/** The centre of mass of a closed body, or of its surface when it encloses nothing. */
Vec3 centre_of(const Solid &solid);

/** The share of the surface of a body lying on `down` that slopes 1° to 30° from horizontal, which prints in steps (C3). */
double slope_share(const Solid &solid, const Vec3 &down);

/** The finish of a share of sloped surface: `smooth` under 5 %, `fair` to 20 %, `rough` above. */
std::string finish_of(double share);

/** What needs support with the body lying on `down` (R-PRT-007 C1, C2, C5). */
struct Overhangs {
    int areas = 0;                          ///< Joined areas of 1 mm² and more.
    double area = 0;                        ///< Their size, projected on the bed, in mm².
    bool tree = false;                      ///< One of them lies over the body itself, not over the bed: tree supports.
    std::vector<std::uint32_t> triangles;   ///< Of the areas counted.
};

/**
 * The overhangs of a body lying on `down`: downward triangles more than `limit` + 0.5° from vertical, but not those within
 * 0.05 mm of the bed, joined where they touch.
 */
Overhangs overhangs(const Solid &solid, const Vec3 &down, double limit, const std::function<bool()> &stop = {});

/** One way to lie on the bed. */
struct Candidate {
    Vec3 down;               ///< The direction of the body that points down, in the project's axes.
    double contact = 0;      ///< The area of the side of the hull it rests on, mm².
    double height = 0;       ///< mm
    Size size;               ///< Of the box around it as it lies.
    Overhangs support;       ///< The overhangs as it lies.
    std::string finish;      ///< `smooth`, `fair` or `rough` (R-PRT-006 C3).
    double slope_share = 0;  ///< The share of surface sloping 1° to 30° from horizontal.
    bool flat = true;        ///< It rests on a genuine flat side; false for "No flat side" (C5).
    bool stable = true;      ///< Its centre of mass is over the side it rests on.
};

/** What the search found. */
struct Orientations {
    std::vector<Candidate> candidates; ///< The recommended one first.
    /**
     * Why that one (C4), as a word the window puts in a sentence: `only` (the only flat side), `no_support`, `least_support`,
     * `finish`, `contact` (largest flat face down), `lowest`, or `no_flat` (C5).
     */
    std::string reason;
};

/** What the search is to look at. */
struct OrientOptions {
    double limit = OVERHANG_LIMIT;  ///< From vertical, degrees.
    std::optional<Size> bed;        ///< Orientations that do not fit it are left out; none without a printer.
    std::size_t most = 6;
};

/** The candidates of a body (R-PRT-006 C1 to C5); nothing when the triangles span no volume or `stop` says so. */
std::optional<Orientations> orientations(const Solid &solid, const OrientOptions &options, const std::function<bool()> &stop = {});

/** The candidate of a body lying on `down`, as picked by a face (C8) or chosen before (C6). */
Candidate candidate_on(const Solid &solid, const Vec3 &down, double limit);

/** The direction that a flat face points to: its outward normal; nothing for a face that is not flat. */
std::optional<Vec3> face_normal(const Solid &solid, std::uint32_t face);

/** The recommended order of two candidates (C4): true when `a` is better than `b`. */
bool better(const Candidate &a, const Candidate &b);

} // namespace core::print
