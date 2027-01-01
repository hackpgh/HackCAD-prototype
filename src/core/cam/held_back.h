/**
 * @file
 * Machines whose failed air-cut test could not be saved (R-CAM-030 C14). Their file still says that they are ready, so for as long as the
 * program runs they are kept here, and load_machines() has them instead of what the file says.
 */
#pragma once

#include "core/cam/machine.h"

#include <string>
#include <vector>

namespace core::cam {

/** From now on the machine counts as it is given, for the member with this folder. Safe to call from every thread. */
void hold_back(const std::string &member_folder, const Machine &machine);

/** Its file is right again. */
void release(const std::string &member_folder, const std::string &id);

/** Puts what is held back for a member in the place of what was read. */
void apply_held_back(const std::string &member_folder, std::vector<Machine> &machines);

} // namespace core::cam
