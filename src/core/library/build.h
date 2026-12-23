/**
 * @file
 * The shapes of library parts (R-LIB-001 C1, C7, R-LIB-003 C4) and the copies that a project keeps of them (C6, A-LIB-1 K2).
 */
#pragma once

#include "core/kernel/kernel.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/refusal.h"

#include <map>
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
std::variant<std::map<std::string, double, std::less<>>, core::Refusal> values_of(const Part &part, std::string_view size);

/** The solid of a size: all its bodies joined. Refused with the step that failed, or when it makes nothing. */
std::variant<kernel::Shape, core::Refusal> build(const Part &part, std::string_view size, const Settings &settings = {});

/** What a size cuts into its host (R-LIB-003 C4), in the part's frame; refused when it cuts nothing. */
std::variant<kernel::Shape, core::Refusal> footprint(const Part &part, std::string_view size);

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

/** How a part is inserted unless people choose (R-LIB-004 C4): as it names, else `footprint` when it has one, else `part`. */
std::string preset_mode(const Part &part);

/** Whether a setting is locked: the part names the settings that are open, and not this one (R-LIB-004 C5). */
bool is_locked(const Part &part, std::string_view setting);

/** Keeps a copy of a part in a project, as its file was; a copy of an older version is replaced (R-LIB-001 C6). */
void keep(core::Model &model, const Part &part);

/** The copies that a project keeps, read again; one that cannot be read is among `faulty` with its reason. */
Library kept(const core::Model &model);

} // namespace library
