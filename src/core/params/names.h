/**
 * @file
 * What a name in a formula stands for (R-PRM-009 C1 to C4, R-PRM-010): a parameter of the part, one of the project, or a
 * value from outside such as `printer.slip`, `stock.thickness` and `rail.length`.
 */
#pragma once

#include "core/model.h"

#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace core::params {

/** The scope of the parameters that count in the whole project. Any other scope is the ID of a part. */
inline constexpr std::string_view PROJECT = "document";

/** The scope that the names in the formula of a parameter are looked up in: the project for a setting that a part exposes. */
std::string_view formula_scope(const Parameter &parameter);

/** The names that count in a model, quick to look up. The model must live longer and not change. */
class Names {
  public:
    explicit Names(const Model &model);

    /**
     * The ID of what a name stands for in a scope; empty when that is nothing. Of a parameter its own; of a value from
     * outside such as `printer.slip`, `stock.thickness` of the project or `part-1.stock.thickness`, also while no printer or stock is chosen.
     */
    std::string meaning(std::string_view name, std::string_view scope) const;

    /** The same for each name in a formula, in the order of names_in(). */
    std::vector<std::string> meanings(std::string_view formula, std::string_view scope) const;

    /** The parameter with an ID; null when there is none. */
    const Parameter *parameter(std::string_view id) const;

    /** What a name is worth in a scope; a problem when it belongs to another part, or nothing supplies its value. */
    std::optional<Result> value(std::string_view name, std::string_view scope) const;

    /** How a formula in a scope writes a parameter: its name, or `rail.length` for what another part exposes. */
    std::string written(const Parameter &parameter, std::string_view scope) const;

    /** The name of the part with an ID; empty when there is none. */
    std::string part_name(std::string_view id) const;

  private:
    const Parameter *find(std::string_view name, std::string_view scope) const;
    const Parameter *exposed(std::string_view part_name, std::string_view name) const;
    std::optional<Result> elsewhere(std::string_view name, std::string_view scope) const;

    const Model &model_;
    std::map<std::string, std::map<std::string, const Parameter *, std::less<>>, std::less<>> scopes_; ///< By scope and name.
    std::map<std::string, const Parameter *, std::less<>> by_id_;
    std::map<std::string, const Part *, std::less<>> parts_; ///< By ID.
};

/** What names stand for in a scope of a model. The model must live longer. */
Lookup lookup(const Model &model, std::string_view scope = PROJECT);

/** The parameter with a name in a scope, or with that name in other capitals when `any_case`; null when there is none. */
const Parameter *named(const Model &model, std::string_view name, bool any_case = false, std::string_view scope = PROJECT);

/** The part with an ID; null when there is none. */
const Part *part_of(const Model &model, std::string_view id);

/** One value from outside that a project reads and cannot change. */
struct Given {
    std::string id;       ///< Such as `printer.slip`, `stock.thickness` or `part-1.stock.thickness`.
    std::string name;     ///< As formulas write it, such as `stock.thickness`.
    std::string part;     ///< The ID of the part whose stock it is; empty for the printer and the stock of the project.
    const Source *source; ///< Never null.
    double value;         ///< In mm; 0 for `stock.name`.
    bool is_name = false; ///< Whether it is `stock.name`, which is shown and is no size (R-WOOD-002 C2).
};

/** All values of the printer, of the stock of the project and of that of each part, in this order. The model must live longer. */
std::vector<Given> given_values(const Model &model);

/** Why a command cannot change the value with an ID: "printer.slip is set in the printer profile P2"; nothing for other IDs. */
std::optional<std::string> locked(const Model &model, std::string_view id);

} // namespace core::params
