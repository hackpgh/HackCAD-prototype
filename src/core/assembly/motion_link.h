/**
 * @file
 * A link between joints of an assembly (R-MOT-001), such as a gear pair or a belt: when one joint moves, the other goes with it. And
 * the drive of a joint by a motor (R-MOT-002). The code says `mate` for a joint; motion_links.h has them at work.
 */
#pragma once

#include "core/json.h"

#include <array>
#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

enum class LinkKind { gears, belt, screw, rack };

/** What the ratio of a link is worked out from; lengths in mm. */
enum class LinkSize { teeth, driven_teeth, pitch, lead, module };
inline constexpr std::size_t LINK_SIZES = 5;

/** The parts that the belt of a belt drive goes round, and what it holds (R-MOT-006). Its way and its length follow from where they stand. */
struct BeltRun {
    std::vector<std::string> wheels = {}; ///< The IDs of the instances of the pulleys and idlers, that of the motor first.
    bool closed = false;                  ///< A closed loop, not an open belt whose ends go into a clamp.
    std::string clamp = {};               ///< The ID of the instance that holds the belt; empty when none does.
    std::array<double, 3> at{};           ///< Where the belt goes through it, in the axes of its part.
    std::optional<double> loop = {};      ///< The length of the closed loop that was chosen.
    std::optional<double> slot = {};      ///< How far the idler can be moved in its slot, to either side.
    json::Object unknown = {};            ///< As in MotionLink.
};

struct MotionLink {
    std::string id = {};                ///< `link-` and a number.
    std::string name = {};              ///< What people see, such as `Belt drive 2`.
    LinkKind kind = LinkKind::gears;
    std::vector<std::string> drivers = {}; ///< The IDs of the joints that turn. Several are driven together (R-MOT-001 C6).
    std::string driven = {};            ///< The ID of the joint that goes with them; that of a cylindrical driver when a lead screw is one joint.
    std::array<double, LINK_SIZES> sizes{20, 20, 2, 8, 1}; ///< In the order of LinkSize.
    std::array<bool, LINK_SIZES> typed{}; ///< A member gave it, so it does not follow the parts.
    std::vector<bool> opposed = {};     ///< For each driver: going up with it is going down with the driven joint, as they lie.
    bool reverse = false;               ///< A member turned that round (C7).
    std::vector<double> offsets = {};   ///< For each driver: where the driven joint stands when that driver is at 0.
    int steps = 200, microsteps = 16;   ///< Of the motor: steps in a turn, and into how many the driver board splits each (C8).
    std::optional<BeltRun> belt = {};   ///< Of a belt drive that was made between pulleys.
    json::Object unknown = {};          ///< Fields that a newer HackCAD wrote, kept.

    double size(LinkSize which) const { return sizes[static_cast<std::size_t>(which)]; }
};

/** A motor that turns or moves a joint at a steady speed (R-MOT-002). */
struct MotorDrive {
    std::string id = {};       ///< `drive-` and a number.
    std::string mate = {};     ///< The ID of the joint.
    double speed = 0;          ///< Turns per minute, or mm in a second; below 0 the other way (C3).
    bool typed = false;        ///< A member gave it, so it does not follow the part.
    json::Object unknown = {}; ///< As in MotionLink.
};

/** Its name in files: `gears`, `belt`, `screw` or `rack`. */
std::string_view name_of(LinkKind kind);
LinkKind link_kind_named(std::string_view name);
/** What people read: `Gear pair`, `Belt drive`, `Lead screw` or `Rack and pinion`. */
std::string_view said(LinkKind kind);
/** `teeth`, `driven_teeth`, `pitch`, `lead` or `module`. */
std::string_view name_of(LinkSize size);
/** The sizes that the ratio of a kind is worked out from; `turns` says whether the driven joint turns. */
std::vector<LinkSize> sizes_of(LinkKind kind, bool turns);

/** How far the driven joint goes for a degree of a driver, in degrees or mm (C3), and the same with the direction of one driver. */
double per_degree(const MotionLink &link, bool turns);
double per_degree(const MotionLink &link, bool turns, std::size_t driver);

json::Value to_json(const MotionLink &link);
json::Value to_json(const MotorDrive &drive);
/** Read what fits `motion_link` and `motor_drive` in the schema. */
MotionLink motion_link_of(const json::Value &value);
MotorDrive motor_drive_of(const json::Value &value);

} // namespace assembly
