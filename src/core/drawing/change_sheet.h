/**
 * @file
 * What the commands that change a sheet share: reading their arguments, and changing a copy of the sheet.
 */
#pragma once

#include "core/commands.h"
#include "core/drawing/sheet.h"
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

using Outcome = std::variant<Applied, Refusal>;

/** A field of some arguments; nothing when it is missing or of another kind. */
template <typename T> std::optional<T> field_in(const json::Value &args, std::string_view name) {
    const auto *found = args.member(name);
    const auto *value = found ? found->as<T>() : nullptr;
    return value ? std::optional(*value) : std::nullopt;
}

inline std::string text_in(const json::Value &args, std::string_view name) {
    return field_in<std::string>(args, name).value_or(std::string());
}

inline std::optional<double> number_in(const json::Value &args, std::string_view name) { return field_in<double>(args, name); }

inline std::optional<bool> flag_in(const json::Value &args, std::string_view name) { return field_in<bool>(args, name); }

/** A place on paper. */
inline std::optional<kernel::Point2> point_in(const json::Value &args, std::string_view name) {
    const auto *point = args.member(name);
    return point ? std::optional(kernel::Point2{number_in(*point, "x").value_or(0), number_in(*point, "y").value_or(0)}) : std::nullopt;
}

inline Refusal no_view(const std::string &kind) { return Refusal{"`args.view` names no view of this sheet: " + kind}; }

/** Changes the sheet that `args.sheet` names, and sets its date to `args.date` when there is one. */
template <typename Change> Outcome with_sheet(const Model &before, const json::Value &args, Change change) {
    const auto id = text_in(args, "sheet");
    const auto i = project_commands::place(before.sheets, id);
    if (i == before.sheets.size())
        return project_commands::unknown("sheet", id);
    Applied result{before, before.sheets[i]->name};
    Sheet sheet = *before.sheets[i];
    if (auto refused = change(sheet, result))
        return *refused;
    if (const auto date = text_in(args, "date"); !date.empty())
        sheet.changed = date;
    result.model.sheets[i] = std::make_shared<const Sheet>(std::move(sheet));
    return result;
}

/** The commands for the dimensions of sheets, and `remove_view` (dimension_commands.cpp). */
std::vector<Command> dimension_commands();

/** The commands for sections, details and the hint about hidden depths (section_commands.cpp). */
std::vector<Command> section_commands();

/** The commands for hole tables (hole_table_commands.cpp). */
std::vector<Command> hole_table_commands();

/** The commands for geometric tolerances (geometric_tolerance_commands.cpp). */
std::vector<Command> geometric_tolerance_commands();

} // namespace core::drawing
