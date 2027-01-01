/**
 * @file
 * The places of the files of linked boards in a project file (R-ELEC-020 C6). In memory a path is always whole. In the file it is
 * relative to the project, so that a folder with both can be moved, and does not say whose folder it is.
 */
#pragma once

#include "core/model.h"

#include <string>

namespace core::electronics {

/** A path as the project file at `project` has it: relative with `/` when they share more than the root, otherwise as it is. */
std::string near_path(const std::string &path, const std::string &project);
/** The whole path of what near_path() gave. */
std::string whole_path(const std::string &path, const std::string &project);

/** The model as the project file has it. */
Model with_near_paths(Model model, const std::string &project);
/** The model that was read from the project file. */
Model with_whole_paths(Model model, const std::string &project);

} // namespace core::electronics
