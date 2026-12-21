/**
 * @file
 * What a project can export, for the sheet that asks (R-XCH-003): the view `export`.
 */
#pragma once

#include "core/queries.h"

#include <vector>

namespace core::exchange {

/** The view `export`, for modules.cpp. */
std::vector<NamedView> views();

} // namespace core::exchange
