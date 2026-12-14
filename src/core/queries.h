/**
 * @file
 * What can be read of an open project without changing it: the views of hc_query() (A-API-1 P5).
 */
#pragma once

#include "core/profiles.h"
#include "core/session.h"

#include <map>
#include <string>

namespace core {

/** The type of a project and how it shows lengths, as texts. */
struct ProjectFacts {
    std::string type;      ///< The ID of its type, also when the profiles do not have it.
    std::string used_type; ///< That of the type to use: the same, or the built-in one it was made from.
    std::string units;     ///< As in files.
    std::string precision; ///< The smallest step that is shown.
};

/** Reads them of a model; the type is looked for in the profiles. */
ProjectFacts facts_of(const Model &model, const Profiles &profiles);

/** The project as trees and the history show it: `outline` in the schema. */
json::Value outline_view(const Session &session);

/** One view. */
struct View {
    /** What its arguments must look like, as JSON Schema; `hc_schema.json` has it as `query:<view>`. */
    const json::Value *arguments;
    /** Gives what `hc_schema.json` describes as `view:<view>`. It gets arguments that fit the rule. */
    json::Value (*read)(const Session &session, const json::Value &args);
};

/** All views by name. */
const std::map<std::string, View, std::less<>> &views();

} // namespace core
