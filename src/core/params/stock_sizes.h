/**
 * @file
 * The sizes of the stocks of a project (R-WOOD-002): what a rough board is milled to, by a formula like any other, and the
 * sizes that `stock.thickness` and `stock.width` give. A stock is a Source whose `values` are the sizes that count; its other
 * fields, kept in `unknown`, are `actual`, the sizes it is bought in, and `milled` {`kind`, `formula`, `typed`}.
 */
#pragma once

#include "core/model.h"
#include "core/refusal.h"

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace core::params {

class Names;

/** One of the stocks of a model, with what its values are called: `stock` for that of the project, `part-1.stock` for one of a part. */
using StockChange = std::function<std::shared_ptr<const Source>(const std::shared_ptr<const Source> &, const std::string &key)>;

/** Gives each stock of a model, also the next one and the one that lies at the origin, what `change` makes of it; the same pointer changes nothing. */
void change_stocks(Model &model, const StockChange &change);

/** Every stock of a model once by its ID, that of the project first, then those of the parts, the next one and the one laid out. */
std::vector<std::shared_ptr<const Source>> stocks_of(const Model &model);

/** What a stock is milled to: `formula` and `typed`, as Feature::formulas has them, and `kind`; null when it is not. */
const json::Value *milled(const Source &source);

/** Whether a board is milled to a square, so that its width follows too. */
bool milled_square(const Source &source);

/** The size to which a board is milled in mm, or why there is none: it has no value, is no size, or the board is too small. */
Result milled_size(const Names &names, const Source &source);

/** A stock with the values that follow from its own sizes and from what it is milled to; those it had when that has no size. */
std::shared_ptr<const Source> with_values(const Names &names, const std::shared_ptr<const Source> &source);

/**
 * Works out the stocks whose formula uses one of these parameters.
 * @return what the values of those that changed are called, for settling what uses them
 */
std::vector<std::string> settle_stocks(Model &model, const std::set<std::string, std::less<>> &ids);

/** Refuses a change after which a stock is milled to no size, or to more than the board has, that was not so before (R-WOOD-002 C4). */
std::optional<Refusal> refuse_milled(const Model &before, const Model &after);

} // namespace core::params
