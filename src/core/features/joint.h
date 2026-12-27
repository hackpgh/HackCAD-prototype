/**
 * @file
 * Where the joints of woodworking go and how large they are (R-WOOD-005, R-WOOD-006): dado, rabbet, box joint, mortise and tenon,
 * dowels and pocket holes. The first part gets the groove or the mortise; the second meets it with an end or an edge and goes in.
 *
 * All of it is worked out from the shapes of the two parts as they were before the joint, so each half of a joint, the picture of
 * it and the note in a cut list agree without waiting for one another.
 */
#pragma once

#include "core/features/extrude.h"
#include "core/kernel/kernel.h"
#include "core/units.h"

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace features::joint {

inline constexpr double INCH = 25.4;
inline constexpr double MEETS = INCH / 64;        ///< How far apart two parts may be and still meet (R-WOOD-005 C7).
inline constexpr double THIN = INCH / 16;         ///< The least wood behind a groove (R-WOOD-005 C7).
inline constexpr double THIN_BESIDE = INCH / 8;   ///< The least wood behind and beside a tenon or a hole (R-WOOD-006 C8).
inline constexpr double MOST_GAP = INCH / 16;     ///< R-WOOD-005 C5.
inline constexpr double POCKET_ANGLE = 15;        ///< Degrees between a pocket hole and the face it is drilled in (R-WOOD-006 C6).

enum class Kind { dado, rabbet, box, tenon, dowel, pocket };

/** The name in files: `dado`, `rabbet`, `box`, `tenon`, `dowel` or `pocket`. */
std::string_view name_of(Kind kind);
/** The kind with a name in files; nothing for another word. */
std::optional<Kind> kind_named(std::string_view name);
/** As people read it, such as `Mortise and tenon`. */
std::string called(Kind kind);
/** What the longer part goes into, as a cut list says it: `dado`, `rabbet`, `box joint` or `tenon`; empty for the others. */
std::string_view longer_by(Kind kind);

/** What was set, in mm; what is missing is worked out from the parts. */
struct Settings {
    Kind kind = Kind::dado;
    std::optional<double> depth = {};     ///< Of a dado, a rabbet and the dowel holes.
    std::optional<double> length = {};    ///< Of a tenon.
    std::optional<double> thickness = {}; ///< Of a tenon.
    std::optional<double> shoulder = {};  ///< Of a tenon, at both ends of its width.
    std::optional<double> diameter = {};  ///< Of a dowel.
    std::optional<double> edge = {};      ///< From the edges of the second part to the first and last dowel or pocket hole.
    std::optional<double> spacing = {};   ///< The largest distance between two of them.
    std::optional<double> screw = {};     ///< The length of a pocket-hole screw.
    std::optional<double> fingers = {};   ///< How many a box joint has, those of both parts together.
    double gap = 0;                  ///< All room between the parts, half on each side.
    bool other_face = false;         ///< The pocket holes go into the other broad face.
    core::Units units = core::Units::inch_fractions; ///< For the reasons.
};

/** The end of the second part on a face of the first. u × v = n, all of length 1. */
struct Contact {
    kernel::Vec3 centre; ///< Of the end, moved onto the face of the first part.
    kernel::Vec3 n;      ///< Out of the first part, along the second.
    kernel::Vec3 u, v;   ///< Along the width of the end and through its thickness.
    double width = 0, thickness = 0;     ///< Of the end; the width is the larger.
    double apart = 0;                    ///< From the face to the end; below 0 when they overlap a little.
    double room = 0;                     ///< The wood of the first part behind the end, along n.
    double along = 0;                    ///< How long the second part is, along n.
    double low_u = 0, high_u = 0, low_v = 0, high_v = 0; ///< The face of the first part, from the centre.
    kernel::Vec3 inward; ///< From the end to the middle of the first part: where the inside of a frame is.

    kernel::Vec3 at(double du, double dv, double dn) const;
};

/**
 * Finds where the second part meets the first; a failure tells why it does not. With a larger `reach` parts that far from each other,
 * or in each other, count as well, and of several places the one with the least between the faces is taken.
 */
kernel::Result<Contact> contact(const kernel::Shape &first, const kernel::Shape &second, core::Units units, double reach = MEETS);
/** How long a part is along a direction of length 1, from its corners; 0 when it has none. */
double long_along(const kernel::Shape &part, const kernel::Vec3 &way);
/** Whether the second part lies at the end of the first, as a rabbet and a box joint need: -1 or 1 along v, 0 for neither. */
int corner(const Contact &where);

/** A straight box or a round bar of a joint, for cutting, joining and drawing. */
struct Piece {
    std::string part;      ///< In the names of its faces, such as `mortise` or `hole2`.
    bool first = true;     ///< Which of the two parts it changes.
    bool adds = false;     ///< Joined to that part; otherwise cut from it.
    kernel::Vec3 from, to; ///< The middles of its two ends.
    kernel::Vec3 u, v;     ///< Across it.
    double wide = 0, high = 0; ///< Along u and v; of a round one both its diameter.
    bool round = false;
};

/** The solid of a piece with the names of its faces, `id/(part)/…`. */
kernel::Result<Named> solid_of(const Piece &piece, const std::string &id);

/** A joint, worked out. */
struct Layout {
    Contact where;
    std::vector<Piece> pieces;
    double longer = 0;           ///< How much the second part gains at this end.
    std::size_t fasteners = 0;   ///< Dowels or screws.
    std::vector<Piece> screws;   ///< Of a pocket-hole joint: the shank, then the head, of each.
    Settings used;               ///< The settings with all that was worked out.
};

/** Lays a joint out; a failure says in plain words why it cannot be made. */
kernel::Result<Layout> layout(const kernel::Shape &first, const kernel::Shape &second, const Settings &settings);

/**
 * The sizes that a new joint starts with: those of the requirement, or less where the first part is too thin for them
 * (a dado of 1/4 in, a tenon of 1 in, a dowel hole of 1 in). What is set stays.
 */
Settings starting(const Contact &where, Settings settings);

/** The screw for a board of a thickness, in mm (R-WOOD-006 C6). */
double screw_for(double thickness);

} // namespace features::joint
