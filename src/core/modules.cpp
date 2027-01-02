#include "core/inlay/inlay.h"
#include "core/modules.h"

#include "core/artwork/artwork.h"
#include "core/carving/carving.h"
#include "core/assembly/assembly.h"
#include "core/attach/commands.h"
#include "core/attach/views.h"
#include "core/cabinets/cabinets.h"
#include "core/cam/board_commands.h"
#include "core/cam/cam.h"
#include "core/cam/height_commands.h"
#include "core/drawing/views.h"
#include "core/electronics/module.h"
#include "core/exchange/import_commands.h"
#include "core/exchange/views.h"
#include "core/features/edge_profile_commands.h"
#include "core/features/extrude_commands.h"
#include "core/features/extrude_views.h"
#include "core/features/fit_commands.h"
#include "core/features/flex_commands.h"
#include "core/features/hole_commands.h"
#include "core/features/pattern_commands.h"
#include "core/features/round_commands.h"
#include "core/features/shape_commands.h"
#include "core/features/shell_commands.h"
#include "core/features/split_commands.h"
#include "core/history/history.h"
#include "core/joints/joints.h"
#include "core/library/insert_commands.h"
#include "core/library/parts_list.h"
#include "core/library/machines.h"
#include "core/marks/commands.h"
#include "core/measure_views.h"
#include "core/params/commands.h"
#include "core/params/variants.h"
#include "core/params/views.h"
#include "core/plans/plans.h"
#include "core/print/bed_check.h"
#include "core/print/slots.h"
#include "core/project_commands.h"
#include "core/schema.h"
#include "core/sketch/commands.h"
#include "core/sketch/views.h"
#include "core/stock/project.h"
#include "core/tolerance/commands.h"
#include "core/turning/turning.h"
#include "core/tutorials.h"

#include <functional>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace core {
namespace {

/** Puts each entry of the tables of the modules under its name with what `entry` makes of it into a map; refuses a name that is there twice. */
template <typename Map, typename Table, typename Entry>
Map joined(const std::vector<Module> &modules, Table Module::*table, const char *what, Entry entry) {
    Map result;
    std::map<std::string, const char *, std::less<>> owner;
    for (const auto &module : modules)
        for (const auto &one : module.*table) {
            if (const auto [found, added] = owner.emplace(one.name, module.name); !added)
                throw std::logic_error(std::string("The ") + what + " " + one.name + " is in the modules " + found->second +
                                       " and " + module.name + ".");
            result.emplace(one.name, entry(one));
        }
    return result;
}

} // namespace

const std::vector<Module> &modules() {
    static const std::vector<Module> all{
        {"project", project_commands::commands(), project_views(), {}},
        {"extrude", extrude_commands::commands(), extrude_views::views(), {}},
        {"shapes", shape_commands::commands(), {}, {}},
        {"holes", hole_commands::commands(), hole_commands::views(), {}},
        {"patterns", pattern_commands::commands(), pattern_commands::views(), {}},
        {"rounds", round_commands::commands(), round_commands::views(), {}},
        {"shells", shell_commands::commands(), {}, {}},
        {"splits", split_commands::commands(), {}, {}},
        {"flex", flex_commands::commands(), flex_commands::views(), {}},
        {"edge_profiles", edge_profile_commands::commands(), {}, {}},
        {"fits", fit_commands::commands(), fit_commands::views(), {}},
        {"artwork", artwork::commands(), artwork::views(), {}},
        {"inlay", inlay::commands(), {}, {}},
        {"carving", carving::commands(), carving::views(), carving::apart_views()},
        {"attach", attach::commands(), attach::views(), {}},
        {"sketch", sketch_commands::commands(), sketch_views::views(), sketch_views::apart_views()},
        {"params", params::commands(), params::views(), {}},
        {"stock", stock::commands(), stock::views(), stock::apart_views()},
        {"cabinets", cabinets::commands(), cabinets::views(), cabinets::apart_views()},
        {"joints", joints::commands(), joints::views(), joints::apart_views()},
        {"assembly", assembly::commands(), assembly::views(), assembly::apart_views()},
        {"turning", turning::commands(), turning::views(), turning::apart_views()},
        {"tolerance", tolerance::commands(), tolerance::views(), tolerance::apart_views()},
        {"marks", marks::commands(), marks::views(), marks::apart_views()},
        {"variants", params::variant_commands(), params::variant_views(), params::variant_apart_views()},
        {"history", history::commands(), history::views(), history::apart_views()},
        {"measure", {}, measure_views::views(), {}},
        {"print", print::commands(), print::views(), print::apart_views()},
        {"plans", plans::commands(), plans::views(), plans::apart_views()},
        {"cam", cam::commands(), cam::views(), cam::apart_views()},
        {"board_milling", cam::board_commands(), cam::board_views(), cam::board_apart_views()},
        {"height_map", cam::height_commands(), cam::height_views(), cam::height_apart_views()},
        {"exchange", exchange::commands(), exchange::views(), {}},
        {"drawing", drawing::commands(), drawing::views(), drawing::apart_views()},
        {"electronics", electronics::commands(), electronics::views(), electronics::apart_views()},
        {"tutorials", {}, tutorial_views(), {}},
        {"library", library_commands::commands(), library_commands::views(), {library_commands::template_apart_view(), library_commands::machine_apart_view(), library_commands::shapes_apart_view()}},
        {"parts_list", {}, library_commands::parts_list_views(), library_commands::parts_list_apart_views()},
    };
    return all;
}

Registry commands_of(const std::vector<Module> &modules) {
    return joined<Registry>(modules, &Module::commands, "command", [](const Command &command) {
        return CommandType{schema::definition(std::string("command:") + command.name), command.apply, command.needs_bodies};
    });
}

Views views_of(const std::vector<Module> &modules) {
    return joined<Views>(modules, &Module::views, "view", [](const NamedView &view) {
        return View{schema::definition(std::string("query:") + view.name), view.read, view.needs_bodies};
    });
}

std::map<std::string, ReadApart, std::less<>> apart_views_of(const std::vector<Module> &modules) {
    return joined<std::map<std::string, ReadApart, std::less<>>>(modules, &Module::apart, "view read apart",
                                                                 [](const ApartView &view) { return view.read; });
}

} // namespace core
