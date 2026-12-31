#pragma once

/**
 * @file
 * The belt of a belt drive as its pulleys stand (R-MOT-006): its way in the sub-assembly, whether the pulleys are in line, and which
 * way it takes along what it holds. All is worked out from the parts, so it follows them (C9). A link of kind belt has it when it has
 * a BeltRun.
 */

#include "core/assembly/mates.h"
#include "core/assembly/motion_link.h"
#include "core/features/belt_loop.h"
#include "core/kernel/kernel.h"
#include "core/kernel/motion.h"
#include "core/model.h"

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** A GT2 belt of 6 mm: its width and how far it reaches from its pitch line to the teeth and to the back, in mm. */
inline constexpr double BELT_WIDTH = 6, BELT_TEETH = 1.004, BELT_BACK = 0.376;
/** Pulleys that are out of line by more, in mm or in degrees, are told (C6). */
inline constexpr double IN_LINE = 0.5, PARALLEL = 0.5;
/** The belt has to hold on to this many teeth of a pulley that drives or is driven (C8). */
inline constexpr double LEAST_CONTACT = 6;

/** A pulley or idler as it stands. */
struct BeltWheel {
    std::string way;    ///< To its instance from the sub-assembly inwards.
    std::string name;
    kernel::Motion at;  ///< The middle of where the belt lies on it, z along its axis; in the sub-assembly.
    double teeth = 0, pitch = 0;
};
/** The pulley or idler at a place; a clash when that is none. */
std::variant<BeltWheel, Clash> belt_wheel(const core::Model &model, const std::string &parent, const std::string &way);

struct BeltPath {
    std::string parent;
    std::vector<BeltWheel> wheels;
    kernel::Motion frame; ///< In the sub-assembly: the first pulley at the origin, the second on the x axis, z along the axis of the first.
    std::vector<features::belt::Wheel> flat; ///< The wheels in it.
    features::belt::Loop loop;
    std::size_t off_wheel = 0, lean_wheel = 0; ///< Those that are most out of line.
    double off = 0, lean = 0; ///< By so much, in mm along the axis and in degrees; `off` has a sign.

    bool in_line() const;
};
std::variant<BeltPath, Clash> belt_path(const core::Model &model, const std::string &parent, const std::vector<std::string> &ways);
/** That of a link; nothing when it has none, or its pulleys stand so that no belt goes round them. */
std::optional<BeltPath> belt_path(const core::Model &model, const MotionLink &link);

/** The place on the straight runs that is nearest to a point of the sub-assembly. */
struct OnBelt {
    std::size_t run = 0;
    features::belt::Point at;
    double off = 0; ///< How far the point is from there, in mm.
};
/** The same on the runs that go along a direction, to 10 degrees; `off` is infinite when none does. */
OnBelt nearest_run(const BeltPath &path, const kernel::Vec3 &point, const std::optional<kernel::Vec3> &along = std::nullopt);
/** The direction of a run in the sub-assembly, as the belt goes when the first pulley turns counter-clockwise in the frame. */
kernel::Vec3 way_of(const BeltPath &path, std::size_t run);

/** Where the belt goes through what holds it; nothing when it is open and that is gone. */
std::optional<OnBelt> at_clamp(const core::Model &model, const MotionLink &link, const BeltPath &path);

/** Whether the driven joint goes down when that of the motor goes up, by the way of the belt; nothing without a belt. */
std::optional<bool> belt_opposed(const core::Model &model, const MotionLink &link);

/** The direction that a joint moves along or turns about, in its sub-assembly. */
kernel::Vec3 joint_axis(const core::Model &model, const Mate &mate);

/** The joint of a type that moves an instance, or what is fixed to it; one that holds it as the moving part first. */
std::shared_ptr<const Mate> joint_moving(const core::Model &model, const std::string &parent, const std::string &body, solver::Type type, bool through_fixed);

/** Takes out what is no longer there; a belt without two pulleys is none. Whether something changed. */
bool sweep_belt(const core::Model &model, MotionLink &link);

/** A belt to buy for a belt drive: its length round the pulleys, or that of the closed loop that was chosen. */
struct BoughtBelt {
    std::string name; ///< Of the belt drive.
    double length = 0;
    bool closed = false;
    std::size_t count = 0; ///< As often as its sub-assembly is placed.
};
std::vector<BoughtBelt> belts_of(const core::Model &model);

/** The pieces of the belt in the project, where its sub-assembly is placed first; none when that is not placed. */
std::vector<kernel::Shape> belt_shapes(const core::Model &model, const BeltPath &path);

} // namespace assembly
