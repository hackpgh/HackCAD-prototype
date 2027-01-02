/**
 * @file
 * Where cuts that come before an isolation have taken the blank away: a bit that is to touch the copper there would sink in and give a
 * height that is too low (R-CAM-037 C23).
 */
#pragma once

#include "core/cam/job.h"
#include "core/cam/simulation.h"
#include "core/cam/space.h"
#include "core/cutting/pieces.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::cam {

// trace: R-CAM-037.C23
/** What the setups before one, and the operations before its first isolation, take away of the side that looks up in it. */
class CutBefore {
  public:
    /** @param program of a job with its height maps off, without what comes later */
    CutBefore(const Program &program, const Job &job, std::size_t setup);

    /** The cut that takes something away nearer to a point of the setup than `radius`, such as `Holes in setup Bottom`; empty when none does. */
    std::string cut_at(cutting::Point p, double radius) const;

  private:
    /** A piece of the way of a bit, in the coordinates of the setup. */
    struct Way {
        cutting::Point from, to;
        double radius = 0;
        std::size_t name = 0;
    };
    /** What drops out of the blank inside of a contour that goes through it. */
    struct Opening {
        Space edge; ///< In the coordinates of the setup that cuts it, which `frame` belongs to.
        Frame frame;
        std::size_t name = 0;
    };
    void add(const Program &program, std::size_t from, const Planned &operation, bool inside);

    Frame frame_;
    std::vector<std::string> names_;
    std::vector<Way> ways_;
    std::vector<Opening> openings_;
};

/** So far from a cut the bit has to touch at least, in mm: there is a burr, and nobody places a board better. */
inline constexpr double BESIDE_A_CUT = 0.1;
/** Of the widest bit that cuts an isolation of a setup: one of them measures. */
double bit_radius(const PlannedSetup &setup);
// trace: R-CAM-037.C23
/** Why heights of a setup are not used: one was measured where the blank is cut away before. Empty when none was. */
std::string cut_away_fault(const CutBefore &cut, const PlannedSetup &setup, const HeightMap &map);

} // namespace core::cam
