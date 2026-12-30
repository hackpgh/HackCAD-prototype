/**
 * @file
 * The commands of links between joints and of motors (R-MOT-001, R-MOT-002): `add_link`, `edit_link`, `delete_links`, `add_drive`,
 * `edit_drive`, `delete_drives`, and `drive_joint`, which brings a joint to a value with all that goes with it.
 */
#pragma once

#include "core/assembly/mate_commands.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include <string>
#include <variant>
#include <vector>

namespace assembly {

/** `add_link` or `edit_link` with their arguments; the link is the last one, or the one with the ID in the arguments. */
Tried try_link(const core::Model &model, const std::string &type, const json::Value &args);

/** Where a joint came when it was brought to a value. */
struct Driven {
    core::Model model;
    double value = 0;
    std::string stopped = {}; ///< In plain words why it did not get further; empty when it arrived.
};
/** Takes the arguments of `drive_joint`. A limit or parts that cannot go further are no refusal: the joint stops there. */
std::variant<Driven, Clash> drive_joint(const core::Model &before, const json::Value &args);

std::vector<core::Command> link_commands();

} // namespace assembly
