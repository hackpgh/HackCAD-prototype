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

/**
 * The shape of a body, which has the ID of the feature that made it; nothing when there is no such body. Commands and
 * views that name a face or an edge of a body ask here, on the thread of the document: the answer depends on the model
 * alone, never on how far a rebuild is. It comes from the cache of the rebuilds when one of them made it; otherwise it
 * is computed now, and the rebuild finds it there.
 */
std::optional<kernel::Result<kernel::Shape>> shape(const Model &model, std::string_view body);

} // namespace core
