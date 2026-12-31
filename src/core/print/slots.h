/**
 * @file
 * The slot map (R-PRT-004, R-PRT-005, A-PRT-1 P5): which filament slot of the printer each body and face is printed from,
 * what each slot holds, and about how many grams of it the project takes. The document keeps it in `print`; the commands
 * `set_slot`, `set_filament` and `set_quantity` change it and the view `slot_map` reads it.
 */
#pragma once

#include "core/assembly/placings.h"
#include "core/commands.h"
#include "core/json.h"
#include "core/queries.h"
#include "core/session.h"

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace core::print {

/** A material of the filament list (R-PRT-005 C2). */
struct Material {
    const char *name;   ///< Such as `PLA`.
    double density;     ///< In g/cm³.
    const char *source; ///< Where the density comes from.
};

/** PLA, PETG, ABS, ASA and TPU, in that order. */
std::span<const Material> materials();
/** The material with that name; null when there is none. */
const Material *find_material(std::string_view name);

/** The highest slot number a body or a face can have. */
inline constexpr int MOST_SLOTS = 99;

/** What a body of `volume` mm³ and `area` mm² takes printed, in mm³: min(V, A × 1.2) and 15 % of the rest (R-PRT-005 C3). */
double printed_volume(double volume, double area);
/** That in grams of a material of `density` g/cm³. */
double grams(double volume, double area, double density);
/** "about 34 g", rounded to whole grams, or "under 1 g" (R-PRT-005 C5). */
std::string about_grams(double grams);

/**
 * The view `slot_map`: the slots that the list shows, with their material, colour and grams; every body with its slot,
 * quantity and the faces that have a slot of their own, found in the body as it is now; and the bodies that lost such a face.
 */
json::Value read_slot_map(const Session &session, const json::Value &args);
/** That of a model, as the export of 3MF reads it (R-XCH-004 C2, C3). */
json::Value slot_map_of(const Model &model);

/**
 * How many of a body are printed (R-PRT-005 C4): the number a member chose, else as often as its part is placed in the assembly. One that
 * is not placed is printed once, because somebody gave it the process print: a test piece comes before the assembly.
 */
int quantity_of(const assembly::Placings &placings, const std::string &part, const json::Object &entry);
/** The number while nobody chose one. */
int usual_quantity(const assembly::Placings &placings, const std::string &part);

/** The material of the slot that a body is printed from; empty when its slot has none. */
std::string filament_of(const Model &model, const std::string &body);

/** The commands of the module `print`. */
std::vector<Command> commands();

} // namespace core::print
