/**
 * @file
 * The library of screw and insert sizes that holes are made for (R-FEAT-016 C2, R-MACH-004, R-MACH-005, A-LIB-1): for each the
 * thread, tap drill, clearance, head and insert dimensions, with where they come from. The screws are read from
 * data/holes/screw-holes.json, which names its sources. A hole step stores the ID of its size,
 * and of the numbers only those that were typed over.
 */
#pragma once

#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace features {

/** The standards that a size comes from, by what they say, such as `ISO 273`; the edition and the link are in the data file. */
struct HoleSources {
    std::string thread, tap_drill, clearance, head, flat_head;
};

/** The drill that a table names for a hole. */
struct Drill {
    double diameter = 0; ///< mm
    std::string name;    ///< Such as `#7`, `F` or `17/64`; empty for a metric one.
};

/** One screw with its thread, or one heat-set insert, all lengths in mm. */
struct HoleSize {
    std::string id;         ///< Such as `M3`, `#10`, `#10-32` (a fine thread) or `insert-M3`; what a hole step stores.
    std::string label;      ///< As the list shows it, such as `M5 × 0.8`, `#10-24` or `M3 insert`.
    std::string series;     ///< `metric`, `unc` or `unf`; that of its thread for an insert.
    bool insert = false;    ///< A heat-set insert rather than a screw.
    bool inch = false;      ///< Of the unified inch series.
    double nominal = 0;     ///< Of the thread: its major diameter.
    double pitch = 0;       ///< Of the thread.
    double clearance = 0;   ///< The normal hole a screw passes through; for an insert, the hole it is pressed into.
    Drill close, normal, loose; ///< The hole a screw passes through, by how close it is; none for an insert.
    double socket_head = 0; ///< The head of a socket head cap screw; 0 for an insert.
    double head = 0;        ///< The counterbore for a socket head; for an insert its length.
    double head_depth = 0;  ///< How deep the counterbore is: as deep as the head is high.
    double flat_head = 0;   ///< The countersunk head at the surface; 0 for an insert.
    double sink_angle = 0;  ///< Of the countersunk head, in degrees.
    Drill tap;              ///< The drill before the tap.
    double tap_drill = 0;   ///< Its diameter; nominal less pitch for an insert.
    std::string source;     ///< Where the numbers come from, in one line.
    HoleSources sources;    ///< The same for each number; empty for an insert.
};

/** All sizes, the screws first, in the order of the list. */
const std::vector<HoleSize> &hole_sizes();

/** What the tables call a drill of a diameter in mm, such as `#7`, `F` or `17/64`; empty when they have no name for it. */
std::string drill_named(double diameter);

/** The size with an ID; null when there is none. */
const HoleSize *hole_size(std::string_view id);

/** The insert for a screw (`insert-M3` for `M3`) when `insert`, else the screw of an insert or the screw itself; null when the library has none. */
const HoleSize *matching_size(std::string_view id, bool insert);

/** The thread as a drawing calls it (R-DRW-009 C3): `M5×0.8`, `1/4-20 UNC`; `UNF` for a finer one than the coarse series has. */
std::string thread_name(const HoleSize &size);

/** The diameter that a thread leaves in the middle: a drill below it leaves the tap too much to cut (R-MACH-004 C4). */
double minor_diameter(const HoleSize &size);

/** How much of a full thread is left after a drill, in percent. */
double thread_percent(const HoleSize &size, double drill);

/** How deep the drill goes for a thread of a depth in a hole that does not go through: three pitches more (R-MACH-004 C2). */
double drilled_depth(const HoleSize &size, double thread_depth);

/** The hole for a screw to pass through, by `close`, `normal` or `loose`; the normal one for another word (R-MACH-005 C1). */
double clearance_of(const HoleSize &size, std::string_view closeness);

/** Why a thread cannot be cut after a drill of a member's own; nothing when it can (R-MACH-004 C4). */
std::optional<std::string> refused_drill(const HoleSize &size, double drill);

} // namespace features
