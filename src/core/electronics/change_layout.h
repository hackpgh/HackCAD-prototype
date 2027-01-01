/**
 * @file
 * How a command changes one layout of the project: it finds the layout that `args.layout` names, changes a copy and keeps that.
 */
#pragma once

#include "core/commands.h"
#include "core/electronics/jumper.h"
#include "core/electronics/layout.h"
#include "core/json_fields.h"
#include "core/model.h"
#include "core/project_commands.h"
#include "core/refusal.h"

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>

namespace core::electronics {

/** Which boards a command is for. */
enum class Boards { any, milled, proto };

/** Why nothing on a board from KiCad can be changed here (R-ELEC-020 C7). */
inline Refusal linked_read_only() { return {"linked_read_only: This board comes from KiCad. Change it there, or click Make a copy."}; }

/** Changes the layout that `args.layout` names, unless it is linked; `change(result, layout)` returns why not. */
template <typename Change> std::variant<Applied, Refusal> change_layout(const Model &before, const json::Value &args, Boards boards, std::string_view name, Change change) {
    const auto id = json_fields::text_of(args, "layout");
    const auto place = project_commands::place(before.layouts, id);
    if (place == before.layouts.size())
        return project_commands::unknown("layout", id);
    const auto &type = before.layouts[place]->type;
    if (boards != Boards::any && is_proto_board(type) != (boards == Boards::proto))
        return Refusal{"The " + type_name(type) + (boards == Boards::proto ? " has no holes for parts." : " is not a milled board.")};
    if (before.layouts[place]->board.link)
        return linked_read_only();
    Applied result{before, std::string(name)};
    Layout layout = *before.layouts[place];
    if (std::optional<Refusal> refused = change(result, layout))
        return *refused;
    follow_jumpers(result.model, *before.layouts[place], layout);
    result.model.layouts[place] = std::make_shared<const Layout>(std::move(layout));
    return result;
}

} // namespace core::electronics
