/**
 * @file
 * The modules of the core and what each adds to HackCAD: its command types (A-DOC-1 P4), its views of hc_query() (A-API-1 P5)
 * and those of them that can be read apart (A-API-1 P19). A module keeps its own tables; builtin_commands(), views() and
 * apart_views() only join them. A new command or view goes into the table of its module, saying there whether it needs the
 * bodies (A-API-1 K5); a new module adds one line to modules() in modules.cpp. Nothing else, hc_api.cpp included, names them.
 */
#pragma once

#include "core/commands.h"
#include "core/queries.h"

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace core {

/** What one module adds. */
struct Module {
    const char *name;              ///< Such as `sketch`; the tests find its examples by it (tests/core/examples/).
    std::vector<Command> commands; ///< Its command types; none when it has none.
    std::vector<NamedView> views;  ///< Its views; likewise.
    std::vector<ApartView> apart{}; ///< Those of its views that can also be read apart; likewise.
};

/** All modules of the core. Their order does not matter. */
const std::vector<Module> &modules();

/**
 * The command types of some modules by name, each with its rule `command:<type>` of the schema.
 * @throws std::logic_error when two of them have a command of the same name
 */
Registry commands_of(const std::vector<Module> &modules);

/**
 * The views of some modules by name, each with its rule `query:<view>` of the schema.
 * @throws std::logic_error when two of them have a view of the same name
 */
Views views_of(const std::vector<Module> &modules);

/**
 * The views of some modules that can also be read apart (A-API-1 P19, #177), by name.
 * @throws std::logic_error when two of them have one of the same name
 */
std::map<std::string, ReadApart, std::less<>> apart_views_of(const std::vector<Module> &modules);

} // namespace core
