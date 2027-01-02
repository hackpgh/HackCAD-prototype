/**
 * @file
 * Where the bodies of a project are at any time of a motion study, also between two of its moments, and how far one moves against
 * another (R-MOT-009 C1). study_collisions.h looks with it for parts that hit each other.
 */
#pragma once

#include "core/assembly/placed_parts.h"
#include "core/assembly/scene.h"
#include "core/assembly/study_run.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace assembly {

/** A time of a study: a moment, and how much of the way to the next one. */
struct Instant {
    std::size_t moment = 0;
    double share = 0; ///< From 0 to 1.

    bool operator==(const Instant &) const = default;
};

/** The corners of a box. */
std::array<Vec3, 8> corners(const Box &box);

class MovingBodies {
  public:
    /** `run` and the bodies stay where they are while this is used. */
    MovingBodies(const core::Model &model, const StudyRun &run, const std::vector<const PlacedBody *> &bodies);

    std::size_t count() const { return bodies_.size(); }
    const PlacedBody &body(std::size_t i) const { return *bodies_[i].body; }
    /** Around a body in the axes of its part. */
    const Box &box(std::size_t i) const { return bodies_[i].box; }

    double time(const Instant &when) const;
    /** Where an instance that moves stands in its sub-assembly. */
    kernel::Motion instance_at(std::size_t moved, const Instant &when) const;
    /** Where a body stands in the project. */
    kernel::Motion at(std::size_t body, const Instant &when) const;

    /** Around all places that a body takes from one moment to another. */
    Box swept(std::size_t body, std::size_t first, std::size_t last) const;

    /** Whether two bodies stand to each other in another way at any moment. */
    bool move_against(std::size_t a, std::size_t b, std::size_t first, std::size_t last) const;

    /** How far the fastest point of two bodies goes against the other body, in mm, and how far they turn against each other, in degrees. */
    struct Movement {
        double way = 0, turn = 0;
    };
    Movement between(std::size_t a, std::size_t b, std::size_t moment, double from, double to) const;
    /** They are at least this far apart. */
    double least_gap(std::size_t a, std::size_t b, const Instant &when) const;

  private:
    struct Body {
        const PlacedBody *body = nullptr;
        Box box;
        /** Its instances from the inside out: one that moves, or where one stands that does not. */
        struct Link {
            std::optional<std::size_t> moved;
            kernel::Motion at;
        };
        std::vector<Link> chain;
    };
    const StudyRun &run_;
    std::vector<Body> bodies_;
};

} // namespace assembly
