/**
 * @file
 * Parts cut from a stock (R-WOOD-003, R-WOOD-004): the commands `add_stock_cut`, which makes a part with its stock and its first
 * step, the rectangle, in one, and `edit_stock_cut`, and the view `stock_cuts` with the finished size of each part and the way its
 * grain runs. A cut list, a sheet layout and plans read that view. The step itself is in core/eval/model_stock.h.
 */
#pragma once

#include "core/commands.h"
#include "core/eval/plan.h"
#include "core/model.h"
#include "core/queries.h"
#include "core/stock/library.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace stock {

/** add_stock_cut, edit_stock_cut, and add_stock_bar and edit_stock_bar for metal (R-MACH-001). */
std::vector<core::Command> cut_commands();

/** The view `stock_cuts`. */
std::vector<core::NamedView> cut_views();

/** What a sort of part from a stock is called: the type of its step, the name of the step and that of a part without a name. */
struct CutType {
    std::string type, step, part;
};
/** A part from a stock with its first step: one entry in the undo list (R-WOOD-003 C1, C3, C6). `args` has the settings of the step and `name`. */
std::variant<core::Applied, core::Refusal> add_cut(const core::Model &before, const json::Value &args, const CutType &called,
                                                   std::shared_ptr<const core::Source> stock);
/** What is done with the new step before it is built, such as moving what it holds. */
using Prepare = std::function<std::optional<core::Refusal>(core::Model &model, core::Feature &feature)>;
/** A new part with its first step, from a stock or, where `stock` is null, from none. */
std::variant<core::Applied, core::Refusal> add_part(const core::Model &before, const json::Value &args, const CutType &called,
                                                    const std::shared_ptr<const core::Source> &stock, const Prepare &prepare);
/** Changes the settings of such a step; refused when the stock cannot give the part. */
std::variant<core::Applied, core::Refusal> edit_cut(const core::Model &before, const json::Value &args, const std::string &type);
/** Why a step cannot be made, as the plan of the model says it (R-WOOD-003 C4). */
std::optional<core::Refusal> refused(const core::Model &model, const std::string &id);

/** The step that cut a body from its stock, that of the whole for a piece split off; null when the body is not from a stock. */
const eval::Step *cut_step(const eval::Plan &plan, const eval::Body &body);
/** The size of a body along the sides that its step gave it, after all its steps (C5). */
std::optional<Sizes> finished_size(const core::Model &model, const std::string &body, const eval::Step &step);
/** The blank that a turned part is bought and sawn as (R-WOOD-013 C7); nothing for a part that is not turned. */
std::optional<Sizes> blank_size(const eval::Body &body, const eval::Step &step);
/** The same as finished_size() of a shape that the body has or is a piece of. */
std::optional<Sizes> finished_size(const kernel::Shape &shape, const eval::Step &step);

/** Where a new thing stands, as `at`: at the origin in an empty project, else to the right of everything, on a whole inch or 10 mm. */
json::Value free_place(const core::Model &model);

/** `view:stock_cuts` in the schema: the bodies cut from a stock, with the parts of cabinets and glued-up panels, in history order. */
json::Value read_cuts(const core::Session &session, const json::Value &args);

} // namespace stock
