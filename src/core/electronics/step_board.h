/**
 * @file
 * Reads a board from a STEP file, for boards of other programs and of versions of KiCad that are not read (R-ELEC-020 C5): the largest
 * flat body is the board, its holes are holes, and every other body is a part. Such a file has no pads, nets or traces.
 */
#pragma once

#include "core/electronics/kicad_read.h"
#include "core/kernel/step.h"
#include "core/refusal.h"

#include <string>
#include <variant>

namespace core::electronics {

/** Reads the bytes of a file. The reason of a refusal is empty when `watch` stopped it. */
std::variant<BoardRead, Refusal> read_step_board(const std::string &name, const std::string &bytes, const kernel::Watch &watch = {});

} // namespace core::electronics
