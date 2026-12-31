/**
 * @file
 * The links between joints and the drives of a project at work (R-MOT-001, R-MOT-002): which movements they join, what the solver
 * gets of them, what the parts state of their ratio, and why one cannot be made. A link has no place of its own: it belongs to the
 * sub-assembly that its joints are in, and is incomplete while one of them is missing or they are not in one sub-assembly.
 */
#pragma once

#include "core/assembly/mates.h"
#include "core/assembly/motion_link.h"
#include "core/assembly/solver.h"
#include "core/model.h"

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace assembly {

/** Null when there is none with this ID. */
std::shared_ptr<const MotionLink> find_link(const core::Model &model, std::string_view id);
std::shared_ptr<const MotorDrive> find_drive(const core::Model &model, std::string_view id);

/** Which free movement of a joint can drive others or be driven by a motor: its turn, else its way; nothing when it has none, or two alike. */
std::optional<std::size_t> drive_freedom(solver::Type type);

/** The movements that a link joins, as places in the list of free movements of their joints. */
struct Joined {
    std::string parent;                 ///< The sub-assembly of its joints.
    std::vector<std::size_t> drivers;   ///< One for each driver.
    std::size_t driven = 0;
    bool turns = false;                 ///< Whether the driven joint turns.
};
/** Nothing while it is incomplete. */
std::optional<Joined> joined(const core::Model &model, const MotionLink &link);
/** Why it is incomplete, and what to do; empty when it is not. */
std::string incomplete(const core::Model &model, const MotionLink &link);

/** What the solver gets of the links that lie in one sub-assembly. */
std::vector<solver::Ratio> ratios(const core::Model &model, const Held &held, const std::string &parent);

/** Takes the parts as they stand now: which way round they go together, and where. */
void take_hold(const core::Model &model, MotionLink &link);
/** The same for the links of a joint that was put together in another way. */
void take_hold_of(core::Model &model, std::string_view mate);
/** Links that no longer fit how the parts stand in a sub-assembly go together from there on. */
void hold_where_they_stand(core::Model &model, const std::string &parent);

/** Takes the sizes that no member typed from the parts (C3). Whether one changed. */
bool take_stated(const core::Model &model, MotionLink &link);
/** The same of a speed: what the motor at the joint states. */
bool take_stated(const core::Model &model, MotorDrive &drive);
/** Which sizes the parts state. */
std::vector<LinkSize> stated(const core::Model &model, const MotionLink &link);
/** What a part states under a name: a parameter of its own, or a setting of a library part in it; nothing when it states none. */
std::optional<double> stated_by(const core::Model &model, const core::Part &part, std::string_view name);
/** The speed that the motor at a joint states in turns per minute. */
std::optional<double> stated_speed(const core::Model &model, const std::string &mate);

/** Why this link cannot be with the others (R-MOT-001 C5); one of them with its ID is left out of account. */
std::optional<Clash> against(const core::Model &model, const MotionLink &link);
/** The drive that moves a joint already, its own or that of a joint linked to it (R-MOT-002 C5); null when none does. */
std::shared_ptr<const MotorDrive> driven_by(const core::Model &model, const std::string &mate);

/** A name that no other link has: this one, or it with a number. */
std::string free_name(const core::Model &model, const std::string &wanted);

/** After every command: drops what has no joint left, and lets the sizes follow the parts. */
void settle_links(const core::Model &before, core::Model &after);

/** Joints were copied under new IDs, and with them instances: so are the links and drives between them. */
void copy_links(core::Model &model, const std::map<std::string, std::string> &became, const std::map<std::string, std::string> &instances);

} // namespace assembly
