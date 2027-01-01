/**
 * @file
 * The commands `link_board` and `reload_board` (R-ELEC-020, R-ELEC-021). Both take what the reader gave: a command reads no file.
 */
#include "core/electronics/board_features.h"
#include "core/electronics/boards.h"
#include "core/electronics/linked.h"
#include "core/electronics/linked_change.h"
#include "core/electronics/join_nets.h"
#include "core/eval/key.h"
#include "core/json_fields.h"
#include "core/project_commands.h"

#include <algorithm>
#include <cstddef>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace core::electronics {
namespace {

using Outcome = std::variant<Applied, Refusal>;
using json_fields::text_of;

/** What the layout of a milled board says of itself, as its file has it. */
void take_sizes(Layout &layout, Linked link) {
    layout.width = link.width;
    layout.height = link.height;
    layout.board.thickness = link.thickness;
    layout.board.copper = link.copper == 1 ? 1 : 2;
    layout.board.link = std::make_shared<const Linked>(std::move(link));
}

/** The name of a file without what follows the last dot. */
std::string stem(const std::string &file) {
    const auto dot = file.rfind('.');
    return dot == std::string::npos || dot == 0 ? file : file.substr(0, dot);
}

Outcome link_board(const Model &before, const json::Value &args) {
    if (before.layouts.size() >= MOST_LAYOUTS)
        return Refusal{"A project has " + std::to_string(MOST_LAYOUTS) + " layouts at most."};
    Applied result{before, ""};
    auto &model = result.model;
    auto read = take_file(model, args);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    auto &link = std::get<Linked>(read);
    number_new(model, link);
    Layout layout;
    layout.type = "milled";
    layout.id = "layout-" + project_commands::next_number(model, "layout");
    auto netlist = netlist_to_change(model);
    layout.netlist = netlist.id;
    result.name = project_commands::PartNames(model).take(stem(link.file));
    core::Part part{"part-" + project_commands::next_number(model, "part"), result.name, {}};
    part.features.push_back(std::make_shared<const Feature>(Feature{"board-" + project_commands::next_number(model, "board"), "board", project_commands::free_name(model, "Board (linked)"),
                                                                   json::Object{{"layout", {layout.id}}}}));
    model.parts.push_back(std::make_shared<const core::Part>(std::move(part)));
    follow_parts(result, layout.id, Linked{}, link);
    take_sizes(layout, std::move(link));
    model.layouts.push_back(std::make_shared<const Layout>(std::move(layout)));
    return keep_netlist(std::move(result), std::move(netlist));
}

Outcome reload_board(const Model &before, const json::Value &args) {
    const auto id = text_of(args, "layout");
    const auto place = project_commands::place(before.layouts, id);
    if (place == before.layouts.size())
        return project_commands::unknown("layout", id);
    const auto old = before.layouts[place]->board.link;
    if (!old)
        return Refusal{"This board does not come from KiCad, so there is no file to read again."};
    Applied result{before, old->file};
    auto read = take_file(result.model, args);
    if (auto *refused = std::get_if<Refusal>(&read))
        return std::move(*refused);
    auto now = std::get<Linked>(std::move(read));
    if (now.hash == old->hash) {
        if (now.path == old->path)
            return Refusal{"unchanged: " + now.file + " is the same as when it was last read."};
        auto moved = *old; // the same file at another place: nothing is built again
        moved.file = now.file;
        moved.path = now.path;
        moved.saved = now.saved;
        now = std::move(moved);
    } else {
        now = reloaded(result.model, *old, std::move(now));
        follow_parts(result, id, *old, now);
    }
    Layout layout = *before.layouts[place];
    take_sizes(layout, std::move(now));
    result.model.layouts[place] = std::make_shared<const Layout>(std::move(layout));
    return result;
}

/** How the step of a part is called. */
std::string step_name(const LinkedPart &part) { return part.library->name.empty() ? part.name : part.name + " " + part.library->name; }

} // namespace

std::variant<Linked, Refusal> take_file(Model &model, const json::Value &args) {
    const auto *file = args.member("file"), *board = file ? file->member("board") : nullptr, *geometry = file ? file->member("geometry") : nullptr;
    if (!board)
        return Refusal{"`args.file` has no board."};
    auto read = linked_of(*board);
    auto *link = std::get_if<Linked>(&read);
    if (!link)
        return read;
    if (link->path.empty() || link->file.empty() || link->hash.empty())
        return Refusal{"`args.file.board` does not say which file it was read from."};
    for (const auto &part : link->parts) {
        if (part.shape.empty() || model.geometry.contains(part.shape))
            continue;
        const auto *given = geometry ? geometry->member(part.shape) : nullptr;
        const auto *text = given ? given->as<std::string>() : nullptr;
        if (!text || eval::text_of(eval::sha256(*text)) != part.shape)
            return Refusal{"`args.file.geometry` does not have the 3D model of " + part.name + "."};
        model.geometry.insert_or_assign(part.shape, std::make_shared<const std::string>(*text));
    }
    return read;
}

void number_new(Model &model, Linked &link) {
    const auto give = [&](std::string &id, const char *sort) {
        if (id.empty())
            id = sort + std::to_string(++link.last);
    };
    for (auto &part : link.parts) {
        if (part.id.empty())
            part.id = "board_component-" + project_commands::next_number(model, "board_component");
        for (auto &pad : part.pads)
            give(pad.id, "pad-");
        for (auto &hole : part.holes)
            give(hole.id, "hole-");
    }
    std::set<std::string> names;
    for (const auto &hole : link.holes)
        names.insert(hole.name);
    int number = 1;
    for (auto &hole : link.holes) {
        give(hole.id, "hole-");
        while (hole.name.empty())
            if (auto name = "Hole " + std::to_string(number++); names.insert(name).second)
                hole.name = std::move(name);
    }
    const auto name_pieces = [&](LinkedRim &one) {
        for (auto &name : one.rim.names)
            give(name, "edge-");
    };
    name_pieces(link.outer);
    std::ranges::for_each(link.cut_outs, name_pieces);
}

void follow_parts(Applied &result, const std::string &layout, const Linked &before, const Linked &now) {
    std::map<std::string, const LinkedPart *> old;
    for (const auto &part : before.parts)
        old.emplace(part.id, &part);
    std::map<std::string, std::string> renamed; // the steps with the name that we gave them, and the new one
    std::vector<const LinkedPart *> added;
    for (const auto &part : now.parts) {
        const auto was = old.find(part.id);
        if (was == old.end()) {
            added.push_back(&part);
            continue;
        }
        if (step_name(*was->second) != step_name(part))
            renamed.emplace(part.id, step_name(part));
    }
    auto &model = result.model;
    std::set<std::string> gone;
    for (const auto &part : before.parts)
        gone.insert(part.id);
    for (const auto &part : now.parts)
        gone.erase(part.id);
    if (!gone.empty())
        erase_features(model, [&](const Feature &one) { return belongs(one, "board_component", layout) && gone.contains(one.id); });
    std::set<std::string> taken; // all at once, for a board has many parts
    for (const auto &part : model.parts)
        for (const auto &feature : part->features)
            taken.insert(feature->name);
    for (std::size_t i = 0; i < model.parts.size(); ++i) {
        if (!std::ranges::any_of(model.parts[i]->features, [&](const auto &one) { return belongs(*one, "board", layout); }))
            continue;
        project_commands::replace(model.parts[i], [&](core::Part &part) {
            for (const auto &[id, name] : renamed)
                if (const auto at = project_commands::place(part.features, id); at < part.features.size() && part.features[at]->name == step_name(*old.at(id)))
                    project_commands::replace(part.features[at], [&](Feature &one) { one.name = name_once(taken, name); });
            // Behind the other steps of the board, and so before all that uses a part which is back in the file.
            std::vector<std::shared_ptr<const Feature>> steps;
            for (const auto *one : added)
                steps.push_back(std::make_shared<const Feature>(Feature{one->id, "board_component", name_once(taken, step_name(*one)), json::Object{{"layout", {layout}}, {"part", {one->id}}}}));
            const auto last = std::ranges::find_if(part.features.rbegin(), part.features.rend(), [&](const auto &one) { return belongs(*one, "board", layout) || belongs(*one, "board_component", layout); });
            const auto at = std::size_t(part.features.rend() - last);
            part.features.insert(part.features.begin() + std::ptrdiff_t(at), steps.begin(), steps.end());
            if (part.marker && *part.marker >= at)
                *part.marker += steps.size();
        });
        return;
    }
}

bool is_linked_part(const Model &model, const std::string &feature) {
    return std::ranges::any_of(model.layouts, [&](const auto &layout) { return layout->board.link && std::ranges::any_of(layout->board.link->parts, [&](const LinkedPart &one) { return one.id == feature; }); });
}

std::vector<Command> linked_commands() { return {{"link_board", &link_board}, {"reload_board", &reload_board}, {"copy_linked_board", &copy_linked_board}}; }

} // namespace core::electronics
