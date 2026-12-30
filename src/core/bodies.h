/**
 * @file
 * From what a document says to shapes.
 */
#pragma once

#include "core/eval/cache.h"
#include "core/eval/plan.h"
#include "core/kernel/kernel.h"
#include "core/model.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>

namespace core {

/** Why there is no shape of a mesh from a file (R-XCH-008 C5). */
inline constexpr const char *NO_EXACT_FACES = "A mesh has no exact faces to work on.";

/**
 * The shape of a body, which has the ID of the feature that made it; nothing when there is no such body. Commands and
 * views that name a face or an edge of a body ask here, on the thread of the document: the answer depends on the model
 * alone, never on how far a rebuild is. It comes from the cache of the rebuilds when one of them made it; otherwise it
 * is computed now, and the rebuild finds it there. A mesh from a file fails with NO_EXACT_FACES.
 */
std::optional<kernel::Result<kernel::Shape>> shape(const Model &model, std::string_view body);

/** The same with the names of its faces. */
std::optional<kernel::Result<std::shared_ptr<const eval::Solid>>> solid(const Model &model, std::string_view body);

/** The same of a plan, such as one with some steps left out. */
std::optional<kernel::Result<std::shared_ptr<const eval::Solid>>> solid(const eval::Plan &plan, std::string_view body);

/** The name a body goes by: its own, as a split gives it, or that of its part; its ID when it has neither. */
std::string body_name(const Model &model, const std::string &id, const std::string &own, const std::string &part);

} // namespace core
