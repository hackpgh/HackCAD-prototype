/**
 * @file
 * The schematic of a project: its circuit, drawn with what the library knows of the parts and with the style and the places it keeps.
 */
#pragma once

#include "core/electronics/schematic.h"
#include "core/model.h"

#include <functional>
#include <memory>

namespace core::electronics {

/** How a project wants its schematic. */
schematic::Wish wish_of(const Model &model);

/**
 * Draws it, afresh with `tidy` whatever places are kept. The last drawings are remembered, so that a command which begins with what the
 * window shows takes no time. Empty for a project without a circuit, and when `stop` ended it.
 */
std::shared_ptr<const schematic::Drawing> schematic_of(const Model &model, bool tidy, const std::function<bool()> &stop);

/** Only the symbols in their places, without lines, for a wish of one's own. */
schematic::Drawing symbols_of(const Model &model, schematic::Wish wish);

} // namespace core::electronics
