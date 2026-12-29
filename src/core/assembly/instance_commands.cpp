/**
 * @file
 * The commands for instances and sub-assemblies (R-ASM-001 C1, C6, R-ASM-002 C1, C4 to C6). Each is one step of undo.
 */
#include "core/assembly/instance_commands.h"

#include "core/assembly/instances.h"
#include "core/assembly/mate_commands.h"
#include "core/assembly/mates.h"
#include "core/command_support.h"
#include "core/exchange/import_commands.h"
#include "core/library/insert_commands.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <utility>
#include <variant>
#include <vector>

namespace assembly {
namespace {

using namespace core::command_support;
using core::Applied;
using core::Model;
using core::Refusal;

std::string optional_text(const json::Value &args, const char *name) {
    const auto *given = args.member(name);
    return given ? *given->as<std::string>() : std::string();
}

std::vector<std::string> ids_in(const json::Value &args, const char *name) {
    std::vector<std::string> ids;
    if (const auto *given = args.member(name))
        for (const auto &id : *given->as<json::Array>())
            if (std::ranges::find(ids, *id.as<std::string>()) == ids.end())
                ids.push_back(*id.as<std::string>());
    return ids;
}

/** A name that no other instance in the same sub-assembly has: with ` 2`, ` 3` and so on when it is taken. */
std::string free_name(const Model &model, const std::string &parent, const std::string &wanted, const std::string &but = {}) {
    std::set<std::string, std::less<>> taken;
    for (const auto &one : model.instances)
        if (one->parent == parent && one->id != but)
            taken.insert(one->name);
    if (!taken.contains(wanted))
        return wanted;
    for (std::size_t n = 2;; ++n)
        if (const auto name = wanted + " " + std::to_string(n); !taken.contains(name))
            return name;
}

std::string group_name(const Model &model, const std::string &id) {
    const auto group = find_group(model, id);
    return group ? group->name : id;
}

/** The numbers of a place; a refusal when they bend, mirror or stretch. */
std::variant<At, Refusal> at_in(const json::Value &value) {
    if (auto wrong = core::exchange::not_a_place(value))
        return *wrong;
    At at{};
    const auto &list = *value.as<json::Array>();
    std::ranges::transform(list, at.begin(), [](const auto &number) { return *number.template as<double>(); });
    return at_of(motion_of(at));
}

/** Changes an instance of the model, which has it. */
void change(Model &model, const std::string &id, const std::function<void(Instance &)> &edit) {
    auto &place = *std::ranges::find_if(model.instances, [&](const auto &one) { return one->id == id; });
    Instance changed = *place;
    edit(changed);
    place = std::make_shared<const Instance>(std::move(changed));
}

/** Why a sub-assembly cannot go into another: it is that one, or contains it (R-ASM-002 C5). */
std::optional<Refusal> goes_round(const Model &model, const std::string &group, const std::string &into) {
    const auto way = chain(model, group, into);
    if (into.empty() || way.empty())
        return std::nullopt;
    std::string names;
    for (const auto &id : way)
        names += group_name(model, id) + " > ";
    return Refusal{"A sub-assembly cannot contain itself: " + names + group_name(model, group)};
}

/** Takes out the sub-assemblies that nothing places any more, with what belongs to them. */
void sweep(Model &model) {
    std::set<std::string, std::less<>> used;
    std::vector<std::string> open{{}};
    while (!open.empty()) {
        const auto parent = std::move(open.back());
        open.pop_back();
        for (const auto &one : model.instances)
            if (one->parent == parent && one->kind == "assembly" && used.insert(one->source).second)
                open.push_back(one->source);
    }
    std::erase_if(model.instances, [&](const auto &one) { return !one->parent.empty() && !used.contains(one->parent); });
    std::erase_if(model.assemblies, [&](const auto &one) { return !used.contains(one->id); });
    sweep_mates(model);
}

/** The result, or why the instances could not be used then. */
Outcome checked(Applied result) {
    if (auto wrong = wrong_in(result.model))
        return *wrong;
    return result;
}

/** The part that a component of the library is in a part of its own, unchanged and in its own axes: made, unless the project has it. */
std::variant<std::string, Refusal> library_source(Applied &result, const json::Value &component) {
    static const auto insert = [] {
        for (const auto &one : core::library_commands::commands())
            if (std::string_view(one.name) == "insert_part")
                return one.apply;
        return core::ApplyCommand{};
    }();
    auto outcome = insert(result.model, component);
    if (const auto *refused = std::get_if<Refusal>(&outcome))
        return *refused;
    auto made = std::move(std::get<Applied>(outcome).model);
    const auto &part = *made.parts.back();
    const auto &step = *part.features.front();
    for (const auto &other : result.model.parts)
        if (other->features.size() == 1 && other->features.front()->type == step.type && !other->features.front()->suppressed &&
            json::write({other->features.front()->params}) == json::write({step.params}) && other->features.front()->formulas.empty())
            return other->id;
    auto id = part.id;
    result.model = std::move(made);
    return id;
}

/** Places a part, a component of the library or a sub-assembly (R-ASM-001 C1). */
Outcome insert_instance(const Model &before, const json::Value &args) {
    Applied result{before, {}};
    Instance one{.id = {}, .name = optional_text(args, "name"), .parent = optional_text(args, "into")};
    if (!one.parent.empty() && !find_group(before, one.parent))
        return core::project_commands::unknown("into", one.parent);
    const int sources = (args.member("part") ? 1 : 0) + (args.member("assembly") ? 1 : 0) + (args.member("library") ? 1 : 0);
    if (sources != 1)
        return Refusal{"An instance has one source: `part`, `assembly` or `library`."};
    if (const auto *component = args.member("library")) {
        auto made = library_source(result, *component);
        if (const auto *refused = std::get_if<Refusal>(&made))
            return *refused;
        one.source = std::get<std::string>(std::move(made));
        if (optional_text(*component, "as") == "reference")
            one.mode = "reference";
    } else {
        one.kind = args.member("part") ? "part" : "assembly";
        one.source = text(args, one.kind.c_str());
        if (is_missing(before, one))
            return core::project_commands::unknown(one.kind, one.source);
        if (one.kind == "assembly")
            if (auto wrong = goes_round(before, one.source, one.parent))
                return *wrong;
    }
    if (one.name.empty()) {
        const auto part = std::ranges::find_if(result.model.parts, [&](const auto &its) { return its->id == one.source; });
        one.name = part == result.model.parts.end() ? group_name(before, one.source) : (*part)->name;
    }
    one.name = free_name(before, one.parent, one.name);
    if (const auto *mode = args.member("mode"))
        one.mode = *mode->as<std::string>();
    if (const auto *at = args.member("at")) {
        const auto read = at_in(*at);
        if (const auto *refused = std::get_if<Refusal>(&read))
            return *refused;
        one.at = std::get<At>(read);
    }
    one.id = "inst-" + next_number(result.model, "inst");
    result.name = one.name;
    result.model.instances.push_back(std::make_shared<const Instance>(std::move(one)));
    return checked(std::move(result));
}

/** Changes the name, place, mode, visibility or source of one instance. */
Outcome set_instance(const Model &before, const json::Value &args) {
    const auto &id = text(args, "instance");
    const auto was = find(before, id);
    if (!was)
        return core::project_commands::unknown("instance", id);
    Applied result{before, was->name};
    Instance one = *was;
    if (const auto *name = args.member("name")) {
        one.name = *name->as<std::string>();
        if (one.name.find_first_not_of(" \t\r\n") == std::string::npos)
            return Refusal{"A name can't be empty"};
        if (free_name(before, one.parent, one.name, id) != one.name)
            return Refusal{"Another instance is called " + one.name};
        result.name = one.name;
        // A sub-assembly that stands at one place has the name that is seen there.
        const auto places = std::ranges::count_if(before.instances, [&](const auto &other) { return other->kind == "assembly" && other->source == one.source; });
        if (one.kind == "assembly" && places == 1)
            for (auto &group : result.model.assemblies)
                if (group->id == one.source) {
                    auto renamed = *group;
                    renamed.name = one.name;
                    group = std::make_shared<const SubAssembly>(std::move(renamed));
                }
    }
    if (const auto *at = args.member("at")) {
        const auto read = at_in(*at);
        if (const auto *refused = std::get_if<Refusal>(&read))
            return *refused;
        // Joined to others it goes as near as its joints let it.
        if (auto clash = move(result.model, {id}, kernel::then(back(motion_of(one.at)), motion_of(std::get<At>(read)))))
            return Refusal{std::move(clash->reason)};
        one.at = find(result.model, id)->at;
    }
    if (const auto *grounded = args.member("grounded")) {
        for (const auto &other : before.instances)
            if (other->parent == one.parent && other->grounded)
                change(result.model, other->id, [](Instance &changed) { changed.grounded = false; });
        one.grounded = *grounded->as<bool>();
    }
    if (const auto *loose = args.member("loose"))
        one.loose = *loose->as<bool>();
    if (const auto *mode = args.member("mode"))
        one.mode = *mode->as<std::string>();
    if (const auto *hidden = args.member("hidden"))
        one.hidden = *hidden->as<bool>();
    if (const auto *part = args.member("part")) { // another source at the same place, also for one whose source is gone
        one.kind = "part";
        one.source = *part->as<std::string>();
        one.source_unknown = {};
        if (is_missing(before, one))
            return core::project_commands::unknown("part", one.source);
    }
    change(result.model, id, [&](Instance &changed) { changed = std::move(one); });
    sweep(result.model);
    return checked(std::move(result));
}

/** Moves instances of one sub-assembly together, by a motion in its axes, as far as their joints let them. */
Outcome move_instances(const Model &before, const json::Value &args) {
    auto tried = move_tried(before, args);
    if (auto *clash = std::get_if<Clash>(&tried))
        return Refusal{std::move(clash->reason)};
    return std::get<Applied>(std::move(tried));
}

Outcome delete_instances(const Model &before, const json::Value &args) {
    const auto ids = ids_in(args, "instances");
    if (auto wrong = not_together(before, ids))
        return *wrong;
    Applied result{before, called(before, ids)};
    std::erase_if(result.model.instances, [&](const auto &one) { return std::ranges::find(ids, one->id) != ids.end(); });
    sweep(result.model);
    return result;
}

/** Makes a sub-assembly of instances that are side by side, which stay where they are, or an empty one (R-ASM-002 C1). */
Outcome create_assembly(const Model &before, const json::Value &args) {
    const auto ids = ids_in(args, "instances");
    if (!ids.empty())
        if (auto wrong = not_together(before, ids))
            return *wrong;
    const auto parent = ids.empty() ? optional_text(args, "into") : find(before, ids.front())->parent;
    if (!parent.empty() && !find_group(before, parent))
        return core::project_commands::unknown("into", parent);
    const auto wanted = text(args, "name");
    if (wanted.find_first_not_of(" \t\r\n") == std::string::npos)
        return Refusal{"A name can't be empty"};
    Applied result{before, free_name(before, parent, wanted)};
    SubAssembly group{.id = "assembly-" + next_number(result.model, "assembly"), .name = result.name};
    for (const auto &id : ids)
        change(result.model, id, [&](Instance &one) { one.parent = group.id; });
    Instance placed{.id = "inst-" + next_number(result.model, "inst"), .name = result.name, .parent = parent, .kind = "assembly", .source = group.id};
    result.model.assemblies.push_back(std::make_shared<const SubAssembly>(std::move(group)));
    const auto still = still_in(before, parent);
    placed.grounded = std::ranges::find(ids, still) != ids.end();
    const auto placed_id = placed.id;
    result.model.instances.push_back(std::make_shared<const Instance>(std::move(placed)));
    mates_grouped(result.model, ids, placed_id);
    return checked(std::move(result));
}

/** Moves instances into another sub-assembly, or out of one; what is seen stays where it is. */
Outcome regroup_instances(const Model &before, const json::Value &args) {
    const auto ids = ids_in(args, "instances");
    if (auto wrong = not_together(before, ids))
        return *wrong;
    const auto path_of = [&](const char *name) { return optional_text(args, name); };
    const auto from = stands(before, path_of("from")), into = stands(before, path_of("into"));
    const auto group_at = [&](const std::string &path) {
        const auto last = path.empty() ? nullptr : find(before, std::string_view(path).substr(path.rfind('/') + 1));
        return last && last->kind == "assembly" ? last->source : std::string();
    };
    const auto target = group_at(path_of("into"));
    if (!into || (target.empty() && !path_of("into").empty()))
        return core::project_commands::unknown("into", path_of("into"));
    if (!from || group_at(path_of("from")) != find(before, ids.front())->parent)
        return core::project_commands::unknown("from", path_of("from"));
    for (const auto &id : ids)
        if (const auto one = find(before, id); one->kind == "assembly")
            if (auto wrong = goes_round(before, one->source, target))
                return *wrong;
    Applied result{before, called(before, ids)};
    if (target == find(before, ids.front())->parent)
        return result;
    const auto change_of_axes = kernel::then(*from, back(*into));
    for (const auto &id : ids) {
        const auto name = free_name(result.model, target, find(before, id)->name, id);
        change(result.model, id, [&](Instance &one) {
            one.name = name;
            one.parent = target;
            one.at = at_of(kernel::then(motion_of(one.at), change_of_axes));
            one.grounded = false;
        });
    }
    mates_regrouped(result.model, before, ids, path_of("from"), path_of("into"));
    return checked(std::move(result));
}

/** Puts what a sub-assembly contains in its place (R-ASM-002 C6). Where it stands at other places too, it stays as it is there. */
Outcome dissolve_assembly(const Model &before, const json::Value &args) {
    const auto &id = text(args, "instance");
    const auto group = find(before, id);
    if (!group)
        return core::project_commands::unknown("instance", id);
    if (group->kind != "assembly")
        return Refusal{group->name + " is not a sub-assembly."};
    Applied result{before, group->name};
    std::erase_if(result.model.instances, [&](const auto &one) { return one->id == id; });
    const bool elsewhere = std::ranges::any_of(result.model.instances, [&](const auto &one) { return one->kind == "assembly" && one->source == group->source; });
    const bool held_all = still_in(before, group->parent) == id; // then what stays still in it stays still for all
    const auto inner = still_in(before, group->source);
    std::map<std::string, std::string> became;
    for (const auto &member : before.instances) {
        if (member->parent != group->source)
            continue;
        Instance one = *member;
        if (elsewhere) {
            one.id = "inst-" + next_number(result.model, "inst");
            became.emplace(member->id, one.id);
        }
        one.grounded = held_all && member->id == inner;
        one.name = free_name(result.model, group->parent, one.name, elsewhere ? std::string() : member->id);
        one.parent = group->parent;
        one.at = at_of(kernel::then(motion_of(one.at), motion_of(group->at)));
        one.hidden = one.hidden || group->hidden;
        if (group->mode == "reference")
            one.mode = group->mode;
        if (elsewhere)
            result.model.instances.push_back(std::make_shared<const Instance>(std::move(one)));
        else
            change(result.model, member->id, [&](Instance &changed) { changed = std::move(one); });
    }
    mates_dissolved(result.model, before, *group, became);
    sweep(result.model);
    return checked(std::move(result));
}

} // namespace

std::vector<core::Command> instance_commands() {
    return {{"insert_instance", &insert_instance},     {"set_instance", &set_instance},           {"move_instances", &move_instances},
            {"delete_instances", &delete_instances},   {"create_assembly", &create_assembly},     {"regroup_instances", &regroup_instances},
            {"dissolve_assembly", &dissolve_assembly}};
}

} // namespace assembly
