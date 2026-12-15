/**
 * @file
 * Sets of parameters that go from one project to another as text (R-PRM-011): written by the view `parameter_set`, looked
 * at before they are added by the view `parameter_paste`, and added by the command `paste_parameters`.
 */
#pragma once

#include "core/commands.h"
#include "core/session.h"

#include <variant>

namespace core::params {

/** The view `parameter_set`: the parameters with some IDs as text, with the values of those they use besides. */
json::Value read_set(const Session &session, const json::Value &args);

/** The view `parameter_paste`: what `paste_parameters` would do with the same arguments, and what there is to choose. */
json::Value read_paste(const Session &session, const json::Value &args);

/** Adds a set in a group of the project in one step. A name that is there already keeps its value unless the arguments say otherwise. */
std::variant<Applied, Refusal> paste_parameters(const Model &before, const json::Value &args);

} // namespace core::params
