/**
 * @file
 * What the views say of a board from KiCad (SCR-ELEC-04): the view `board` of one, and `linked_boards`, where their files lie.
 */
#pragma once

#include "core/electronics/layout.h"
#include "core/json.h"
#include "core/model.h"

namespace core::electronics {

/** The answer of the view `board` for a linked board. */
json::Value linked_board_json(const Model &model, const Layout &layout);

} // namespace core::electronics
