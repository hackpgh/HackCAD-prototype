/**
 * @file
 * What can be read of an open project without changing it: the views of hc_query() (A-API-1 P5).
 */
#pragma once

#include "core/profiles.h"
#include "core/session.h"

#include <functional>
#include <map>
#include <string>
#include <utility>
#include <vector>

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

/** Views by name. */
using Views = std::map<std::string, View, std::less<>>;

/** One view in the table of a module (core/modules.h): its name and what it reads. Its rule is found in the schema by the name. */
using NamedView = std::pair<const char *, json::Value (*)(const Session &session, const json::Value &args)>;

/**
 * One view that can also be read beside the window, on a copy of the model that nothing changes (hc_query_apart()): its name, and
 * what it reads then. It may be called on any thread, and returns early, with a result that nobody wants, when `stop` says so.
 */
using ApartView = std::pair<const char *, json::Value (*)(const Model &model, const json::Value &args, const std::function<bool()> &stop)>;

/** The views `project` and `outline`. */
std::vector<NamedView> project_views();

/** All views of hc_query() but `rebuild`, which hc_query() answers itself: those of every module (core/modules.h). */
const Views &views();

/** Those that can be read apart, by name; each is also in views(). */
const std::map<std::string, ApartView::second_type, std::less<>> &apart_views();

} // namespace core
