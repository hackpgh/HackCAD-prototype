/**
 * @file
 * The commands of the table of variants (R-PRM-014, R-PRM-015 C1): ticking a parameter as a column, adding, changing, moving and
 * deleting rows, and setting the varied parameters to the values of a row. Each is one step of undo.
 */
#include "core/params/variants.h"

#include "core/params/edits.h"
#include "core/params/parameters.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::params {
namespace {

/** The place of the row that `args.variant` names, or the refusal. */
std::variant<std::size_t, Refusal> row_place(const VariantTable &table, const json::Value &args) {
    const auto &id = text_of(args, "variant");
    for (std::size_t i = 0; i < table.rows.size(); ++i)
        if (table.rows[i].id == id)
            return i;
    return Refusal{"`args.variant` names no variant in this document: " + id};
}

/** Why a row cannot have a name, besides the row at `self`. */
std::optional<Refusal> refused_name(const VariantTable &table, const std::string &name, std::size_t self) {
    if (name.find_first_not_of(' ') == std::string::npos)
        return Refusal{"A variant needs a name"};
    for (std::size_t i = 0; i < table.rows.size(); ++i)
        if (i != self && lower_name(table.rows[i].name) == lower_name(name))
            return Refusal{"There is a variant called " + table.rows[i].name + " already"};
    return std::nullopt;
}

/** Takes the name, the quantity and the values that the arguments give a row (R-PRM-014 C1, C7). */
std::optional<Refusal> take(const Model &model, const VariantTable &table, Variant &row, const json::Value &args, std::size_t self) {
    if (const auto *name = optional_text(args, "name")) {
        if (auto refused = refused_name(table, *name, self))
            return refused;
        row.name = *name;
    }
    if (const auto *quantity = args.member("quantity")) {
        if (*quantity->as<double>() < 0)
            return Refusal{"A quantity is 0 or more"};
        row.quantity = static_cast<int>(*quantity->as<double>());
    }
    if (const auto *values = args.member("values"))
        for (const auto &[id, formula] : *values->as<json::Object>()) {
            if (std::find(table.columns.begin(), table.columns.end(), id) == table.columns.end())
                return Refusal{"`args.values` names a parameter that does not vary: " + id};
            row.values[id] = *formula.as<std::string>();
        }
    if (auto problem = variant_problem(model, table, row))
        return Refusal{*problem};
    return std::nullopt;
}

/** Ticks or unticks a parameter as a column (R-PRM-014 C3, C6): a new column has the present formula in every row. */
Outcome vary_parameter(const Model &before, const json::Value &args) {
    const auto &id = text_of(args, "parameter");
    const auto i = place(before, id);
    if (i == before.parameters.size())
        return Refusal{"`args.parameter` names no parameter in this document: " + id};
    auto table = table_of(before);
    const auto column = std::find(table.columns.begin(), table.columns.end(), id);
    const bool vary = *args.member("vary")->as<bool>();
    if (vary == (column != table.columns.end()))
        return Refusal{before.parameters[i]->name + (vary ? " varies already" : " does not vary")};
    if (vary) {
        table.columns.push_back(id);
        for (auto &row : table.rows)
            row.values[id] = before.parameters[i]->formula;
    } else {
        table.columns.erase(column);
        for (auto &row : table.rows)
            row.values.erase(id);
    }
    Applied result{before, before.parameters[i]->name};
    store(result.model, table);
    return result;
}

/** Adds a row at the end with the values of the row `copy`, or with the present ones, and then those the arguments give. */
Outcome add_variant(const Model &before, const json::Value &args) {
    auto table = table_of(before);
    Variant row{.id = {}, .name = {}, .quantity = 1, .values = {}};
    if (const auto *copy = optional_text(args, "copy")) {
        const auto found = std::find_if(table.rows.begin(), table.rows.end(), [&](const Variant &one) { return one.id == *copy; });
        if (found == table.rows.end())
            return Refusal{"`args.copy` names no variant in this document: " + *copy};
        row.values = found->values;
        row.quantity = found->quantity;
    } else
        for (const auto &column : table.columns)
            row.values[column] = before.parameters[place(before, column)]->formula;
    if (auto refused = refused_name(table, text_of(args, "name"), table.rows.size()))
        return *refused;
    if (auto refused = take(before, table, row, args, table.rows.size()))
        return *refused;
    Applied result{before, row.name};
    row.id = "variant-" + std::to_string(++result.model.last_numbers["variant"]);
    table.rows.push_back(std::move(row));
    store(result.model, table);
    return result;
}

/** Gives a row another name, quantity or values. */
Outcome change_variant(const Model &before, const json::Value &args) {
    auto table = table_of(before);
    const auto found = row_place(table, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto i = std::get<std::size_t>(found);
    auto row = table.rows[i];
    if (auto refused = take(before, table, row, args, i))
        return *refused;
    table.rows[i] = row;
    Applied result{before, row.name};
    store(result.model, table);
    return result;
}

Outcome delete_variant(const Model &before, const json::Value &args) {
    auto table = table_of(before);
    const auto found = row_place(table, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto i = std::get<std::size_t>(found);
    Applied result{before, table.rows[i].name};
    table.rows.erase(table.rows.begin() + static_cast<std::ptrdiff_t>(i));
    store(result.model, table);
    return result;
}

/** Moves a row to another place; one past the end is the last. */
Outcome move_variant(const Model &before, const json::Value &args) {
    auto table = table_of(before);
    const auto found = row_place(table, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto i = std::get<std::size_t>(found);
    const auto to = std::min(static_cast<std::size_t>(*args.member("to")->as<double>()), table.rows.size() - 1);
    auto row = std::move(table.rows[i]);
    table.rows.erase(table.rows.begin() + static_cast<std::ptrdiff_t>(i));
    table.rows.insert(table.rows.begin() + static_cast<std::ptrdiff_t>(to), std::move(row));
    Applied result{before, table.rows[to].name};
    store(result.model, table);
    return result;
}

/** Sets the varied parameters to the values of a row, as one step (R-PRM-015 C1). */
Outcome use_variant(const Model &before, const json::Value &args) {
    const auto table = table_of(before);
    const auto found = row_place(table, args);
    if (const auto *refused = std::get_if<Refusal>(&found))
        return *refused;
    const auto &row = table.rows[std::get<std::size_t>(found)];
    if (auto problem = variant_problem(before, table, row))
        return Refusal{*problem};
    return Applied{variant_model(before, table, row), row.name};
}

} // namespace

std::vector<Command> variant_commands() {
    return {{"vary_parameter", &vary_parameter}, {"add_variant", &add_variant},   {"change_variant", &change_variant},
            {"delete_variant", &delete_variant}, {"move_variant", &move_variant}, {"use_variant", &use_variant}};
}

} // namespace core::params
