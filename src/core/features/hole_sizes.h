/**
 * @file
 * The library of screw and insert sizes that holes are made for (R-FEAT-016 C2, A-LIB-1): for each the clearance, head,
 * tap-drill and insert dimensions, with where they come from. A hole step stores the ID of its size, never the numbers.
 */
#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace features {

/** One screw or heat-set insert, all lengths in mm. */
struct HoleSize {
    std::string id;         ///< Such as `M3`, `#10` or `insert-M3`; what a hole step stores.
    std::string label;      ///< As the list shows it, such as `M3` or `M3 insert`.
    bool insert = false;    ///< A heat-set insert rather than a screw.
    bool inch = false;      ///< Of the unified inch series.
    double nominal = 0;     ///< Of the thread.
    double pitch = 0;       ///< Of the thread.
    double clearance = 0;   ///< The hole a screw passes through; for an insert, the hole it is pressed into.
    double head = 0;        ///< The counterbore for a socket head; for an insert its length.
    double head_depth = 0;  ///< How deep the counterbore is.
    double flat_head = 0;   ///< The countersunk head at the surface; 0 for an insert.
    double sink_angle = 0;  ///< Of the countersunk head, in degrees.
    double tap_drill = 0;   ///< Nominal less pitch.
    std::string source;     ///< Where the numbers come from.
};

/** All sizes, the screws first, in the order of the list. */
const std::vector<HoleSize> &hole_sizes();

/** The size with an ID; null when there is none. */
const HoleSize *hole_size(std::string_view id);

/** The insert for a screw (`insert-M3` for `M3`) when `insert`, else the screw of an insert or the screw itself; null when the library has none. */
const HoleSize *matching_size(std::string_view id, bool insert);

/** The thread as a drawing calls it (R-DRW-009 C3): `M5×0.8`, `1/4-20 UNC`; `UNF` for a finer one than the coarse series has. */
std::string thread_name(const HoleSize &size);

} // namespace features
