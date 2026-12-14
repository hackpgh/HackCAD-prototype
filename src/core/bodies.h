/**
 * @file
 * From what a document says to shapes.
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/model.h"

#include <optional>
#include <string_view>

namespace core {

/** Computes the shape of a body, which has the ID of the feature that made it; nothing when there is no such body. */
std::optional<kernel::Result<kernel::Shape>> shape(const Model &model, std::string_view body);

} // namespace core
