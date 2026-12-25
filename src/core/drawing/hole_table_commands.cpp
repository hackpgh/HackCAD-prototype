/**
 * @file
 * The commands for the hole tables of a sheet (R-DRW-008): `add_hole_table` for a view, `move_hole_table`, `set_hole_origin` for the
 * point its positions are measured from, and `remove_hole_table`.
 */
#include "core/drawing/change_sheet.h"
#include "core/drawing/hole_tables.h"
#include "core/drawing/sections.h"

#include <algorithm>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace core::drawing {
namespace {

/** Changes the table that `args.table` names. */
template <typename Change> Outcome with_table(const Model &before, const json::Value &args, Change change) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &) -> std::optional<Refusal> {
        const auto id = text_in(args, "table");
        const auto table = std::find_if(sheet.hole_tables.begin(), sheet.hole_tables.end(), [&](const auto &one) { return one.id == id; });
        if (table == sheet.hole_tables.end())
            return project_commands::unknown("table", id);
        return change(sheet, table);
    });
}

Outcome add_hole_table(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet, Applied &result) -> std::optional<Refusal> {
        HoleTable table;
        table.view = text_in(args, "view");
        const auto *view = view_of(sheet, table.view);
        if (!view)
            return no_view(table.view);
        if (view->taken || table.view == "iso")
            return Refusal{"Take the hole table from a flat view that is no section or detail"};
        if (std::any_of(sheet.hole_tables.begin(), sheet.hole_tables.end(), [&](const auto &one) { return one.view == table.view; }))
            return Refusal{"This view has a hole table already"};
        const auto bodies = Evaluated::of(before, {});
        note(table, *bodies, sheet);
        if (table.tags.empty())
            return Refusal{NO_HOLES};
        if (auto page = page_of(*bodies, sheet, {})) {
            lay_out(*bodies, sheet, *page);
            find_place(table, *bodies, sheet, *page);
        }
        table.id = "hole-table-" + project_commands::next_number(result.model, "hole-table");
        sheet.hole_tables.push_back(std::move(table));
        return std::nullopt;
    });
}

Outcome move_hole_table(const Model &before, const json::Value &args) {
    return with_table(before, args, [&](Sheet &, auto table) -> std::optional<Refusal> {
        const auto at = *point_in(args, "at");
        table->x = at.x;
        table->y = at.y;
        return std::nullopt;
    });
}

Outcome set_hole_origin(const Model &before, const json::Value &args) {
    return with_table(before, args, [&](Sheet &sheet, auto table) -> std::optional<Refusal> {
        const auto *of = args.member("of");
        if (!of) {
            table->origin.reset();
            table->origin_at = {};
            return std::nullopt;
        }
        const auto bodies = Evaluated::of(before, {});
        const auto place = place_in(*bodies, sheet, table->view);
        auto found = place ? held(*bodies, sheet, place->outlook.look, anchor_of(*of)) : std::nullopt;
        if (!found || found->guessed)
            return Refusal{"Pick a corner or a round edge of this view"};
        table->origin = std::move(found->anchor);
        table->origin_at = found->at;
        return std::nullopt;
    });
}

Outcome remove_hole_table(const Model &before, const json::Value &args) {
    return with_table(before, args, [](Sheet &sheet, auto table) -> std::optional<Refusal> {
        sheet.hole_tables.erase(table);
        return std::nullopt;
    });
}

} // namespace

std::vector<Command> hole_table_commands() {
    return {{"add_hole_table", &add_hole_table, &always_needs_bodies},
            {"move_hole_table", &move_hole_table},
            {"set_hole_origin", &set_hole_origin, &always_needs_bodies},
            {"remove_hole_table", &remove_hole_table}};
}

} // namespace core::drawing
