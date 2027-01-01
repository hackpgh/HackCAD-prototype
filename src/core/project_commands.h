/**
 * @file
 * The commands for the parts, features and settings of a project (A-DOC-1 P4): `create_part`, `rename_part`, `delete_part`,
 * `add_plane`, `rename_feature`, `delete_feature`, `set_units` and `set_type`, and what commands that add or change a
 * feature of a part have in common.
 */
#pragma once

#include "core/commands.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::project_commands {

/** The table of the module `project`. */
std::vector<Command> commands();

/** The refusal of an ID that is not in the document, such as `args.part` naming no part. */
Refusal unknown(const std::string &field, const std::string &id);

/** Gives out the next number for a sort of ID, such as `extrude` for `extrude-3`. */
std::string next_number(Model &model, const std::string &sort);

/** Gives out names for new parts, which no other part has (R-APP-028 C5): one that is taken gets a number. */
class PartNames {
  public:
    explicit PartNames(const Model &model);
    /** The name without spaces at its ends and on one line, or `Part` for an empty one; with ` 2`, ` 3` and so on when it is taken. */
    std::string take(const std::string &wanted);

  private:
    std::set<std::string> taken_;
    std::map<std::string, std::size_t> last_; ///< The last number that was tried for a name.
};

/** The model without one feature, whatever refers to it; refused when there is none with this ID. */
std::variant<Applied, Refusal> erase_feature(const Model &before, const std::string &id);
/** A name for a new feature that no other has: with ` 2`, ` 3` and so on when it is taken (R-APP-028 C5). */
std::string free_name(const Model &model, const std::string &wanted);

/** Puts every argument but `target`, the one that names a part or feature, into the settings. */
void take_params(json::Object &params, const json::Value &args, std::string_view target);

/** The place of the part or feature with an ID in a list; the length of the list when there is none. */
template <typename T> std::size_t place(const std::vector<std::shared_ptr<const T>> &list, const std::string &id) {
    const auto found = std::find_if(list.begin(), list.end(), [&](const auto &item) { return item->id == id; });
    return static_cast<std::size_t>(found - list.begin());
}

/** Changes a copy of a part or feature and puts it in the place of the original. */
template <typename T, typename Change> void replace(std::shared_ptr<const T> &original, Change change) {
    T copy = *original;
    change(copy);
    original = std::make_shared<const T>(std::move(copy));
}

/** Runs `change(result, i)` for the part with the ID `id` that `args.part` gives, `i` being its place. */
template <typename Change>
std::variant<Applied, Refusal> with_part(const Model &before, const std::string &id, Change change) {
    const auto i = place(before.parts, id);
    if (i == before.parts.size())
        return unknown("part", id);
    Applied result{before, before.parts[i]->name};
    change(result, i);
    return result;
}

/** Runs `change(result, features, i)` for the feature with the ID `id` that `args.feature` gives, `i` being its place in its part. */
template <typename Change>
std::variant<Applied, Refusal> with_feature(const Model &before, const std::string &id, Change change) {
    for (std::size_t p = 0; p < before.parts.size(); ++p) {
        const auto i = place(before.parts[p]->features, id);
        if (i == before.parts[p]->features.size())
            continue;
        Applied result{before, before.parts[p]->features[i]->name};
        replace(result.model.parts[p], [&](Part &part) { change(result, part.features, i); });
        return result;
    }
    return unknown("feature", id);
}

/**
 * Adds a feature to the part with the place `i` in a project: at the rollback bar, which then stands after it (R-HIST-008 C3), or at
 * the end when the bar is there.
 */
inline void append(Model &model, std::size_t i, Feature feature) {
    replace(model.parts[i], [&](Part &part) {
        auto added = std::make_shared<const Feature>(std::move(feature));
        if (!part.marker) {
            part.features.push_back(std::move(added));
            return;
        }
        part.features.insert(part.features.begin() + static_cast<std::ptrdiff_t>(*part.marker), std::move(added));
        ++*part.marker;
    });
}
inline void append(Applied &result, std::size_t i, Feature feature) { append(result.model, i, std::move(feature)); }

} // namespace core::project_commands
