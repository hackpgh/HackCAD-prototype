/**
 * @file
 * Variants (R-PRM-014 to R-PRM-016): rows of values for some parameters, each a size of the same model. The table is kept in
 * Model::variants as `variant_table` in hc_schema.json; a variant is evaluated on a copy of the model with its values in place
 * of the varied parameters, and the project's own values stay as they are.
 */
#pragma once

#include "core/commands.h"
#include "core/model.h"
#include "core/queries.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::params {

/** One row of the table. */
struct Variant {
    std::string id;   ///< Such as `variant-1`.
    std::string name; ///< Unique in the project, in any capitals (R-PRM-014 C1).
    int quantity = 1; ///< How many are made: 0 or more.
    std::map<std::string, std::string> values = {}; ///< The formula of each varied parameter, by its ID.
};

/** The table: the varied parameters, by ID, in the order of their columns, and the rows. */
struct VariantTable {
    std::vector<std::string> columns;
    std::vector<Variant> rows;
};

/** The table of a model; a column whose parameter was deleted is left out, and so are its values. */
VariantTable table_of(const Model &model);

/** Puts a table into a model; an empty one is not kept. */
void store(Model &model, const VariantTable &table);

/** The parameters that can be columns (R-PRM-014 C2): those of the project and of its parts; values of a printer or a stock are not parameters. */
std::vector<const Parameter *> candidates(const Model &model);

/** The model with the values of a variant in place of the varied parameters, all worked out again (R-PRM-014 C5). */
Model variant_model(const Model &model, const VariantTable &table, const Variant &row);

/** Why a value of a row cannot be used, the first such; nothing when all can (R-PRM-014 C7). */
std::optional<std::string> variant_problem(const Model &model, const VariantTable &table, const Variant &row);

/** The row whose values the model has at present (R-PRM-015 C3); null when none has. */
const Variant *current_row(const Model &model, const VariantTable &table);

/** The parts whose shape the varied parameters reach, by ID, in the order of the project. */
std::vector<std::string> varied_parts(const Model &model, const VariantTable &table);

/** A file name from a pattern, or why there is none. */
struct ResolvedName {
    std::string name;    ///< Without the ending; characters a file name cannot have are `-` (R-PRM-016 C4).
    std::string problem; ///< Such as "There is no parameter called units_w".
};

/**
 * Replaces `{variant}` by the name of the variant and `{name}` by the value of that parameter in `model`, without its unit, in
 * project units and rounded to two decimals, yes or no for a yes/no value (R-PRM-016 C2 to C4). `variant` is empty for a part
 * that is not varied.
 */
ResolvedName resolve_name(const Model &model, const std::string &pattern, const std::string &variant);

/** A name in small letters, for names that must differ in more than capitals. */
std::string lower_name(std::string_view name);

/** The commands of the table: `vary_parameter`, `add_variant`, `change_variant`, `delete_variant`, `move_variant`, `use_variant`. */
std::vector<Command> variant_commands();

/** The views `variants` and `batch_files`. */
std::vector<NamedView> variant_views();

/** The view `variant_shapes` read apart: each variant built in the background (R-PRM-015 C5). */
std::vector<ApartView> variant_apart_views();

} // namespace core::params
