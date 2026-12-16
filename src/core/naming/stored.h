/**
 * @file
 * What a file remembers of a chosen part beside its name (R-HIST-005 C1).
 */
#pragma once

#include "core/json.h"
#include "core/naming/reference.h"

#include <optional>

namespace naming {

/** As files have it, in the member `seen` beside a path. */
json::Value to_json(const Fingerprint &seen);

/** Reads it; nothing when it is not one. */
std::optional<Fingerprint> fingerprint_from(const json::Value &value);

} // namespace naming
