/**
 * @file
 * The bodies of an export as a STEP file has them (R-XCH-007).
 */
#pragma once

#include "core/exchange/shapes.h"
#include "core/kernel/step.h"

#include <cstddef>
#include <string>
#include <vector>

namespace core::exchange {

/** The form with an ID: `ap242`, or `ap214` for programs that do not read that. */
kernel::StepForm step_form(const std::string &id);

/**
 * The bodies for kernel::write_step(). A part that has one body, or the same shape at several places, gives the product its name;
 * otherwise each body is a product of its own name.
 */
std::vector<kernel::StepOut> step_bodies(const std::vector<const Source *> &bodies);

/** How many threads these bodies only show: a STEP file has plain holes for them (C5). */
std::size_t plain_threads(const std::vector<const Source *> &bodies);

} // namespace core::exchange
