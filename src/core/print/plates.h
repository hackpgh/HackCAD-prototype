/**
 * @file
 * The plates of a print (R-PRT-008): the view `print_pack`, read apart, packs the printed bodies; the command `set_plates`
 * keeps what it gave in the document as one step (C10), `move_on_plate` moves one body on its plate, and the view
 * `print_plates` reads them back and says whether a packed body changed since.
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"
#include "core/queries.h"

#include <functional>
#include <vector>

namespace core::print {

/** Packs the printed bodies on plates of the chosen printer: `packing` as `set_plates` takes it, or a message. */
json::Value read_pack(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/** The view `print_plates` of a model: the packing stored, with the names of the bodies and whether it is out of date (R-XCH-005 C1). */
json::Value plates_of(const Model &model);

/** `print_pack` and `print_plates`, read on the thread of the document. */
std::vector<NamedView> plate_views();
/** `print_pack`, read apart. */
std::vector<ApartView> plate_apart_views();

/** `set_plates` and `move_on_plate`. */
std::vector<Command> plate_commands();

} // namespace core::print
