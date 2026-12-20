/**
 * @file
 * Conditions of features (R-PRM-012): a feature built only while a yes/no parameter is yes, or no.
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"

#include <optional>
#include <string>
#include <vector>

namespace core::params {

/** The condition of a feature as people read it, such as `magnets = yes`; nothing for one that is always built. */
std::optional<std::string> condition_text(const Model &model, const Feature &feature);

/**
 * Whether a feature is off because its condition is not met (C2): its parameter has the other value, or no value, or is
 * gone. Not whether it was suppressed by hand.
 */
bool is_off(const Model &model, const Feature &feature);

/** set_condition. */
std::vector<Command> condition_commands();

/**
 * After the parameter `gone` was taken out of `model` (R-PRM-012 C7): conditions on it go to `other`, the parameter that
 * takes its place; replaced by its value, a condition that was met goes, and one that was not leaves its feature suppressed.
 */
void replace_conditions(Model &model, const Parameter &gone, const Parameter *other);

} // namespace core::params
