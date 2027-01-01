// What route assist and the jumpers suggest, as JSON: a view gives it, and a command puts it on the board.
#pragma once

#include "core/electronics/board.h"
#include "core/electronics/route_assist.h"
#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>

namespace core::electronics {

json::Value change_json(const RouteChange &change);

/** Puts a change on a board; refused when it does not fit the board any longer. The caller checks what it makes of the board. */
std::optional<Refusal> apply_change(Model &model, Board &board, const json::Value &change);

} // namespace core::electronics
