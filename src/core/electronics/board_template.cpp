/**
 * @file
 * The command `insert_board_template`: a board that is ready to use, from a file of data/board_templates (R-ELEC-013 C1 to C3). It
 * goes the way of the commands that a member would use, so that nothing of the board knows the file it came from.
 */
#include "core/electronics/board.h"
#include "core/electronics/boards.h"
#include "core/electronics/layout.h"
#include "core/electronics/netlist.h"
#include "core/json_fields.h"
#include "core/profile_layers.h"
#include "core/project_commands.h"
#include "core/schema.h"

#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using json_fields::number_of;
using json_fields::text_of;
using json_fields::texts;
using Names = std::map<std::string, std::string, std::less<>>;

constexpr unsigned char BYTES[] = {
#include "board_templates.inc" // made by CMake: the files of data/board_templates, each with a zero at the end
};

/** The files by their IDs; the tests read every one, so a fault is one of the build. */
const std::map<std::string, json::Value, std::less<>> &templates() {
    static const auto loaded = [] {
        std::map<std::string, json::Value, std::less<>> all;
        for (const auto &file : embedded_files({reinterpret_cast<const char *>(BYTES), sizeof BYTES})) {
            auto read = json_of(file);
            auto *content = std::get_if<json::Value>(&read);
            if (const auto problem = content ? schema::check(*content, *schema::definition("board_template_file")) : std::optional(std::get<std::string>(read)))
                throw std::logic_error("The board template " + file.name + " cannot be used: " + *problem);
            auto id = text_of(*content, "id");
            all.emplace(std::move(id), std::move(*content));
        }
        return all;
    }();
    return loaded;
}

const json::Array &list(const json::Value &value, std::string_view name) { return *value.member(name)->as<json::Array>(); }

/** A name that no net has yet: `SDA`, then `SDA 2`. */
std::string free_name(const Netlist &netlist, const std::string &wish) {
    auto name = wish;
    for (int number = 2; std::ranges::find(netlist.nets, name, &Net::name) != netlist.nets.end(); ++number)
        name = wish + " " + std::to_string(number);
    return name;
}

/** Puts the parts of a template on the board that was just added, and says which designator each key got. */
std::variant<Names, Refusal> place_parts(Applied &result, const json::Value &file, const std::string &layout) {
    Names names;
    for (const auto &part : list(file, "parts")) {
        auto args = *part.as<json::Object>();
        args.erase("key");
        args.insert_or_assign("layout", json::Value{layout});
        auto placed = place_on_board(result.model, {std::move(args)});
        if (const auto *refused = std::get_if<Refusal>(&placed))
            return *refused;
        auto &next = std::get<Applied>(placed);
        names.emplace(text_of(part, "key"), next.name);
        result.model = std::move(next.model);
    }
    return names;
}

/** Connects them, and says which net each name of the template became. */
std::variant<Names, Refusal> connect_parts(Model &model, const json::Value &file, const Names &parts) {
    auto netlist = *model.netlist;
    Names nets;
    for (const auto &wish : list(file, "nets")) {
        const auto name = text_of(wish, "name"), role = text_of(wish, "role");
        // The grounds of a project are one. A supply of its own stays apart: two that both give a voltage must not be joined.
        auto net = role == "ground" ? std::ranges::find(netlist.nets, name, &Net::name) : netlist.nets.end();
        if (net == netlist.nets.end()) {
            if (netlist.nets.size() >= MOST_NETS)
                return Refusal{"A netlist has " + std::to_string(MOST_NETS) + " nets at most."};
            Net made{.id = "net-" + project_commands::next_number(model, "net"), .name = free_name(netlist, name), .role = role, .pins = {}, .unknown = {}};
            net = netlist.nets.insert(netlist.nets.end(), std::move(made));
        }
        for (const auto &pin : texts(wish.member("pins")))
            net->pins.push_back(parts.find(designator_of(pin))->second + "." + std::string(number_of_pin(pin)));
        nets.emplace(name, net->id);
    }
    model.netlist = std::make_shared<const Netlist>(std::move(netlist));
    return nets;
}

/** Its traces and vias, unlocked, so that route assist may move them. */
void add_copper(Model &model, Board &board, const json::Value &file, const Names &nets) {
    for (const auto &one : list(file, "traces")) {
        auto id = "trace-" + project_commands::next_number(model, "trace");
        board.traces.push_back({.id = std::move(id),
                                .net = nets.at(text_of(one, "net")),
                                .top = text_of(one, "layer") == "top",
                                .width = *board.width,
                                .points = points_of(one.member("points")),
                                .locked = false});
    }
    for (const auto &one : list(file, "vias")) {
        auto id = "via-" + project_commands::next_number(model, "via");
        board.vias.push_back({.id = std::move(id),
                              .net = nets.at(text_of(one, "net")),
                              .at = {number_of(one, "x", 0), number_of(one, "y", 0)},
                              .drill = VIA_DRILL,
                              .size = VIA_SIZE,
                              .locked = false});
    }
}

std::variant<Applied, Refusal> insert_board_template(const Model &before, const json::Value &args) {
    const auto id = text_of(args, "template");
    const auto found = templates().find(id);
    if (found == templates().end())
        return project_commands::unknown("board template", id);
    const auto &file = found->second;
    json::Object form{{"type", {"milled"}}};
    for (const char *name : {"width", "height", "corner", "copper", "thickness"})
        form.emplace(name, *file.member(name));
    auto added = add_layout(before, {std::move(form)});
    if (const auto *refused = std::get_if<Refusal>(&added))
        return *refused;
    auto result = std::get<Applied>(std::move(added));
    const auto board = result.model.layouts.back()->id; // a copy, as the model gives way to the next one with every part
    const auto parts = place_parts(result, file, board);
    if (const auto *refused = std::get_if<Refusal>(&parts))
        return *refused;
    const auto nets = connect_parts(result.model, file, std::get<Names>(parts));
    if (const auto *refused = std::get_if<Refusal>(&nets))
        return *refused;
    auto layout = *result.model.layouts.back();
    layout.board.width = number_of(*file.member("rules"), "width", 0);
    layout.board.clearance = number_of(*file.member("rules"), "clearance", 0);
    add_copper(result.model, layout.board, file, std::get<Names>(nets));
    result.model.layouts.back() = std::make_shared<const Layout>(std::move(layout));
    result.name = text_of(file, "name");
    return result;
}

} // namespace

std::vector<Command> template_commands() { return {{"insert_board_template", &insert_board_template}}; }

} // namespace core::electronics
