#include "core/sketch/views.h"

#include "core/sketch/commands.h"
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"

#include <string>
#include <utility>
#include <variant>

namespace core::sketch_views {
namespace {

json::Value problem(std::string text) { return {json::Object{{"problem", {std::move(text)}}}}; }

json::Value pair(sketch::Vec at) { return {json::Array{{at.x}, {at.y}}}; }

json::Value ids(const std::vector<std::string> &list) {
    json::Array out;
    for (const auto &id : list)
        out.push_back({id});
    return {std::move(out)};
}

const char *name_of(sketch::State state) {
    switch (state) {
    case sketch::State::free:
        return "free";
    case sketch::State::defined:
        return "defined";
    case sketch::State::conflict:
        break;
    }
    return "conflict";
}

} // namespace

json::Value read_shape(const Session &session, const json::Value &args) {
    const auto was = sketch_commands::read(*session.document().snapshot(), *args.member("feature")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&was))
        return problem(refused->reason);
    const auto request = sketch_commands::request_of(args);
    if (const auto *refused = std::get_if<Refusal>(&request))
        return problem(refused->reason);
    const auto result = sketch::draw(std::get<sketch::Sketch>(was), std::get<sketch::Request>(request));
    if (const auto *why = std::get_if<std::string>(&result))
        return problem(*why);
    const auto &drawn = std::get<sketch::Drawn>(result);
    sketch::Sketch shape;
    for (const auto &id : drawn.entities)
        shape.entities.push_back(*drawn.sketch.find(id));
    json::Array rules, sizes;
    for (const auto &added : drawn.rules)
        rules.push_back({json::Object{{"type", {added.rule.type}}, {"at", pair(added.at)}}});
    for (const double size : drawn.sizes)
        sizes.push_back({size});
    json::Object out{{"entities", sketch::to_json(shape)["entities"]}, {"rules", {std::move(rules)}}, {"sizes", {std::move(sizes)}}};
    if (drawn.end)
        out.emplace("end", json::Object{{"entity", {drawn.end->entity}},
                                        {"at", {std::string(drawn.end->spot == sketch::Spot::start ? "start" : "end")}}});
    return {std::move(out)};
}

json::Value read_state(const Session &session, const json::Value &args) {
    const auto sketch = sketch_commands::read(*session.document().snapshot(), *args.member("sketch")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&sketch))
        return problem(refused->reason);
    return {json::Object{{"state", {std::string(name_of(sketch::analyse(std::get<sketch::Sketch>(sketch)).state))}}}};
}

json::Object facts_of(const sketch::Sketch &sketch) {
    const auto found = sketch::regions(sketch);
    json::Array regions, crossings;
    for (const auto &region : found.list) {
        json::Array outlines;
        for (const auto &corners : region.outlines) {
            json::Array outline;
            for (const auto corner : corners)
                outline.push_back(pair(corner));
            outlines.push_back({std::move(outline)});
        }
        regions.push_back({json::Object{{"name", {region.name}},
                                        {"area", {region.area}},
                                        {"entities", ids(region.entities)},
                                        {"outlines", {std::move(outlines)}}}});
    }
    for (const auto &crossing : found.crossings)
        crossings.push_back({json::Object{{"at", pair(crossing.at)},
                                          {"entities", ids({crossing.entities.first, crossing.entities.second})}}});
    return {{"regions", {std::move(regions)}},
            {"crossings", {std::move(crossings)}}};
}

} // namespace core::sketch_views
