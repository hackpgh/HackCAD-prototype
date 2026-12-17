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

/** What a view reads: what `hc_schema.json` describes as `view:<view>`. It gets arguments that fit the rule. */
using ReadView = json::Value (*)(const Session &session, const json::Value &args);

/** One view. */
struct View {
    /** What its arguments must look like, as JSON Schema; `hc_schema.json` has it as `query:<view>`. */
    const json::Value *arguments;
    ReadView read;
    /**
     * Whether what it gives names faces or edges of the bodies as they are now (A-API-1 K5): hc_query() refuses it with HC_BUSY at
     * once while a rebuild runs, or when the body it names has been replaced, and does not wait, as a window asks while the pointer
     * moves.
     */
    bool needs_bodies;
};

/** Views by name. */
using Views = std::map<std::string, View, std::less<>>;

/**
 * One view in the table of a module (core/modules.h): its name, what it reads, and whether it needs the bodies as they are now
 * (View::needs_bodies). Its rule is found in the schema by the name. A view that gives names of faces or edges of bodies must say
 * so; schema_test.cpp fails when it does not.
 */
struct NamedView {
    const char *name;
    ReadView read;
    bool needs_bodies = false;
};

/**
 * What a view reads beside the window, on a copy of the model that nothing changes (hc_query_apart()). It may be called on any
 * thread, and returns early, with a result that nobody wants, when `stop` says so.
 */
using ReadApart = json::Value (*)(const Model &model, const json::Value &args, const std::function<bool()> &stop);

/** One view that can also be read apart, in the table of a module (core/modules.h): its name, which views() has too, and what it reads then. */
struct ApartView {
    const char *name;
    ReadApart read;
};

/** The views `project` and `outline`. */
std::vector<NamedView> project_views();

/** All views of hc_query() but `rebuild`, which hc_query() answers itself: those of every module (core/modules.h). */
const Views &views();

/** Those that can be read apart, by name, of every module; each is also in views(). */
const std::map<std::string, ReadApart, std::less<>> &apart_views();

} // namespace core
