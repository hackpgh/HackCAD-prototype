/**
 * @file
 * How the slot map lies in the document (`print_setup` in the schema), for the commands and the view of slots.h. Fields that
 * this HackCAD does not know are kept.
 */
#pragma once

#include "core/json.h"
#include "core/model.h"

#include <string>
#include <string_view>

namespace core::print {

/** What a slot holds when nobody chose: white PLA (R-PRT-005 C1). */
inline constexpr std::string_view DEFAULT_MATERIAL = "PLA", DEFAULT_COLOUR = "#FFFFFF";

/** The list `filaments` or `bodies` of the slot map; empty when there is none. */
json::Array list_of(const Model &model, std::string_view name);

/** The entry of a body in `bodies`, or of a slot in `filaments`; an empty object when it has none. */
json::Object entry_of(const json::Array &list, std::string_view key, const json::Value &value);

/** A member of an entry that is a whole number, or `otherwise`. */
int number_in(const json::Object &entry, std::string_view name, int otherwise);
/** A member of an entry that is text, or `otherwise`. */
std::string text_in(const json::Object &entry, std::string_view name, std::string_view otherwise);

/**
 * Puts an entry in place of the one with the same `key`, at the end when there was none, and gives the model the changed
 * list; an entry with nothing but its key is left out, as are an empty list and an empty map.
 */
void store_entry(Model &model, std::string_view name, std::string_view key, json::Object entry);

/** Puts a member of `print` other than the lists, such as `packing`, or takes it out when `value` is null. */
void store_member(Model &model, std::string_view name, const json::Value *value);

/** A member of `print` other than the lists; null when there is none. */
const json::Value *member_of(const Model &model, std::string_view name);

/** How many filament slots the chosen printer has; 1 without one. */
int printer_slots(const Model &model);

} // namespace core::print
