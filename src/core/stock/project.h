/**
 * @file
 * The stocks of a project (R-WOOD-002, M-STOCK-1): choosing one for the project, for parts, for what is drawn next and for the
 * board at the origin, changing its sizes and what it is milled to, and the view `stock` that lists them. The project keeps a
 * copy of each stock, so it opens without the library; core/params/stock_sizes.h works out its values.
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"
#include "core/queries.h"

#include <memory>
#include <string_view>
#include <vector>

namespace stock {

/** use_stock and change_stock. */
std::vector<core::Command> commands();

/** The copy that the project has of a stock, with what was changed in it; null when it has none. */
std::shared_ptr<const core::Source> own_copy(const core::Model &model, std::string_view id);

/** The view `stock`. */
std::vector<core::NamedView> views();
std::vector<core::ApartView> apart_views();

/** `view:stock` in the schema: the stocks of a project, that of the project first. */
json::Value project_json(const core::Model &model);

} // namespace stock
