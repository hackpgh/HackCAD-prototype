#include "core/sketch/views.h"

#include "core/sketch/commands.h"
#include "core/sketch/regions.h"
#include "core/sketch/solver.h"
#include "core/sketch/spline.h"

#include <algorithm>
#include <string>
#include <utility>
#include <variant>

namespace core::sketch_views {
namespace {

json::Value problem(std::string text) { return {json::Object{{"problem", {std::move(text)}}}}; }

json::Value pair(sketch::Vec at) { return {json::Array{{at.x}, {at.y}}}; }

json::Value line(const std::vector<sketch::Vec> &corners) {
    json::Array out;
    for (const auto corner : corners)
        out.push_back(pair(corner));
    return {std::move(out)};
}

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
    json::Array rules, sizes;
    for (const auto &added : drawn.rules)
        rules.push_back({json::Object{{"type", {added.rule.type}}, {"at", pair(added.at)}}});
    for (const double size : drawn.sizes)
        sizes.push_back({size});
    json::Object out{{"entities", sketch_views::drawn(drawn.sketch, &drawn.entities)}, {"rules", {std::move(rules)}}, {"sizes", {std::move(sizes)}}};
    if (drawn.end)
        out.emplace("end", json::Object{{"entity", {drawn.end->entity}},
                                        {"at", {std::string(drawn.end->spot == sketch::Spot::start ? "start" : "end")}}});
    return {std::move(out)};
}

json::Value drawn(const sketch::Sketch &sketch, const std::vector<std::string> *names) {
    json::Array all;
    const json::Value written = sketch::to_json(sketch)["entities"];
    const auto &entities = *written.as<json::Array>();
    for (std::size_t i = 0; i < entities.size(); ++i) {
        const auto &entity = sketch.entities[i];
        if (names && std::find(names->begin(), names->end(), entity.id) == names->end())
            continue;
        if (entity.kind != sketch::Kind::spline) {
            all.push_back(entities[i]);
            continue;
        }
        std::vector<sketch::Vec> outline;
        for (const auto &curve : sketch::curves_of(sketch, entity))
            for (const auto corner : curve.corners(curve.from, curve.to))
                outline.push_back(corner);
        auto out = *entities[i].as<json::Object>();
        out.emplace("outline", line(outline));
        all.push_back({std::move(out)});
    }
    return {std::move(all)};
}

json::Value read_edit(const Session &session, const json::Value &args) {
    const auto was = sketch_commands::read(*session.document().snapshot(), *args.member("feature")->as<std::string>());
    if (const auto *refused = std::get_if<Refusal>(&was))
        return problem(refused->reason);
    const auto ask = sketch_commands::ask_of(args);
    if (const auto *refused = std::get_if<Refusal>(&ask))
        return problem(refused->reason);
    const auto result = sketch::edit(std::get<sketch::Sketch>(was), std::get<sketch::Ask>(ask));
    if (const auto *refused = std::get_if<sketch::Refused>(&result)) {
        json::Object out{{"problem", {refused->why}}};
        if (refused->largest)
            out.emplace("largest", *refused->largest);
        return {std::move(out)};
    }
    const auto &edited = std::get<sketch::Edited>(result);
    json::Array cut;
    for (const auto &piece : edited.cut)
        cut.push_back(line(piece));
    json::Object out{{"entities", drawn(edited.sketch, &edited.entities)}, {"cut", {std::move(cut)}}, {"removed", {double(edited.removed)}}};
    if (edited.size)
        out.emplace("size", *edited.size);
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
            outlines.push_back(line(corners));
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
