/**
 * @file
 * The module `cabinets` (R-WOOD-008, R-WOOD-009): the commands `add_cabinet`, `edit_cabinet`, `add_drawers`, `edit_drawers` and
 * `edit_panel`, the view `cabinets` with the panels and drawers of each cabinet, and `cabinet_preview`, which works one of the
 * commands out before it is done. Every panel is a part of its own with its stock, and every joint one of the module joints, so
 * both can be changed on their own. Where the parts lie is in core/features/cabinet.h; the steps in core/eval/model_cabinets.h.
 */
#pragma once

#include "core/commands.h"
#include "core/eval/plan.h"
#include "core/features/cabinet.h"
#include "core/library/part.h"
#include "core/model.h"
#include "core/queries.h"

#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

namespace cabinets {

inline constexpr const char *CABINET = "cabinet", *DRAWERS = "drawers", *PANEL = "panel", *SLIDES = "slides";

/** The stocks that a cabinet starts with beside that of the project (R-WOOD-008 C3, R-WOOD-009 C5). */
inline constexpr const char *THIN_SHEET = "plywood-1-4", *BOX_SHEET = "plywood-1-2";

/** The table of the module. */
std::vector<core::Command> commands();
std::vector<core::NamedView> views();
std::vector<core::ApartView> apart_views();

/** The tag of the library parts that are drawer slides (R-WOOD-009 C2). */
inline constexpr std::string_view SLIDE_TAG = "drawer slide";

/** The slides of a library, each size as `slides` of add_drawers takes it: `id`, `size`, `name` and sizes in mm; shortest first. */
std::vector<json::Object> slides_in(const library::Library &library);

/** The model with the parts of a cabinet or of drawers in place, before their joints, and the feature that has the settings. */
struct Draft {
    core::Applied applied;
    std::string id;
    std::vector<int> added = {};    ///< The drawers that are new.
    json::Object shorter = {};      ///< The longest slide that fits, when the chosen one is too long; else empty.
};
/** Works out one of the commands of the module by its type; it can be a draft with parts that cannot be made (see trouble()). */
std::variant<Draft, core::Refusal> drafted(const core::Model &before, const std::string &type, const json::Value &args);

/** The first step with a problem of a cabinet, or of drawers, and of the parts that belong to it; null when there is none. */
const eval::Step *trouble(const eval::Plan &plan, std::string_view id);

/** The feature of a part by its role in a cabinet or in drawers; empty when it was deleted. */
std::string member(const core::Model &model, std::string_view id, std::string_view role);

} // namespace cabinets
