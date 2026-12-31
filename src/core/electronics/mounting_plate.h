/**
 * @file
 * A plate that carries several finished boards (R-ELEC-024). It is the feature `mounting_plate` in a part of its own; its settings
 * name the `modules` by their steps and give the `thickness`, the height of the standoffs (`standoff`), the `spacing` between boards,
 * how they are held (`fixing`: `insert` or `screw`), the height `z` of its lower face and, for a plate that is not fitted, its `length`
 * and `width`. Where its standoffs stand follows from where the modules are each time it is built.
 */
#pragma once

#include "core/electronics/modules.h"
#include "core/features/joint.h"
#include "core/json.h"
#include "core/model.h"
#include "core/refusal.h"

#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace core::electronics {

/** The type of its step. */
inline constexpr const char *MOUNTING_PLATE = "mounting_plate";

/** What a plate is unless people choose, in mm (C2, C3). */
inline constexpr double PLATE_THICKNESS = 3, PLATE_SPACING = 2, PLATE_MARGIN = 3;
/** Why there is no plate without modules (DLG-ELEC-06 S1). */
inline constexpr const char *NO_MODULES = "Drag modules from the Electronics shelf first.";

/** A plate with the modules on it. */
struct MountingPlate {
    std::string feature, name;
    std::vector<Module> modules;
    double thickness = PLATE_THICKNESS, standoff = 0, spacing = PLATE_SPACING, z = 0;
    bool inserts = true;            ///< Holes for heat-set inserts; otherwise for screws that cut their own thread.
    std::optional<double> length, width; ///< Typed; nothing when it is fitted to the modules.

    double top() const { return z + thickness; }
    /** The smallest rectangle that carries all modules with room around them (C3). */
    Box smallest() const;
    /** The rectangle that it has: the smallest, or the typed size around the same middle. */
    Box box() const;
    /** How far a module has to rise, or go down, to stand on its standoffs. */
    double rise(const Module &module) const;
};

/** The plate as its settings say, wherever its modules are; refused when one is missing or cannot be carried. */
std::variant<MountingPlate, Refusal> read_plate(const Model &model, const Feature &feature);

/** Why a plate cannot be built as its modules stand now; nothing when it can. */
std::optional<Refusal> refused(const MountingPlate &plate, Units units);

/** The plate that a step is; nothing for any other step and for one that cannot be built. */
std::optional<MountingPlate> plate_of(const Model &model, const Feature &feature);

/** What stands on the plate, as the pieces that are added to it and, after all of these, cut from it. */
struct PlatePieces {
    std::vector<features::joint::Piece> add, cut;
};
PlatePieces pieces_of(const MountingPlate &plate);

/** The pieces as text, for the step that makes the solid; and back. */
std::string pieces_text(const std::vector<features::joint::Piece> &pieces);
std::vector<features::joint::Piece> pieces_from(const std::string &text);

/** The plate in the common form of any board: its outline, and its modules as bodies with their ports (C6). */
std::variant<BoardForm, Refusal> form_of(const MountingPlate &plate);

/** How many standoffs and corner supports a module gets. */
std::size_t stands_of(const Module &module);

/** Its row in `view:modules`. */
json::Object plate_row(const MountingPlate &plate);

} // namespace core::electronics
