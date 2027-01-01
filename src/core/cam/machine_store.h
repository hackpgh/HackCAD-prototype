/**
 * @file
 * Keeping the machines that members set up (M-CAM-1, R-CAM-029): in the folder of a member as they are, in the space library only when
 * they are ready, with what was changed, by whom and when.
 */
#pragma once

#include "core/cam/machine.h"
#include "core/json.h"
#include "core/refusal.h"

#include <optional>
#include <string>

namespace core::cam {

/** The folders in UTF-8; `space` is empty without a space. */
struct MachineFolders {
    std::string member, space = {};
};

/**
 * Keeps a machine in `machines` of the member's folder, ready or not (C8, C10). A new one gets an ID that no other machine has. The G-code
 * template of a file that is there already stays as it is there, because only an editor changes it.
 */
std::optional<Refusal> keep_machine(const MachineFolders &folders, Machine &machine);

/** Who shares a machine. */
struct Sharing {
    std::string who, date;
    std::string replaces = {}; ///< content_of() what somebody saw and agreed to replace, when the space has another one than the machine is made from.
};

/** What became of it. */
struct Shared {
    std::optional<Refusal> refusal = {};
    std::optional<Machine> newer = {}; ///< What the space has when it is not what the machine is made from; nothing was saved.
};

/** Saves a ready machine for everyone in the space (C9). The version before stays in `machines-earlier`, where nothing is written over (C11). */
Shared share_machine(const MachineFolders &folders, Machine &machine, const Sharing &sharing);

/** Does one step of the wizard: `machine_setup_request` of the schema, which has checked it, and `machine_setup` as the answer. */
json::Value set_up_machine(const json::Value &request);

} // namespace core::cam
