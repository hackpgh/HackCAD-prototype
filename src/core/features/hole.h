/**
 * @file
 * The hole feature (R-FEAT-016, R-FEAT-017): the shape that a hole of each type cuts, where its positions lie on a face,
 * and the thread it records. Pure functions over the kernel; no Open CASCADE here.
 */
#pragma once

#include "core/features/extrude.h"
#include "core/features/hole_sizes.h"
#include "core/kernel/kernel.h"

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace features {

/** The types of hole (C1). */
enum class HoleKind { simple, counterbore, countersink, tapped, insert, slot };

/** A type by its name in a file, such as `counterbore`; nothing for another word. */
std::optional<HoleKind> hole_kind(std::string_view name);

/** The name of a type in a file. */
std::string_view name(HoleKind kind);

/** Whether a hole of the type is drilled, and so ends in a 118° point when it is blind (C3). */
bool is_drilled(HoleKind kind);

/** The shape of one hole, in mm and degrees. */
struct HoleForm {
    HoleKind kind = HoleKind::simple;
    double diameter = 0;    ///< Of the bore: the clearance, the tap drill or the insert's hole.
    double head = 0;        ///< Of the counterbore, or of the countersunk head at the surface.
    double head_depth = 0;  ///< Of the counterbore.
    double sink_angle = 90; ///< Of the countersink.
    double depth = 0;       ///< Where the bore has its full diameter, for a thread where the drill stops; ignored when it goes through.
    bool through = false;   ///< Until it leaves the last material in its path.
    double length = 0;      ///< Of a slot: how far the screw may move to each side (±).
    double angle = 0;       ///< Of a slot: its direction from the face's x axis.
};

/**
 * The sizes of a hole of a type for a screw or an insert (C2, C7): the clearance, the tap drill for Tapped, the insert's hole
 * for Heat-set insert; the counterbore or the flat head. The depth is that of the insert for an insert, else left at 0.
 * `closeness` is `close`, `normal` or `loose`, of a hole that a screw passes through (R-MACH-005 C1).
 */
HoleForm form_of(HoleKind kind, const HoleSize &size, std::string_view closeness = {});

/** How long a 118° drill point is below the bore. */
double tip_length(double diameter);

/** How deep a countersink is below the surface. */
double sink_depth(const HoleForm &form);

/** How deep the head goes in: the counterbore or the countersink; 0 for a hole without one. */
double head_recess(const HoleForm &form);

/** Why the sizes cannot make a hole; nothing when they can. */
std::optional<kernel::Failure> refused(const HoleForm &form);

/**
 * The frame that holes on a flat face are placed in (C5): the plane of the face, the project's origin seen on it, the x
 * axis of the project seen on it (its Y when X runs along the normal), and the outward normal.
 */
kernel::Plane hole_frame(const kernel::Plane &face);

/** A point of a frame from its x and y. */
kernel::Vec3 on_frame(const kernel::Plane &frame, double x, double y);

/** The x and y of a point in a frame, seen along its normal. */
kernel::Point2 in_frame(const kernel::Plane &frame, const kernel::Vec3 &point);

/**
 * The solid that one hole cuts at a point of a frame: from a little above the face into the material, `reach` mm deep when
 * it goes through. Its faces are called `prefix/top`, `/head`, `/seat`, `/bore`, `/cone` and `/bottom`; a slot's walls
 * `prefix/side-1/bore` to `/side-4/bore`.
 */
kernel::Result<Named> hole_tool(const HoleForm &form, const kernel::Plane &frame, const kernel::Point2 &at, double reach,
                                const std::string &prefix);

/** Where one hole lies, and how much material there is below it. */
struct HolePlace {
    kernel::Point2 at;           ///< In the frame.
    std::optional<double> room;  ///< mm of material along the axis from the face; nothing when the hole misses the part.
};

/** The material under a point of a frame, along its axis into the body; nothing when the point is not on the body's face. */
kernel::Result<std::optional<double>> room_at(const kernel::Shape &body, const kernel::Plane &frame, const kernel::Point2 &at);

/** A position centred on a round edge (C5): the centre of the edge seen in the frame, then `radius` mm at `angle` degrees. */
kernel::Result<kernel::Point2> on_round_edge(const kernel::Shape &body, std::uint32_t edge, const kernel::Plane &frame,
                                             double radius, double angle);

/** A thread that a tapped hole records (R-FEAT-017 C1). */
struct ThreadData {
    std::string standard; ///< `ISO metric` or `Unified`.
    std::string size;     ///< Such as `M5`.
    double pitch = 0;
    double depth = 0;     ///< mm; for a hole that goes through, as deep as the material.
    bool left = false;
    bool modelled = false;
};

} // namespace features
