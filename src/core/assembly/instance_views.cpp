#include "core/assembly/instance_commands.h"
#include "core/assembly/instances.h"
#include "core/assembly/mates.h"
#include "core/print/process.h"
#include "core/session.h"

#include <cstddef>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <utility>

namespace assembly {
namespace {

json::Value numbers(const At &at) {
    json::Array list;
    for (const double number : at)
        list.push_back({number});
    return {std::move(list)};
}

/** What the source of a missing one was, in plain words. */
std::string missing_words(const Instance &one) {
    if (one.kind == "part" || one.kind == "assembly")
        return "The part that it places is no longer in the project.";
    return "What it places is not in the project, or this version of HackCAD cannot show it.";
}

} // namespace

json::Value instances_view(const core::Session &session, const json::Value & /*args*/) {
    const auto model = session.document().snapshot();
    const auto plan = eval::plan_of(*model);
    const auto all = leaves(*model);
    std::map<std::string, std::size_t, std::less<>> counts; // of the parts under each path
    json::Array placed, instances, groups, sources;
    std::set<std::string> used;
    for (const auto &leaf : all) {
        for (auto end = leaf.path.rfind('/'); end != std::string::npos; end = end == 0 ? std::string::npos : leaf.path.rfind('/', end - 1))
            ++counts[leaf.path.substr(0, end)];
        json::Object its{{"path", {leaf.path}}, {"source", {leaf.instance->source}}, {"at", numbers(at_of(leaf.at))}};
        if (leaf.missing)
            its.emplace("missing", json::Value{true});
        else
            used.insert(leaf.instance->source);
        if (leaf.hidden)
            its.emplace("hidden", json::Value{true});
        placed.push_back({std::move(its)});
    }
    std::map<std::string, std::size_t, std::less<>> parts_in; // of a sub-assembly, wherever it stands
    for (const auto &[path, count] : counts)
        if (const auto one = find(*model, std::string_view(path).substr(path.rfind('/') + 1)))
            parts_in[one->source] = count;
    std::map<std::string, std::string> stills;
    for (const auto &one : model->instances) {
        json::Object its{{"id", {one->id}}, {"name", {one->name}}, {"kind", {one->kind}}, {"source", {one->source}}, {"at", numbers(one->at)}, {"mode", {one->mode}}};
        if (!one->parent.empty())
            its.emplace("parent", json::Value{one->parent});
        if (one->hidden)
            its.emplace("hidden", json::Value{true});
        if (const auto [still, is_new] = stills.try_emplace(one->parent); (is_new ? still->second = still_in(*model, one->parent) : still->second) == one->id)
            its.emplace("still", json::Value{true});
        if (is_missing(*model, *one))
            its.emplace("missing", json::Value{missing_words(*one)});
        instances.push_back({std::move(its)});
    }
    for (const auto &group : model->assemblies)
        groups.push_back({json::Object{{"id", {group->id}}, {"name", {group->name}}, {"parts", {static_cast<double>(parts_in[group->id])}}}});
    for (const auto &part : model->parts) {
        json::Array bodies;
        std::string process;
        for (const auto *body : bodies_of(plan, part->id)) {
            if (bodies.empty())
                process = core::print::process_of(*model, plan, *body);
            bodies.push_back({body->id});
        }
        sources.push_back({json::Object{{"part", {part->id}}, {"name", {part->name}}, {"process", {process}}, {"bodies", {std::move(bodies)}}}});
    }
    return {json::Object{{"instances", {std::move(instances)}},
                         {"assemblies", {std::move(groups)}},
                         {"sources", {std::move(sources)}},
                         {"placed", {std::move(placed)}},
                         {"sourcesUsed", {static_cast<double>(used.size())}}}};
}

} // namespace assembly
