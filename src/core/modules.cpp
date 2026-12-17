#include "core/modules.h"

#include "core/attach/commands.h"
#include "core/attach/views.h"
#include "core/features/extrude_commands.h"
#include "core/params/commands.h"
#include "core/params/views.h"
#include "core/project_commands.h"
#include "core/schema.h"
#include "core/sketch/commands.h"
#include "core/sketch/views.h"

#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace core {
namespace {

/** Puts each name of the tables of the modules with what `entry` makes of it into a map; refuses a name that is there twice. */
template <typename Map, typename Table, typename Entry>
Map joined(const std::vector<Module> &modules, Table Module::*table, const char *what, Entry entry) {
    Map result;
    std::map<std::string, const char *, std::less<>> owner;
    for (const auto &module : modules)
        for (const auto &[name, run] : module.*table) {
            if (const auto [found, added] = owner.emplace(name, module.name); !added)
                throw std::logic_error(std::string("The ") + what + " " + name + " is in the modules " + found->second +
                                       " and " + module.name + ".");
            result.emplace(name, entry(name, run));
        }
    return result;
}

} // namespace

const std::vector<Module> &modules() {
    static const std::vector<Module> all{
        {"project", project_commands::commands(), project_views()},
        {"extrude", extrude_commands::commands(), {}},
        {"attach", attach::commands(), attach::views()},
        {"sketch", sketch_commands::commands(), sketch_views::views()},
        {"params", params::commands(), params::views()},
    };
    return all;
}

Registry commands_of(const std::vector<Module> &modules) {
    return joined<Registry>(modules, &Module::commands, "command", [](const std::string &type, auto apply) {
        return CommandType{schema::definition("command:" + type), apply};
    });
}

Views views_of(const std::vector<Module> &modules) {
    return joined<Views>(modules, &Module::views, "view", [](const std::string &name, auto read) {
        return View{schema::definition("query:" + name), read};
    });
}

std::vector<ApartView> apart_views_of_modules() { return sketch_views::apart_views(); }

} // namespace core
