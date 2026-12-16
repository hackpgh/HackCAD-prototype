/**
 * @file
 * What shells are told of rebuilds, as JSON. The schema describes it: `event:rebuild_...` and `view:rebuild`.
 */
#pragma once

#include "core/eval/worker.h"
#include "core/json.h"

namespace eval {

/** An event for hc_poll_events(). */
json::Value to_json(const Event &event);

/** The view `rebuild`: how every step of the model on the screen stands, and whether a newer one is being made. */
json::Value read_rebuild(const Worker &worker, json::Value sketches);

} // namespace eval
