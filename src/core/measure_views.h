/**
 * @file
 * The view `measure` of hc_query(): sizes of one picked face, edge or corner, and what lies between two (R-VIEW-011).
 */
#pragma once

#include "core/queries.h"
#include "core/session.h"

#include <vector>

namespace core::measure_views {

/** The views of the module `measure`: `measure`. */
std::vector<NamedView> views();

/**
 * The view `measure`. Each pick names its body and its kind and either its number, as a click gives it, or the name it was
 * given back the first time, so that it is found again after the model has changed; a corner is found by where it is. Asking
 * adds nothing to the command log and leaves the document as it was (C8). A pick whose part is gone gives a problem that names
 * it and no value (C10).
 */
json::Value read_measure(const Session &session, const json::Value &args);

} // namespace core::measure_views
