/**
 * @file
 * The views `print_orient` (R-PRT-006) and `print_supports` (R-PRT-007), both of which can be read apart, and the command
 * `set_orientation` (R-PRT-006 C6).
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <vector>

namespace core::print {

/** The candidates of a body, or with `face` the one lying on that face. */
json::Value read_orient(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/** The overhangs of the printed bodies, each lying as chosen or as recommended, with their triangles and hatching. */
json::Value read_supports(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/** `print_orient` and `print_supports`, read on the thread of the document. */
std::vector<NamedView> orient_views();
/** The same, read apart. */
std::vector<ApartView> orient_apart_views();

/** The command `set_orientation`. */
std::vector<Command> orient_commands();

} // namespace core::print
