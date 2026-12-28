/**
 * @file
 * What the project says about its plans (R-WOOD-019 C6, C7): the paper, the order of the sheets and which are left out. A sheet has a
 * key: `overall`, `exploded`, `part:<body>`, `joinery`, `cut_list`, `sheet_layout` or `template:<body>`.
 */
#pragma once

#include "core/commands.h"
#include "core/json.h"
#include "core/model.h"

#include <string>
#include <variant>
#include <vector>

namespace plans {

/** A sheet to choose: one drawing, one table or one template, on one page or several. */
struct Sheet {
    std::string kind;                    ///< The key up to its colon.
    std::vector<std::string> bodies = {}; ///< Of a part or a template: all equal parts, the first in the key.
    bool chosen = true;
    std::string key() const { return bodies.empty() ? kind : kind + ":" + bodies.front(); }
};

struct Choice {
    std::string paper = "Letter"; ///< Or `Tabloid`.
    std::vector<std::string> order = {}, left_out = {};
};
Choice choice_of(const core::Model &model);

/** Puts the sheets, given in the order of C1, in the order that the project keeps and marks those left out. A sheet that the order does
 * not name comes after the one that it follows otherwise. */
void arrange(std::vector<Sheet> &sheets, const Choice &choice);

/** set_plan_set. */
std::variant<core::Applied, core::Refusal> set_plan_set(const core::Model &before, const json::Value &args);

} // namespace plans
