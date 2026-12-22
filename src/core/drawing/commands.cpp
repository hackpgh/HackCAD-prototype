/**
 * @file
 * The commands of the module `drawing` (A-DOC-1 P4, M-DRW-1): a sheet is added with the views and the scale that the view
 * `sheet_plan` chose, its views are moved in line with their parents (R-DRW-002 C6) and set, and the cells of its title block are
 * typed over (R-DRW-003 C3). Lines are never stored (R-DRW-003 C4).
 */
#include "core/drawing/views.h"

#include "core/drawing/sheet.h"
#include "core/drawing/title_block.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::drawing {
namespace {

using Outcome = std::variant<Applied, Refusal>;

std::string text_in(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    const auto *text = found ? found->as<std::string>() : nullptr;
    return text ? *text : std::string();
}

std::optional<double> number_in(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    const auto *number = found ? found->as<double>() : nullptr;
    return number ? std::optional(*number) : std::nullopt;
}

std::optional<bool> flag_in(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    const auto *flag = found ? found->as<bool>() : nullptr;
    return flag ? std::optional(*flag) : std::nullopt;
}

/** Changes the sheet that `args.sheet` names, and sets its date to `args.date` when there is one. */
template <typename Change> Outcome with_sheet(const Model &before, const json::Value &args, Change change) {
    const auto id = text_in(args, "sheet");
    const auto found = std::find_if(before.sheets.begin(), before.sheets.end(), [&](const auto &one) { return one->id == id; });
    if (found == before.sheets.end())
        return project_commands::unknown("sheet", id);
    Applied result{before, (*found)->name};
    Sheet sheet = **found;
    if (auto refused = change(sheet))
        return *refused;
    if (const auto date = text_in(args, "date"); !date.empty())
        sheet.changed = date;
    result.model.sheets[static_cast<std::size_t>(found - before.sheets.begin())] = std::make_shared<const Sheet>(std::move(sheet));
    return result;
}

SheetView *view_in(Sheet &sheet, std::string_view kind) {
    const auto found = std::find_if(sheet.views.begin(), sheet.views.end(), [&](const auto &view) { return view.kind == kind; });
    return found == sheet.views.end() ? nullptr : &*found;
}


/** Adds a sheet with its views where `sheet_plan` placed them (R-DRW-001, M-DRW-1). */
Outcome add_sheet(const Model &before, const json::Value &args) {
    Sheet sheet;
    for (const auto &one : *args.member("parts")->as<json::Array>()) {
        const auto &id = *one.as<std::string>();
        if (std::none_of(before.parts.begin(), before.parts.end(), [&](const auto &part) { return part->id == id; }))
            return project_commands::unknown("part", id);
        sheet.parts.push_back(id);
    }
    if (sheet.parts.empty() || args.member("views")->as<json::Array>()->empty())
        return Refusal{"A sheet needs a part and a view"};
    sheet.size = text_in(args, "size");
    sheet.portrait = flag_in(args, "portrait").value_or(false);
    sheet.projection = text_in(args, "projection");
    sheet.layout = text_in(args, "layout");
    sheet.scale = *number_in(args, "scale");
    sheet.drawn_by = text_in(args, "drawnBy");
    sheet.changed = text_in(args, "date");
    for (const auto &one : *args.member("views")->as<json::Array>()) {
        SheetView view{.kind = text_in(one, "kind"),
                       .x = *number_in(one, "x"),
                       .y = *number_in(one, "y"),
                       .scale = 0,
                       .hidden = text_in(one, "kind") != "iso", // R-DRW-002 C3
                       .smooth = false,
                       .refs = false,
                       .free = false,
                       .unknown = {}};
        if (view_of(sheet, view.kind))
            return Refusal{"`args.views` has the view " + view.kind + " twice"};
        sheet.views.push_back(std::move(view));
    }
    Applied result{before, {}};
    const auto number = project_commands::next_number(result.model, "sheet");
    sheet.id = "sheet-" + number;
    sheet.name = "Sheet " + number;
    result.name = sheet.name;
    result.model.sheets.push_back(std::make_shared<const Sheet>(std::move(sheet)));
    return result;
}

/**
 * Moves a view of a sheet (R-DRW-002 C6). A projected view stays in line with its parent unless it is moved freely; the views in
 * line with one that moves go with it.
 */
Outcome move_view(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet) -> std::optional<Refusal> {
        const auto kind = text_in(args, "view");
        auto *view = view_in(sheet, kind);
        if (!view)
            return Refusal{"`args.view` names no view of this sheet: " + kind};
        const double dx = *number_in(args, "x") - view->x, dy = *number_in(args, "y") - view->y;
        if (const auto free = flag_in(args, "free"))
            view->free = *free;
        const auto parent = parent_of(sheet, kind);
        const auto *in_line_with = parent && !view->free ? view_of(sheet, parent->kind) : nullptr;
        view->x = in_line_with && parent->shares_x ? in_line_with->x : *number_in(args, "x");
        view->y = in_line_with && !parent->shares_x ? in_line_with->y : *number_in(args, "y");
        for (auto &other : sheet.views) {
            const auto other_parent = parent_of(sheet, other.kind);
            if (other.free || !other_parent || other_parent->kind != kind)
                continue;
            if (other_parent->shares_x)
                other.x += dx;
            else
                other.y += dy;
        }
        return std::nullopt;
    });
}

/** Sets the scale of a view, and whether it shows hidden lines, tangent edges and references (R-DRW-002 C3, C5). */
Outcome set_view(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet) -> std::optional<Refusal> {
        const auto kind = text_in(args, "view");
        auto *view = view_in(sheet, kind);
        if (!view)
            return Refusal{"`args.view` names no view of this sheet: " + kind};
        view->hidden = flag_in(args, "hidden").value_or(view->hidden);
        view->smooth = flag_in(args, "smooth").value_or(view->smooth);
        view->refs = flag_in(args, "refs").value_or(view->refs);
        view->scale = number_in(args, "scale").value_or(view->scale);
        return std::nullopt;
    });
}

/** Types over a cell of the title block, or gives it back its own value when the text is empty (R-DRW-003 C3). */
Outcome set_title_cell(const Model &before, const json::Value &args) {
    return with_sheet(before, args, [&](Sheet &sheet) -> std::optional<Refusal> {
        const auto cell = text_in(args, "cell");
        const auto &names = title_cell_names();
        if (std::find(names.begin(), names.end(), cell) == names.end())
            return Refusal{"`args.cell` names no cell of a title block: " + cell};
        if (const auto typed = text_in(args, "text"); typed.empty())
            sheet.cells.erase(cell);
        else
            sheet.cells.insert_or_assign(cell, typed);
        return std::nullopt;
    });
}

Outcome delete_sheet(const Model &before, const json::Value &args) {
    const auto id = text_in(args, "sheet");
    const auto found = std::find_if(before.sheets.begin(), before.sheets.end(), [&](const auto &one) { return one->id == id; });
    if (found == before.sheets.end())
        return project_commands::unknown("sheet", id);
    Applied result{before, (*found)->name};
    result.model.sheets.erase(result.model.sheets.begin() + (found - before.sheets.begin()));
    return result;
}

} // namespace

std::vector<Command> commands() {
    return {{"add_sheet", &add_sheet},
            {"move_view", &move_view},
            {"set_view", &set_view},
            {"set_title_cell", &set_title_cell},
            {"delete_sheet", &delete_sheet}};
}

} // namespace core::drawing
