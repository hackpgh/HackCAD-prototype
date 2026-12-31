/**
 * @file
 * The round holes of a part as the machine meets them (R-CAM-013, R-CAM-014 C1): where they stand, how deep they are, and whether the
 * bit gets to them from above.
 */
#pragma once

#include "core/cam/workpiece.h"
#include "core/cutting/profile.h"
#include "core/kernel/bores.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace core::cam {

/** A hole with straight walls, in the coordinates of the setup. */
struct RoundHole {
    std::uint32_t face = 0; ///< One of its walls.
    cutting::Point at = {};
    double radius = 0;
    double top = 0;    ///< Where its wall ends above.
    double bottom = 0; ///< As far down as it has its full width.
    double apex = 0;   ///< The deepest point of the cone at its foot; `bottom` where that is flat.
    double mouth = 0;  ///< The top of a cone that opens above it; `top` where there is none.
    bool through = false; ///< Nothing of the part lies under it.
};

/** A cone that opens upwards, as for the head of a screw. */
struct ConeHole {
    std::uint32_t face = 0;
    cutting::Point at = {};
    double surface = 0;  ///< Of its wide end.
    double radius = 0;   ///< There.
    double under = 0;    ///< The radius of the hole that takes its middle away; 0 when there is none.
    double angle = 0;    ///< Of the whole cone, in degrees.
    std::optional<double> lowest = {}; ///< The bottom of the hole below it; nothing when that goes through.
};

/** The holes in the chosen faces, or in `problem` why one of them cannot be cut. */
template <class Hole> struct HolesFound {
    std::vector<Hole> holes = {};
    std::string problem = {};
};

/** What of a workpiece is round and hollow. */
class HoleReader {
  public:
    explicit HoleReader(const Workpiece &piece);

    HolesFound<RoundHole> round(const std::vector<std::uint32_t> &faces) const;
    HolesFound<ConeHole> cones(const std::vector<std::uint32_t> &faces) const;

    /** All hollow walls that stand on the same axis. */
    std::vector<std::uint32_t> on_axis(cutting::Point at) const;

    /**
     * Whether a bit gets down to a height without touching the part above it.
     * @param rise  how much wider the bit gets for every mm above its tip; 0 for one with straight sides
     * @param narrow how far out its end is flat, in mm
     */
    bool is_free(cutting::Point at, double tip, double from, double radius, double narrow, double rise) const;

  private:
    /** A wall as it lies in the setup. */
    struct Wall {
        std::uint32_t face = 0;
        bool cone = false;
        cutting::Point at = {};
        double top = 0, bottom = 0;       ///< Heights of its ends.
        double above = 0, below = 0;      ///< Radii there.
        double sweep = 0;
    };
    const Wall *wall(std::uint32_t face) const;
    /** Whether the walls on the same axis at the same height go all the way round. */
    bool is_whole(const Wall &wall) const;
    bool open_below(cutting::Point at, double z, double radius) const;

    const Workpiece &piece_;
    std::vector<Wall> walls_;
    std::vector<std::uint32_t> leaning_; ///< Round walls that do not stand upright here.
};

} // namespace core::cam
