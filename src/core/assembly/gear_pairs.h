/**
 * @file
 * A pair of printed gears at work (R-MOT-003, R-MOT-004). There is no record of its own for one: a pair is a link of the kind Gears
 * whose two joints turn parts that have a step `gear`. So whatever moves, copies or deletes parts, joints and links has it right.
 */
#pragma once

#include "core/assembly/mate.h"
#include "core/assembly/mates.h"
#include "core/assembly/motion_link.h"
#include "core/features/gear_mesh.h"
#include "core/features/gear_teeth.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>

namespace assembly {

/** One gear of a pair. */
struct GearAt {
    std::shared_ptr<const Mate> joint;       ///< It turns the gear.
    std::shared_ptr<const core::Part> part;
    std::shared_ptr<const core::Feature> gear; ///< Its step.

    std::string instance() const { return joint->moving.body(); }
    /** Whether it stands on a shaft that was picked, which it cannot leave. */
    bool on_shaft() const { return joint->still.sort != Sort::whole; }
};

/** Two gears that a link turns together; the pinion is the one that drives. */
struct GearPair {
    std::shared_ptr<const MotionLink> link;
    GearAt pinion, gear;

    bool fixed() const { return pinion.on_shaft() || gear.on_shaft(); }
};
/** Nothing when the link is of another kind, or turns something else. */
std::optional<GearPair> pair_of(const core::Model &model, const MotionLink &link);
/** The pair in which a joint turns a gear. */
std::optional<GearPair> pair_at(const core::Model &model, const std::string &mate);

/** The teeth of both. Each gear keeps its own; those of the large one count for what both have (R-MOT-003 C8). */
features::gear::Pair teeth_of(const core::Model &model, const GearPair &pair);

/** How the pinion stands, seen along the axis of the large gear. Angles in degrees. */
struct Stands {
    double distance = 0;
    double direction = 0; ///< From the x axis.
    double turn = 0;      ///< Where the first tooth of the pinion points.
    double height = 0;    ///< Of its origin above that of the large gear.
    double way = 1;       ///< -1 when its axis points the other way.
    double lean = 0;      ///< Between the axes.
};
/** In the axes of the large gear as it is turned now. */
Stands stands(const core::Model &model, const GearPair &pair);
/** In those of what the large gear turns on, where a direction stays when the gears turn. */
Stands placed(const core::Model &model, const GearPair &pair);

/** Both gears as the check for a full turn takes them, with the ratio that the link has. */
features::gear::Standing standing(const core::Model &model, const GearPair &pair);

/** Turns the pinion on its axis by less than a tooth, so that its teeth lie in the gaps of the other gear (R-MOT-004 C4). */
void mesh(core::Model &model, const GearPair &pair);
/** Sets the pinion of a pair that stands on a face to a distance from the large gear, in a direction as placed() has it. */
void put_pinion(core::Model &model, const GearPair &pair, double distance, double direction);

/** Inserts what `source` names, as `insert_instance` has it, at a place in a sub-assembly. It is the last instance of the model then. */
std::optional<Clash> insert(core::Model &model, const std::string &parent, json::Object source, const kernel::Motion &at);

/** Where a gear stands in its sub-assembly, and where the part that it turns on does. */
kernel::Motion gear_at(const core::Model &model, const GearAt &gear);
kernel::Motion host_at(const core::Model &model, const Mate &joint);
/** The nozzle of the printer, in mm; 0.4 without one. */
double nozzle_of(const core::Model &model);
/** Takes over a joint that was changed. */
void keep(core::Model &model, Mate joint);

} // namespace assembly
