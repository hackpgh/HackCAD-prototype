/**
 * @file
 * The shapes of library parts (R-LIB-001 C1, C7, R-LIB-003 C4) and the copies that a project keeps of them (C6, A-LIB-1 K2).
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/params/expression.h"
#include "core/refusal.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace library {

/** Formulas for some settings of a part, by name, which come after those of its size (R-LIB-004 C1, C5). */
using Settings = std::map<std::string, std::string, std::less<>>;

/**
 * The part alone as a project, its settings as a size has them and then as `settings` give them, worked out. Refused when a
 * setting of it has no value, or `settings` names one that it does not have.
 */
std::variant<core::Model, core::Refusal> model_of(const Part &part, std::string_view size, const Settings &settings = {});

/** What the settings of a size are worth, in mm, degrees or as numbers, by name. */
std::variant<std::map<std::string, double, std::less<>>, core::Refusal> values_of(const Part &part, std::string_view size,
                                                                                  const Settings &settings = {});

/**
 * The same for those settings alone that change the shape of the part itself (R-LIB-015 C6): one of its steps uses them, directly or
 * through another setting. A setting that only its footprint uses, such as how deep its screws go, is not among them.
 */
std::variant<std::map<std::string, double, std::less<>>, core::Refusal> shape_values_of(const Part &part, std::string_view size,
                                                                                        const Settings &settings = {});

/** Where a connector of a size is, in the part's frame and in mm; refused when a formula of it has no value. */
std::variant<kernel::Vec3, core::Refusal> place_of(const Connector &connector, const Part &part, std::string_view size, const Settings &settings = {});

/** The solid of a size: all its bodies joined. Refused with the step that failed, or when it makes nothing. */
std::variant<kernel::Shape, core::Refusal> build(const Part &part, std::string_view size, const Settings &settings = {});

/** What a size cuts into its host (R-LIB-003 C4), in the part's frame; refused when it cuts nothing. */
std::variant<kernel::Shape, core::Refusal> footprint(const Part &part, std::string_view size, const Settings &settings = {});

/** One piece of a footprint as it is cut (R-LIB-006): in the part's frame, its fit's gap applied. */
struct PlacedCut {
    kernel::Shape shape;
    kernel::Vec3 at;        ///< Where its axis meets z = `top`.
    double diameter = 0;    ///< Of a cylinder or the top of a cone; the width of a slot. With the gap.
    std::string fit;        ///< Empty: as drawn.
};

/** The gaps of a host's printer or machine by fit (`clearance`, `running`, `slip`, `press`), in mm; a fit not named has none. */
using Gaps = std::map<std::string, double, std::less<>>;

/** The pieces of a size's footprint, each widened or narrowed by the gap of its fit (R-LIB-006 C4); refused when one cannot be made. */
std::variant<std::vector<PlacedCut>, core::Refusal> cuts_of(const Part &part, std::string_view size, const Settings &settings,
                                                            const Gaps &gaps);

/** The pieces of a size's mount, in the part's frame (R-ASM-007). */
struct MountPieces {
    std::vector<PlacedCut> add, cut;
};

/** What a size adds to its host to be held there; refused when the part has no mount, or a piece cannot be made. */
std::variant<MountPieces, core::Refusal> mount_of(const Part &part, std::string_view size, const Settings &settings);

/** The height in the part's frame that stands on the face when it is held by its mount; nothing when its seat stands there. */
std::variant<std::optional<double>, core::Refusal> foot_of(const Part &part, std::string_view size, const Settings &settings = {});

/** A round hole that a part drills, in its frame and in mm. */
struct RoundHole {
    double x = 0, y = 0, diameter = 0;
};

/** The round holes in the footprint of a size, as drawn, in the order of the file; those that repeat are not among them. */
std::vector<RoundHole> round_holes_of(const Part &part, std::string_view size);

/** How a part is inserted unless people choose (R-LIB-004 C4): as it names, else `footprint` when it has one, else `part`. */
std::string preset_mode(const Part &part);

/**
 * Whether a setting is locked: the part names the settings that are open, and not this one (R-LIB-004 C5); a template names them
 * exactly, so that all of its settings may be locked (R-LIB-009 C1).
 */
bool is_locked(const Part &part, std::string_view setting);

/**
 * Why a value of a setting is outside the limits that its template gives it (R-LIB-009 C3), naming them; nothing when it is
 * within them, or the part gives none. `value` in mm, degrees or as a number, as `kind` has it.
 */
std::optional<core::Refusal> outside_limits(const Part &part, std::string_view setting, core::params::Kind kind, double value);

/** Keeps a copy of a part in a project, as its file was; a copy of an older version is replaced (R-LIB-001 C6). */
void keep(core::Model &model, const Part &part);

/** The copies that a project keeps, read again; one that cannot be read is among `faulty` with its reason. */
Library kept(const core::Model &model);

} // namespace library
